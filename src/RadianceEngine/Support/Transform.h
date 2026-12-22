#pragma once

#include <glm/gtc/matrix_transform.hpp>

namespace app
{
    struct Transform
    {
        glm::vec3 position{0.0f};
        glm::vec3 scale{1.0f};
        float rotationRadians = 0.0f;

        // GLM uses column vectors. Scale locally before rotating and translating.
        glm::mat4 matrix() const
        {
            const auto translation = glm::translate(glm::mat4{1.0f}, position);
            const auto rotation = glm::rotate(translation, rotationRadians, glm::vec3{0, 0, 1});

            return glm::scale(rotation, scale);
        }
    };

    // Transform ship;
    // ship.position.x = 2.0f;
    // const auto model = ship.matrix();
}
