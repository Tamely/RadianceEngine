#pragma once

#include <filesystem>
#include <memory>
#include <string_view>

struct GLFWwindow;

namespace gfx
{
    struct Frame;

    // One pipeline owns the window, device and shader program for one scene.
    // Use it on the main thread. The factory builds only the selected backend.
    class Pipeline
    {
    public:
        static std::unique_ptr<Pipeline> build(std::string_view backend,
                                               const char* title,
                                               const std::filesystem::path& shaders,
                                               std::string_view program);

        virtual ~Pipeline();

        Pipeline(const Pipeline&) = delete;
        Pipeline& operator=(const Pipeline&) = delete;

        bool pollEvents() const;

    protected:
        explicit Pipeline(const char* title, bool openGL = false);

        GLFWwindow* window = nullptr;
        int width = 0;
        int height = 0;

    private:
        friend class Renderer;

        // A resize can invalidate the current frame. Skip it and retry next tick.
        virtual bool begin(const Frame& frame) = 0;
        virtual void bind(const Frame& frame) = 0;
        virtual void draw() = 0;
        virtual void present() = 0;
    };
}
