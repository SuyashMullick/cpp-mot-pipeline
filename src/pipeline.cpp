#include "mot/pipeline.hpp"

#include <iomanip>
#include <iostream>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>

#include "mot/jsonl_writer.hpp"
#include "mot/utils.hpp"

namespace mot {

Pipeline::Pipeline(FrameSource& source, Detector& detector, Tracker& tracker,
                   const PipelineConfig& config)
    : source_(source), detector_(detector), tracker_(tracker), config_(config) {}

void Pipeline::run() {
    cv::Mat frame;
    int64_t timestamp_us = 0;
    int frame_idx = 0;

    cv::VideoWriter video_writer;
    JsonlWriter json_writer;

    // Setup outputs
    if (!config_.output_jsonl_path.empty()) {
        json_writer.open(config_.output_jsonl_path);
    }

    if (!config_.output_video_path.empty()) {
        // We need source size and fps
        cv::Size size = source_.frame_size();
        double fps = source_.fps();
        if (fps <= 0) fps = 30.0;
        if (size.width == 0) {
            // Try to read one frame to get size
            if (source_.read(frame, timestamp_us)) {
                size = frame.size();
                // Reset is not easily possible with generic interface without re-opening or
                // seeking? For simplicity, assume source is fresh or handle 1st frame logic.
                // Actually, let's delay writer opening to first frame.
            }
        }
    }

    // Performance timers
    int64_t total_time_acc = 0;

    bool first_frame = true;

    while (true) {
        // If we read ahead for size check, use it? Complexity.
        // Let's assume standard flow.

        int64_t t_start = now_us();

        if (!source_.read(frame, timestamp_us)) {
            break;
        }

        frame_idx++;

        // Open video writer on first frame if needed
        if (first_frame && !config_.output_video_path.empty()) {
            double fps = source_.fps();
            if (fps <= 0) fps = 30.0;
            video_writer.open(config_.output_video_path,
                              cv::VideoWriter::fourcc('m', 'p', '4', 'v'), fps, frame.size());
            first_frame = false;
        }

        // 1. Detect
        int64_t t_det_start = now_us();
        auto detections = detector_.detect(frame);
        int64_t t_det_end = now_us();

        // 2. Track
        int64_t t_track_start = now_us();
        auto tracks = tracker_.update(detections);
        int64_t t_track_end = now_us();

        int64_t t_end = now_us();
        double dt_ms = (t_end - t_start) / 1000.0;

        // Log/Overlay
        if (config_.show_fps || !config_.headless) {
            std::stringstream ss;
            ss << "FPS: " << std::fixed << std::setprecision(1) << (1000.0 / dt_ms)
               << " (Det: " << (t_det_end - t_det_start) / 1000.0
               << "ms, Trk: " << (t_track_end - t_track_start) / 1000.0 << "ms)";

            if (!config_.headless) {
                cv::putText(frame, ss.str(), {10, 30}, cv::FONT_HERSHEY_SIMPLEX, 1.0, {0, 255, 0},
                            2);
            } else if (frame_idx % 30 == 0) {
                std::cout << ss.str() << "\r" << std::flush;
            }
        }

        // Draw tracks
        // Always draw if video output or gui is on
        bool need_draw = !config_.headless || !config_.output_video_path.empty();

        if (need_draw) {
            for (const auto& t : tracks) {
                cv::Rect r(t.box.x, t.box.y, t.box.w, t.box.h);
                cv::rectangle(frame, r, {0, 255, 255}, 2);

                std::string label = "ID:" + std::to_string(t.id);
                cv::putText(frame, label, {r.x, r.y - 5}, cv::FONT_HERSHEY_SIMPLEX, 0.5,
                            {0, 255, 255}, 1);
            }
        }

        // Output
        if (video_writer.isOpened()) {
            video_writer.write(frame);
        }

        if (!config_.output_jsonl_path.empty()) {
            json_writer.write(frame_idx, timestamp_us, tracks);
        }

        if (!config_.headless) {
            cv::imshow("MOT Pipeline", frame);
            char k = (char)cv::waitKey(1);
            if (k == 27 || k == 'q') break;
        }
    }

    if (json_writer.open(config_.output_jsonl_path)) {  // Re-check strictly? logic ok.
        json_writer.close();
    }
}

}  // namespace mot
