#pragma once

#include <memory>
#include <string>

namespace app
{
    // Pixels are tightly packed RGBA8. Moving an image transfers ownership.
    struct Image
    {
        int width;
        int height;
        std::unique_ptr<unsigned char, void (*)(void*)> pixels;
    };

    // auto icon = app::loadImage("assets/icon.png");
    Image loadImage(const std::string& path);
}
