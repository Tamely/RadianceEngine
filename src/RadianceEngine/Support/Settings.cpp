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
    settings.title = json.value("title", settings.title);
    settings.width = json.value("width", settings.width);
    settings.height = json.value("height", settings.height);

    if (settings.width <= 0 || settings.height <= 0)
        throw std::invalid_argument("Window dimensions must be positive");

    return settings;
}
