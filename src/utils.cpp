#include "mot/utils.hpp"

#include <algorithm>
#include <chrono>

namespace mot {

float compute_iou(const BBox& a, const BBox& b) {
    float xx1 = std::max(a.x, b.x);
    float yy1 = std::max(a.y, b.y);
    float xx2 = std::min(a.x2(), b.x2());
    float yy2 = std::min(a.y2(), b.y2());

    float w = std::max(0.0f, xx2 - xx1);
    float h = std::max(0.0f, yy2 - yy1);
    float inter_area = w * h;

    float union_area = a.area() + b.area() - inter_area;
    if (union_area <= 0.0f) return 0.0f;

    return inter_area / union_area;
}

int64_t now_us() {
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch()).count();
}

}  // namespace mot
