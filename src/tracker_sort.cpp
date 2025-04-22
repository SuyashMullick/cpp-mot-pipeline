#include <iostream>
#include <opencv2/video/tracking.hpp>

#include "mot/hungarian.hpp"
#include "mot/tracker.hpp"
#include "mot/utils.hpp"

namespace mot {

// Internal Kalman Filter wrapper for a single track
class KalmanTracker {
public:
    KalmanTracker(const BBox& init_box, int id) : id_(id) {
        // State: [cx, cy, s, r, dx, dy, ds]
        // s = area, r = aspect ratio

        kf_.init(7, 4, 0);  // 7 state vars, 4 measurement vars

        // Transition matrix (F)
        // x' = x + dx, s' = s + ds
        kf_.transitionMatrix = cv::Mat::eye(7, 7, CV_32F);
        kf_.transitionMatrix.at<float>(0, 4) = 1.0f;
        kf_.transitionMatrix.at<float>(1, 5) = 1.0f;
        kf_.transitionMatrix.at<float>(2, 6) = 1.0f;

        // Measurement matrix (H)
        // We measure [cx, cy, s, r]
        kf_.measurementMatrix = cv::Mat::eye(4, 7, CV_32F);

        // Process Noise Covariance (Q)
        cv::setIdentity(kf_.processNoiseCov, cv::Scalar::all(1e-2));
        kf_.processNoiseCov.at<float>(2, 2) *= 10.0f;
        kf_.processNoiseCov.at<float>(4, 4) *= 10.0f;
        kf_.processNoiseCov.at<float>(5, 5) *= 10.0f;
        kf_.processNoiseCov.at<float>(6, 6) *= 10.0f;

        // Measurement Noise Covariance (R)
        cv::setIdentity(kf_.measurementNoiseCov, cv::Scalar::all(1e-1));
        kf_.measurementNoiseCov.at<float>(2, 2) *= 10.0f;

        // Error Covariance Post (P)
        cv::setIdentity(kf_.errorCovPost, cv::Scalar::all(1.0));
        kf_.errorCovPost.at<float>(4, 4) *= 1000.0f;  // High uncertainty on initial velocity
        kf_.errorCovPost.at<float>(5, 5) *= 1000.0f;
        kf_.errorCovPost.at<float>(6, 6) *= 1000.0f;

        // Initial state
        float cx = init_box.cx();
        float cy = init_box.cy();
        float s = init_box.area();
        float r = init_box.w / init_box.h;

        kf_.statePost.at<float>(0) = cx;
        kf_.statePost.at<float>(1) = cy;
        kf_.statePost.at<float>(2) = s;
        kf_.statePost.at<float>(3) = r;
    }

    BBox predict() {
        cv::Mat p = kf_.predict();
        return state_to_bbox(p);
    }

    void update(const BBox& box) {
        float cx = box.cx();
        float cy = box.cy();
        float s = box.area();
        float r = box.w / box.h;

        cv::Mat meas(4, 1, CV_32F);
        meas.at<float>(0) = cx;
        meas.at<float>(1) = cy;
        meas.at<float>(2) = s;
        meas.at<float>(3) = r;

        cv::Mat p = kf_.correct(meas);
        // We could store p if needed, but kf_ keeps it
    }

    BBox get_state() const { return state_to_bbox(kf_.statePost); }

    int id() const { return id_; }

private:
    BBox state_to_bbox(const cv::Mat& state) const {
        float cx = state.at<float>(0);
        float cy = state.at<float>(1);
        float s = state.at<float>(2);
        float r = state.at<float>(3);

        // s = w * h, r = w / h  =>  w = sqrt(s * r), h = w / r
        float w = std::sqrt(s * r);
        float h = w / r;

        return {cx - w / 2.0f, cy - h / 2.0f, w, h};
    }

    cv::KalmanFilter kf_;
    int id_;
};

class SortTrackerImpl : public Tracker {
public:
    SortTrackerImpl(int max_age, int min_hits, float iou_threshold)
        : max_age_(max_age),
          min_hits_(min_hits),
          iou_threshold_(iou_threshold),
          frame_count_(0),
          next_id_(1) {}

    std::vector<Track> update(const std::vector<Detection>& dets) override {
        frame_count_++;

        // 1. Predict
        std::vector<BBox> predictions;
        for (auto& kf : kf_trackers_) {
            predictions.push_back(kf.predict());
        }

        // 2. Association (Hungarian on IoU)
        // Matrix rows: trackers, cols: detections
        size_t n_tracks = kf_trackers_.size();
        size_t n_dets = dets.size();

        std::vector<int> assignment;
        if (n_tracks > 0 && n_dets > 0) {
            std::vector<std::vector<float>> iou_matrix(n_tracks, std::vector<float>(n_dets));

            for (size_t t = 0; t < n_tracks; ++t) {
                for (size_t d = 0; d < n_dets; ++d) {
                    float iou = compute_iou(predictions[t], dets[d].box);
                    iou_matrix[t][d] = iou;
                }
            }

            Hungarian hungarian;
            assignment = hungarian.solve(iou_matrix);
        } else {
            assignment.assign(n_tracks, -1);
        }

        std::vector<bool> det_assigned(n_dets, false);
        std::vector<bool> track_assigned(n_tracks, false);

        // 3. Update assigned tracks
        for (size_t t = 0; t < n_tracks; ++t) {
            int d = assignment[t];
            if (d != -1) {
                // Check IoU threshold
                float iou = compute_iou(predictions[t], dets[d].box);
                if (iou >= iou_threshold_) {
                    kf_trackers_[t].update(dets[d].box);

                    // Update track state
                    tracks_[t].hits++;
                    tracks_[t].time_since_update = 0;
                    tracks_[t].box =
                        dets[d].box;  // Or use filtered state? Usually filtered state is smoother.
                    // For display, use filtered state
                    tracks_[t].box = kf_trackers_[t].get_state();

                    tracks_[t].score = dets[d].score;
                    tracks_[t].class_id = dets[d].class_id;

                    det_assigned[d] = true;
                    track_assigned[t] = true;
                }
            }
        }

        // 4. Update unmatched tracks
        for (size_t t = 0; t < n_tracks; ++t) {
            if (!track_assigned[t]) {
                tracks_[t].time_since_update++;
            }
        }

        // 5. Create new tracks
        for (size_t d = 0; d < n_dets; ++d) {
            if (!det_assigned[d]) {
                KalmanTracker kt(dets[d].box, next_id_++);
                kf_trackers_.push_back(kt);

                Track trk;
                trk.id = kt.id();
                trk.box = dets[d].box;
                trk.score = dets[d].score;
                trk.class_id = dets[d].class_id;
                trk.age = 0;
                trk.hits = 1;
                trk.time_since_update = 0;
                tracks_.push_back(trk);
            }
        }

        // 6. Delete dead tracks
        std::vector<KalmanTracker> next_kfs;
        std::vector<Track> next_tracks;

        std::vector<Track> visible_tracks;

        for (size_t i = 0; i < tracks_.size(); ++i) {
            tracks_[i].age++;

            if (tracks_[i].time_since_update <= max_age_) {
                next_kfs.push_back(kf_trackers_[i]);
                next_tracks.push_back(tracks_[i]);

                // Return confirm tracks
                if (tracks_[i].hits >= min_hits_ || frame_count_ <= min_hits_) {
                    // Note: "frame_count <= min_hits" is a common trick to show initial detections
                    // immediately
                    visible_tracks.push_back(tracks_[i]);
                }
            }
        }

        kf_trackers_ = next_kfs;
        tracks_ = next_tracks;

        return visible_tracks;
    }

private:
    int max_age_;
    int min_hits_;
    float iou_threshold_;
    int frame_count_;
    int next_id_;

    std::vector<KalmanTracker> kf_trackers_;
    std::vector<Track> tracks_;
};

// Factory factory for Tracker to avoid exposing implementation
std::unique_ptr<Tracker> create_tracker(int max_age, int min_hits, float iou_threshold) {
    return std::make_unique<SortTrackerImpl>(max_age, min_hits, iou_threshold);
}

}  // namespace mot
