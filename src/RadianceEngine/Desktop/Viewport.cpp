#include "Viewport.h"
#include "Panel.h"

#include <QCoreApplication>
#include <QPlatformSurfaceEvent>

#include <imgui.h>
#include <spdlog/spdlog.h>

#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string>

using namespace app;

Viewport::Viewport()
{
    mQtInstance.setVkInstance(mInstance.handle());
    if (!mQtInstance.create())
        throw std::runtime_error("Qt could not adopt the Vulkan instance (VkResult " +
                                 std::to_string(mQtInstance.errorCode()) + ")");

    // Embedding the window can create the native surface immediately.
    setSurfaceType(QSurface::VulkanSurface);
    setVulkanInstance(&mQtInstance);
    mFrame.mOverlay = drawPanel;

    mFrame.mVertices.edit() = {
        {{-0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}},
        {{0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}},
        {{0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}},
        {{-0.5f, 0.5f}, {1.0f, 1.0f, 1.0f}},
    };

    mFrame.mIndices.edit() = {0, 1, 2, 2, 3, 0};
}

Viewport::~Viewport()
{
    // Release the swapchain and native surface before the instance members go away.
    mPipeline.reset();
    destroy();
    setVulkanInstance(nullptr);
}

void Viewport::exposeEvent(QExposeEvent*)
{
    if (isExposed())
        requestUpdate();
    else
        mFrameTimer.invalidate();
}

void Viewport::resizeEvent(QResizeEvent*)
{
    if (isExposed())
        requestUpdate();
}

bool Viewport::event(QEvent* event)
{
    switch (event->type())
    {
        case QEvent::PlatformSurface:
        {
            const auto* surface = static_cast<QPlatformSurfaceEvent*>(event);
            if (surface->surfaceEventType() == QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed)
                mPipeline.reset();
            break;
        }
        case QEvent::UpdateRequest:
            // Exceptions must not escape through Qt's event dispatcher.
            try
            {
                render();
            }
            catch (const std::exception& error)
            {
                spdlog::error("Viewport rendering failed. {}", error.what());
                QCoreApplication::exit(EXIT_FAILURE);
            }
            break;
        default:
            if (mPipeline)
                forwardInput(event);
            break;
    }

    return QWindow::event(event);
}

void Viewport::render()
{
    if (!isExposed() || size().isEmpty())
        return;

    if (!mPipeline)
    {
        const auto surface = QVulkanInstance::surfaceForWindow(this);
        if (!surface)
            throw std::runtime_error("Qt could not create the Vulkan surface");

        const std::filesystem::path directory = QCoreApplication::applicationDirPath().toStdString();
        mPipeline = mInstance.createPipeline(surface, directory / "shaders", "main");
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    }

    // ImGui and pointer events use logical coordinates. Vulkan uses drawable pixels.
    const auto scale = devicePixelRatio();
    const auto pixels = size() * scale;
    mFrame.mWidth = pixels.width();
    mFrame.mHeight = pixels.height();

    auto& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(float(width()), float(height()));
    io.DisplayFramebufferScale = ImVec2(float(scale), float(scale));
    io.DeltaTime = mFrameTimer.isValid() ? float(mFrameTimer.nsecsElapsed()) * 1e-9f : 1.0f / 60.0f;
    mFrameTimer.start();

    gfx::Renderer::render(*mPipeline, mFrame);
    requestUpdate();
}
