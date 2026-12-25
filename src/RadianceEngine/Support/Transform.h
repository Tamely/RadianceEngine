#pragma once

#include <glm/gtc/matrix_transform.hpp>

namespace app
{
    struct Transform
    {
        glm::vec3 mPosition{0.0f};
        glm::vec3 mScale{1.0f};
        float mRotationRadians = 0.0f;

        // GLM uses column vectors. Scale locally before rotating and translating.
        glm::mat4 matrix() const
        {
            const auto translation = glm::translate(glm::mat4{1.0f}, mPosition);
            const auto rotation = glm::rotate(translation, mRotationRadians, glm::vec3{0, 0, 1});

            return glm::scale(rotation, mScale);
        }
    };

    // Transform ship;
    // ship.mPosition.x = 2.0f;
    // const auto model = ship.matrix();
}
