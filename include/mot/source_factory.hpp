#pragma once
#include <memory>

#include "mot/source.hpp"

namespace mot {
std::unique_ptr<FrameSource> create_source();
}
