#pragma once

#include "Dirty.h"
#include "UniformData.h"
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
        uint32_t mWidth = 0;
        uint32_t mHeight = 0;
        std::array<float, 4> mBackground{0.04f, 0.07f, 0.12f, 1.0f};
        std::array<float, 4> mTint{1.0f, 1.0f, 1.0f, 1.0f};

        Dirty<std::vector<VertexData>> mVertices;
        Dirty<std::vector<uint16_t>> mIndices;
        UniformData mUniforms;

        // The application supplies widgets. GPU code only sees the draw data.
        void (*mOverlay)(float* background, float* tint) = nullptr;
    };

    class Renderer
    {
    public:
        static void render(Pipeline& pipeline, Frame& frame);
    };
}
