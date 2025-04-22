#pragma once

#include <vector>

#include "mot/types.hpp"

namespace mot {

/**
 * @brief Interface for Multi-Object Trackers.
 */
class Tracker {
public:
    virtual ~Tracker() = default;

    /**
     * @brief Update tracks with new detections.
     * @param dets Current frame detections.
     * @return Active tracks.
     */
    virtual std::vector<Track> update(const std::vector<Detection>& dets) = 0;
};

}  // namespace mot
