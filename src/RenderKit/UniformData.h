#pragma once

#include <glm/mat4x4.hpp>

namespace gfx
{
    // Matches the std140 matrix block in the vertex shader.
    struct alignas(16) UniformData
    {
        glm::mat4 mModel{1.0f};
        glm::mat4 mView{1.0f};
        glm::mat4 mProjection{1.0f};
    };
}
