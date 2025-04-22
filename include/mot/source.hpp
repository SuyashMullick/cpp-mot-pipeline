#pragma once

#include <opencv2/core.hpp>
#include <string>

namespace mot {

/**
 * @brief Abstract interface for frame input sources (Video or Camera).
 */
class FrameSource {
public:
    virtual ~FrameSource() = default;

    /**
     * @brief Open the source.
     * @param uri File path or "camera:<index>"
     */
    virtual bool open(const std::string& uri) = 0;

    /**
     * @brief Read the next frame.
     * @param frame Output matrix
     * @param timestamp_us Output timestamp in microseconds
     * @return true if successful, false if EOF or error.
     */
    virtual bool read(cv::Mat& frame, int64_t& timestamp_us) = 0;

    /**
     * @brief Get source FPS.
     */
    virtual double fps() const = 0;

    /**
     * @brief Get original frame size.
     */
    virtual cv::Size frame_size() const = 0;
};

}  // namespace mot
