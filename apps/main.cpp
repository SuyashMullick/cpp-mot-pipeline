#include <CLI/CLI.hpp>
#include <iostream>
#include <memory>

#include "mot/detector_factory.hpp"
#include "mot/pipeline.hpp"
#include "mot/source_factory.hpp"
#include "mot/tracker_factory.hpp"

// Define helper to get struct from CLI
// For now, simpler to manual map
struct AppConfig {
    std::string input;
    std::string model;
    std::string output_video;
    std::string output_jsonl;

    float conf = 0.5f;
    float iou = 0.45f;
    float track_iou = 0.3f;
    int max_age = 30;
    int min_hits = 3;

    bool headless = false;
    bool show_fps = true;
    bool use_cuda = false;

    int resize_w = 640;
    int resize_h = 640;
};

int main(int argc, char** argv) {
    CLI::App app{"C++ MOT Pipeline"};
    AppConfig config;

    app.add_option("-i,--input", config.input, "Input video file or camera:0")->required();
    app.add_option("-m,--model", config.model, "Path to ONNX model")->required();

    app.add_option("--conf", config.conf, "Confidence threshold")->capture_default_str();
    app.add_option("--nms", config.iou, "NMS IoU threshold")->capture_default_str();
    app.add_option("--track-iou", config.track_iou, "Tracker association IoU threshold")
        ->capture_default_str();

    app.add_option("--max-age", config.max_age, "Max track age");
    app.add_option("--min-hits", config.min_hits, "Min hits to confirm track");

    app.add_option("--out-video", config.output_video, "Output MP4 file path");
    app.add_option("--out-jsonl", config.output_jsonl, "Output JSONL file path");

    app.add_flag("--headless", config.headless, "Run in headless mode");
    app.add_flag("--show-fps", config.show_fps, "Show FPS overlay");
    app.add_flag("--cuda", config.use_cuda, "Use CUDA backend");

    std::vector<int> size;
    app.add_option("--resize", size, "Input size W,H (e.g. 640 640)")->expected(2);

    CLI11_PARSE(app, argc, argv);

    if (!size.empty()) {
        config.resize_w = size[0];
        config.resize_h = size[1];
    }

    try {
        // 1. Source
        auto source = mot::create_source();
        if (!source->open(config.input)) {
            std::cerr << "Error: Could not open input: " << config.input << std::endl;
            return 1;
        }

        // 2. Detector
        mot::DetectorConfig det_conf;
        det_conf.model_path = config.model;
        det_conf.conf_thres = config.conf;
        det_conf.iou_thres = config.iou;
        det_conf.input_w = config.resize_w;
        det_conf.input_h = config.resize_h;
        det_conf.use_cuda = config.use_cuda;

        auto detector = mot::create_detector(det_conf);

        // 3. Tracker
        auto tracker = mot::create_tracker(config.max_age, config.min_hits, config.track_iou);

        // 4. Pipeline
        mot::PipelineConfig pipe_conf;
        pipe_conf.headless = config.headless;
        pipe_conf.show_fps = config.show_fps;
        pipe_conf.output_video_path = config.output_video;
        pipe_conf.output_jsonl_path = config.output_jsonl;

        mot::Pipeline pipeline(*source, *detector, *tracker, pipe_conf);

        std::cout << "Starting pipeline..." << std::endl;
        pipeline.run();

    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
