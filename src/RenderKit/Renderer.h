#pragma once

#include "VertexData.h"

#include <array>
#include <cstdint>
#include <vector>

namespace gfx
{
    class Pipeline;

    struct Frame
    {
        // Physical drawable dimensions, independent of the host's logical units.
        uint32_t width = 0;
        uint32_t height = 0;
        std::array<float, 4> background{0.04f, 0.07f, 0.12f, 1.0f};
        std::array<float, 4> tint{1.0f, 1.0f, 1.0f, 1.0f};

        std::vector<VertexData> vertices;
        // Set after editing vertices. Renderer clears it once the backend accepts the frame.
        bool verticesDirty = true;

        // The application supplies widgets. GPU code only sees the draw data.
        void (*overlay)(float* background, float* tint) = nullptr;
    };

    class Renderer
    {
    public:
        static void render(Pipeline& pipeline, Frame& frame);
    };
}
