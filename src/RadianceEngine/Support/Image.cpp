#include "Image.h"

// Keep the implementation in one translation unit, even with several callers.
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <stdexcept>

app::Image app::loadImage(const std::string& path)
{
    int width = 0;
    int height = 0;
    auto* data = stbi_load(path.c_str(), &width, &height, nullptr, STBI_rgb_alpha);

    if (!data)
        throw std::runtime_error("Cannot decode " + path + ". " + stbi_failure_reason());

    return {width, height, {data, stbi_image_free}};
}
