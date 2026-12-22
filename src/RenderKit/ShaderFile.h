#pragma once

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace gfx
{
    // Text shaders use char. SPIR-V modules require aligned 32-bit words.
    template<typename Element>
    std::vector<Element> readShader(const std::filesystem::path& path)
    {
        std::ifstream input(path, std::ios::binary | std::ios::ate);
        const std::streamoff bytes = input.tellg();

        if (bytes <= 0 || bytes % sizeof(Element) != 0)
            throw std::runtime_error("Missing or invalid shader " + path.string());

        std::vector<Element> data(bytes / sizeof(Element));
        input.seekg(0);

        if (!input.read(reinterpret_cast<char*>(data.data()), bytes))
            throw std::runtime_error("Cannot read shader " + path.string());

        return data;
    }
}
