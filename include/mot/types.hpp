#pragma once

#include <vector>
#include <iostream>

namespace mot {

/**
 * @brief Bounding Box in pixel coordinates (top-left based)
 */
struct BBox {
    float x;      // Top-left x
    float y;      // Top-left y
    float w;      // Width
    float h;      // Height

    float area() const { return w * h; }

    // Helper: Get center x
    float cx() const { return x + w / 2.0f; }
    // Helper: Get center y
    float cy() const { return y + h / 2.0f; }
    // Helper: Get bottom-right x
    float x2() const { return x + w; }
    // Helper: Get bottom-right y
    float y2() const { return y + h; }
};

/**
 * @brief Represents a single object detection from an inference engine.
 */
struct Detection {
    BBox box;
    float score;
    int class_id;
};

/**
 * @brief Represents a tracked object with history.
 */
struct Track {
    int id;                 // Unique Track ID
    BBox box;               // Current estimated state
    float score;            // Confidence of the last matched detection (or decayed)
    int class_id;           // Majority class ID or last matched
    
    int age;                // Total frames since creation
    int hits;               // Total matched updates
    int time_since_update;  // Frames since last matched detection (0 = matched this frame)

    // State for Kalman Filter (internal use mostly, but good to have)
    // For simplicity, we keep the KF logic encapsulated in the Tracker class,
    // but the Track struct holds the output state for valid tracks.
};

} // namespace mot
