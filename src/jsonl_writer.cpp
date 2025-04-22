#include "mot/jsonl_writer.hpp"

#include <iostream>

namespace mot {

bool JsonlWriter::open(const std::string& path) {
    ofs_.open(path);
    return ofs_.is_open();
}

void JsonlWriter::write(int frame_idx, int64_t timestamp_us, const std::vector<Track>& tracks) {
    if (!ofs_.is_open()) return;

    // Manual JSON construction to avoid heavy dependency, but keep it safe.
    ofs_ << "{\"frame\":" << frame_idx << ",\"timestamp_us\":" << timestamp_us << ",\"tracks\":[";

    for (size_t i = 0; i < tracks.size(); ++i) {
        const auto& t = tracks[i];
        ofs_ << "{\"id\":" << t.id << ",\"x\":" << t.box.x << ",\"y\":" << t.box.y
             << ",\"w\":" << t.box.w << ",\"h\":" << t.box.h << ",\"score\":" << t.score
             << ",\"class_id\":" << t.class_id << "}";

        if (i < tracks.size() - 1) {
            ofs_ << ",";
        }
    }
    ofs_ << "]}" << std::endl;
}

void JsonlWriter::close() {
    if (ofs_.is_open()) {
        ofs_.close();
    }
}

}  // namespace mot
