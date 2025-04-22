#pragma once

#include <fstream>
#include <string>
#include <vector>

#include "mot/types.hpp"

namespace mot {

class JsonlWriter {
public:
    bool open(const std::string& path);
    void write(int frame_idx, int64_t timestamp_us, const std::vector<Track>& tracks);
    void close();

private:
    std::ofstream ofs_;
};

}  // namespace mot
