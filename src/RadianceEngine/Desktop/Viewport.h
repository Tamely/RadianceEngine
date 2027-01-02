#pragma once

#include <RenderKit/Renderer.h>
#include <RenderKit/Vulkan.h>

#include <QElapsedTimer>
#include <QVulkanInstance>
#include <QWindow>

#include <memory>

namespace app
{
    class Viewport final : public QWindow
    {
    public:
        Viewport();
        ~Viewport() override;

    private:
        void exposeEvent(QExposeEvent* event) override;
        void resizeEvent(QResizeEvent* event) override;
        bool event(QEvent* event) override;

        void forwardInput(QEvent* event);
        void updateUniforms();
        void render();

        // The engine instance outlives both the Qt wrapper and the surface's pipeline.
        gfx::VulkanInstance mInstance;
        QVulkanInstance mQtInstance;
        std::unique_ptr<gfx::Pipeline> mPipeline;
        gfx::Frame mFrame;
        QElapsedTimer mFrameTimer;
        QElapsedTimer mSceneTimer;
    };
}
