#pragma once

#include "mot/detector.hpp"
#include "mot/source.hpp"
#include "mot/tracker.hpp"

namespace mot {

struct PipelineConfig {
    bool headless = false;
    bool show_fps = true;
    std::string output_video_path;
    std::string output_jsonl_path;
};

class Pipeline {
public:
    Pipeline(FrameSource& source, Detector& detector, Tracker& tracker,
             const PipelineConfig& config);

    void run();

private:
    FrameSource& source_;
    Detector& detector_;
    Tracker& tracker_;
    PipelineConfig config_;
};

}  // namespace mot
