#pragma once
#include <memory>

#include "mot/detector.hpp"

namespace mot {
// Forward declare Config to avoid including full header in factory
// Actually we need to include detector_yolo struct or define a common config struct.
// For simplicity, let's redefine the Config struct here or move it to detector_yolo.hpp
// But since detector_yolo.cpp is where the class is defined, we'll expose a creation function that
// takes arguments.

// Better: expose a builder or struct.
struct DetectorConfig {
    std::string model_path;
    float conf_thres = 0.5f;
    float iou_thres = 0.4f;
    int input_w = 640;
    int input_h = 640;
    bool use_cuda = false;
    std::vector<int> class_filters;
};

std::unique_ptr<Detector> create_detector(const DetectorConfig& config);
}  // namespace mot
