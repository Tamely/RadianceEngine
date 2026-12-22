#pragma once

namespace gfx
{
    struct Frame;

    // The backend owns the drawing resources for one presentation surface.
    class Pipeline
    {
    public:
        virtual ~Pipeline() = default;

        Pipeline(const Pipeline&) = delete;
        Pipeline& operator=(const Pipeline&) = delete;

    protected:
        Pipeline() = default;

    private:
        friend class Renderer;

        // A resize can invalidate the current frame. Skip it and retry next tick.
        virtual bool begin(const Frame& frame) = 0;
        virtual void bind(const Frame& frame) = 0;
        virtual void draw() = 0;
        virtual void present() = 0;
    };
}
