#pragma once
#include <memory>

#include "mot/tracker.hpp"

namespace mot {
std::unique_ptr<Tracker> create_tracker(int max_age = 1, int min_hits = 3,
                                        float iou_threshold = 0.3f);
}
