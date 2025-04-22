#include "mot/source.hpp"

#include <iostream>
#include <opencv2/videoio.hpp>

namespace mot {

class OpenCVSource : public FrameSource {
public:
    OpenCVSource() = default;
    ~OpenCVSource() override = default;

    bool open(const std::string& uri) override {
        // Check for camera index prefix "camera:0"
        if (uri.rfind("camera:", 0) == 0) {
            std::string index_str = uri.substr(7);
            int index = std::stoi(index_str);
            return cap_.open(index);
        }

        // Otherwise treat as file path
        return cap_.open(uri);
    }

    bool read(cv::Mat& frame, int64_t& timestamp_us) override {
        if (!cap_.isOpened()) return false;

        bool ret = cap_.read(frame);
        if (ret) {
            // Get timestamp from camera in milliseconds, convert to us
            // Note: valid timestamp depends on backend. Fallback to monotonic if needed?
            // For now use backend timestamp.
            double msec = cap_.get(cv::CAP_PROP_POS_MSEC);
            timestamp_us = static_cast<int64_t>(msec * 1000.0);
        }
        return ret;
    }

    double fps() const override {
        if (!cap_.isOpened()) return 0.0;
        return cap_.get(cv::CAP_PROP_FPS);
    }

    cv::Size frame_size() const override {
        if (!cap_.isOpened()) return {0, 0};
        int w = static_cast<int>(cap_.get(cv::CAP_PROP_FRAME_WIDTH));
        int h = static_cast<int>(cap_.get(cv::CAP_PROP_FRAME_HEIGHT));
        return {w, h};
    }

private:
    cv::VideoCapture cap_;
};

// Factory function or just expose class in a header?
// For now, let's just make a factory.
std::unique_ptr<FrameSource> create_source() {
    return std::make_unique<OpenCVSource>();
}

}  // namespace mot
