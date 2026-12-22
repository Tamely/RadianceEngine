#pragma once

#include <filesystem>
#include <string_view>

namespace app
{
    int runScene(std::string_view backend, const std::filesystem::path& executable);
}
