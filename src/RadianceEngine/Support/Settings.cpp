#include "Settings.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <stdexcept>

app::Settings app::loadSettings(const std::filesystem::path& path)
{
    std::ifstream input(path);
    if (!input)
        throw std::runtime_error("Cannot read " + path.string());

    const auto json = nlohmann::json::parse(input);

    Settings settings;
    settings.mTitle = json.value("title", settings.mTitle);
    settings.mWidth = json.value("width", settings.mWidth);
    settings.mHeight = json.value("height", settings.mHeight);

    if (settings.mWidth <= 0 || settings.mHeight <= 0)
        throw std::invalid_argument("Window dimensions must be positive");

    return settings;
}
