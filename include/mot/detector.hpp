#pragma once

#include <opencv2/core.hpp>
#include <vector>

#include "mot/types.hpp"

namespace mot {

/**
 * @brief Abstract interface for object detectors.
 */
class Detector {
public:
    virtual ~Detector() = default;

    /**
     * @brief Run detection on a frame.
     * @param frame Input BGR frame (likely original size).
     * @return List of detections.
     */
    virtual std::vector<Detection> detect(const cv::Mat& frame) = 0;

    /**
     * @brief Get the network input resolution (e.g., 640x640).
     */
    virtual cv::Size input_size() const = 0;
};

}  // namespace mot
