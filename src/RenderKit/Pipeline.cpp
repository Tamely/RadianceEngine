#include "Pipeline.h"
#include "Backends.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

std::unique_ptr<gfx::Pipeline> gfx::Pipeline::build(std::string_view backend,
                                                    const char* title,
                                                    const fs::path& shaders,
                                                    std::string_view program)
{
    // Resolve the backend once. No string comparisons run in the frame loop.
    const auto path = shaders / backend / program;

    if (backend == "vulkan")
        return makeVulkan(title, path);

    throw std::invalid_argument("Unknown graphics backend " + std::string(backend));
}

gfx::Pipeline::Pipeline(const char* title, bool openGL)
{
    if (!glfwInit())
        throw std::runtime_error("GLFW initialization failed");

    if (openGL)
    {
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    }
    else
    {
        // Metal and Vulkan attach their own presentation surfaces.
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    }

    window = glfwCreateWindow(960, 600, title, nullptr, nullptr);
    if (!window)
    {
        glfwTerminate();
        throw std::runtime_error("Window creation failed");
    }
}

gfx::Pipeline::~Pipeline()
{
    // Derived destructors have already released the GPU resources.
    glfwDestroyWindow(window);
    glfwTerminate();
}

bool gfx::Pipeline::pollEvents() const
{
    glfwPollEvents();

    return !glfwWindowShouldClose(window) &&
           glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS;
}
