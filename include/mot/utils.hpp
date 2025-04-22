#pragma once

#include <string>
#include <vector>

#include "mot/types.hpp"

namespace mot {

// IoU Intersection over Union
float compute_iou(const BBox& a, const BBox& b);

// Helper to get current time in microseconds
int64_t now_us();

}  // namespace mot
