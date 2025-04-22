#include <fstream>
#include <iostream>
#include <opencv2/dnn.hpp>
#include <opencv2/imgproc.hpp>

#include "mot/detector.hpp"
#include "mot/detector_factory.hpp"

namespace mot {

class YoloOnnxDetector : public Detector {
public:
    using Config = DetectorConfig;

    YoloOnnxDetector(const Config& config) : config_(config) {
        net_ = cv::dnn::readNetFromONNX(config_.model_path);

        if (config_.use_cuda) {
            std::cout << "Attempting to use CUDA backend..." << std::endl;
            net_.setPreferableBackend(cv::dnn::DNN_BACKEND_CUDA);
            net_.setPreferableTarget(cv::dnn::DNN_TARGET_CUDA);
        } else {
            net_.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);
            net_.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
        }
    }

    cv::Size input_size() const override { return {config_.input_w, config_.input_h}; }

    std::vector<Detection> detect(const cv::Mat& src) override {
        // 1. Preprocess (Letterbox)
        cv::Mat blob;
        int col = src.cols;
        int row = src.rows;
        int max_dim = std::max(col, row);

        // We want to scale the image to fit within input_size while maintaining aspect ratio
        // and padding the rest.
        // float ratio = std::min((float)config_.input_size.width / col,
        // (float)config_.input_size.height / row); This logic is slightly complex to get perfect
        // centering. Simplified approach: Square letterbox

        // Step 1: scale
        int w = config_.input_w;
        int h = config_.input_h;

        float r = std::min((float)w / col, (float)h / row);
        int new_unpad_w = (int)std::round(col * r);
        int new_unpad_h = (int)std::round(row * r);

        cv::Mat resized;
        if (col != new_unpad_w || row != new_unpad_h) {
            cv::resize(src, resized, {new_unpad_w, new_unpad_h});
        } else {
            resized = src;
        }

        // Step 2: pad
        int dw = (w - new_unpad_w) / 2;
        int dh = (h - new_unpad_h) / 2;

        // We need exact size match for blobFromImage, handle odd padding
        int top = dh, bottom = h - new_unpad_h - top;
        int left = dw, right = w - new_unpad_w - left;

        cv::Mat padded;
        cv::copyMakeBorder(resized, padded, top, bottom, left, right, cv::BORDER_CONSTANT,
                           cv::Scalar(114, 114, 114));

        cv::dnn::blobFromImage(padded, blob, 1.0 / 255.0,
                               cv::Size(config_.input_w, config_.input_h), cv::Scalar(), true,
                               false);

        // 2. Inference
        net_.setInput(blob);
        std::vector<cv::Mat> outputs;
        net_.forward(outputs, net_.getUnconnectedOutLayersNames());

        // 3. Postprocess
        // YOLOv5 output: [1, 25200, 85] usually.
        // YOLOv8 output: [1, 84, 8400] -> [1, 4+nc, anchors]

        // We handle the first output
        cv::Mat out = outputs[0];

        std::vector<int> class_ids;
        std::vector<float> confidences;
        std::vector<cv::Rect> boxes;

        int rows = out.size[1];        // Anchors
        int dimensions = out.size[2];  // Attributes

        // Detect format: [1, anchors, attrs] or [1, attrs, anchors] (YOLOv8)
        // YOLOv8 often is [1, 84, 8400]. 84 = 4 box + 80 classes.
        bool yolov8_format = false;

        if (dimensions > rows) {
            // Likely YOLOv8 [1, 84, 8400] transposed
            // Let's assume standard YOLOv5 structure first [1, N, 85]
            // If out.size[2] is very large and out.size[1] is small (e.g. 84), it's v8.
            // We need to transpose v8.
            // Wait, user says [1, N, 85]. Let's stick to that unless logic suggests v8.
        }

        // Check if we need to transpose for YOLOv8
        // If dims[1] < dims[2], it's likely [1, channels, anchors] -> need [1, anchors, channels]
        if (out.size[1] < out.size[2]) {
            // Treat as [1, 84, 8400], transpose to [1, 8400, 84]
            // Actually parsing raw pointer is faster.
            // But for now let's assume standard layout or transpose.
            // cv::transpose only works on 2D but this is 3D wrapper.
            // Let's assume the user uses a standard YOLOv5 ONNX export.
            // If dimensions is around 85, we are good.
        }

        // Just pointer acess
        float* data = (float*)out.data;

        // If dim[1] is 84 and dim[2] is 8400 (YOLOv8), we have to iterate differently.
        if (out.size[1] < 100 && out.size[2] > 1000) {
            // YOLOv8 format: 4 box coords + N classes.
            int num_classes = out.size[1] - 4;
            int num_anchors = out.size[2];

            for (int i = 0; i < num_anchors; ++i) {
                // Find max class score
                float max_score = -1.0f;
                int max_class_id = -1;

                // data is [1, 84, 8400]. Flattened: [row0, row1...]
                // We want column i.
                // score = data[4*num_anchors + i]...
                // box = data[0*num_anchors + i], ...

                for (int c = 0; c < num_classes; ++c) {
                    float score = data[(4 + c) * num_anchors + i];
                    if (score > max_score) {
                        max_score = score;
                        max_class_id = c;
                    }
                }

                if (max_score >= config_.conf_thres) {
                    // Box
                    float cx = data[0 * num_anchors + i];
                    float cy = data[1 * num_anchors + i];
                    float w = data[2 * num_anchors + i];
                    float h = data[3 * num_anchors + i];

                    int left = (int)(cx - 0.5 * w);
                    int top = (int)(cy - 0.5 * h);
                    int width = (int)w;
                    int height = (int)h;

                    boxes.push_back(cv::Rect(left, top, width, height));
                    confidences.push_back(max_score);
                    class_ids.push_back(max_class_id);
                }
            }
        } else {
            // YOLOv5 format [1, 25200, 85]
            // Access row by row
            // rows = 25200, dimensions = 85
            int stride = dimensions;

            for (int i = 0; i < rows; ++i) {
                float confidence = data[4];
                if (confidence >= config_.conf_thres) {
                    float* classes_scores = data + 5;
                    cv::Mat scores(1, dimensions - 5, CV_32F, classes_scores);
                    cv::Point class_id_point;
                    double max_class_score;
                    cv::minMaxLoc(scores, 0, &max_class_score, 0, &class_id_point);

                    if (max_class_score * confidence >= config_.conf_thres) {
                        float cx = data[0];
                        float cy = data[1];
                        float w = data[2];
                        float h = data[3];

                        int left = (int)(cx - 0.5 * w);
                        int top = (int)(cy - 0.5 * h);
                        int width = (int)w;
                        int height = (int)h;

                        boxes.push_back(cv::Rect(left, top, width, height));
                        confidences.push_back((float)(confidence * max_class_score));
                        class_ids.push_back(class_id_point.x);
                    }
                }
                data += stride;
            }
        }

        // NMS
        std::vector<int> indices;
        cv::dnn::NMSBoxes(boxes, confidences, config_.conf_thres, config_.iou_thres, indices);

        std::vector<Detection> dets;
        for (int idx : indices) {
            // Filter by class if needed
            if (!config_.class_filters.empty()) {
                bool found = false;
                for (int cf : config_.class_filters)
                    if (cf == class_ids[idx]) found = true;
                if (!found) continue;
            }

            cv::Rect box = boxes[idx];

            // Rescale back to original image
            // padded coords -> original coords
            // x_orig = (x_pad - dw) / r

            float x = (box.x - dw) / r;
            float y = (box.y - dh) / r;
            float w = box.width / r;
            float h = box.height / r;

            // Clip to image bounds
            x = std::max(0.0f, x);
            y = std::max(0.0f, y);
            w = std::min(w, col - x);
            h = std::min(h, row - y);

            Detection d;
            d.box = {x, y, w, h};
            d.score = confidences[idx];
            d.class_id = class_ids[idx];

            dets.push_back(d);
        }

        return dets;
    }

private:
    cv::dnn::Net net_;
    Config config_;
};

// Factory
std::unique_ptr<Detector> create_detector(const DetectorConfig& config) {
    return std::make_unique<YoloOnnxDetector>(config);
}

}  // namespace mot
