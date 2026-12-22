#pragma once

#include "Pipeline.h"

namespace gfx
{
    // Backend-specific types stay private to their implementation files.
    std::unique_ptr<Pipeline> makeVulkan(const char* title, const std::filesystem::path& path);
}
