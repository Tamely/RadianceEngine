#pragma once

#include <filesystem>
#include <string>

namespace app
{
    // Add each new key here with a default, then read it in loadSettings().
    struct Settings
    {
        std::string title = "RadianceEngine";
        int width = 960;
        int height = 600;
    };

    // auto settings = app::loadSettings("settings.json");
    Settings loadSettings(const std::filesystem::path& path);
}
