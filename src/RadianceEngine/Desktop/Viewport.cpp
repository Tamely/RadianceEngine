#include "Viewport.h"
#include "Panel.h"

#include <QCoreApplication>
#include <QPlatformSurfaceEvent>

#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/trigonometric.hpp>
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
    mSceneTimer.start();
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

void Viewport::updateUniforms()
{
    auto& uniforms = mFrame.mUniforms;
    const float seconds = static_cast<float>(mSceneTimer.nsecsElapsed()) * 1e-9f;
    const float aspect = static_cast<float>(mFrame.mWidth) / mFrame.mHeight;
    const glm::vec3 up{0.0f, 0.0f, 1.0f};

    uniforms.mModel = glm::rotate(glm::mat4{1.0f}, seconds * glm::radians(90.0f), up);
    uniforms.mView = glm::lookAtRH(glm::vec3{2.0f}, glm::vec3{0.0f}, up);
    uniforms.mProjection = glm::perspectiveRH_ZO(glm::radians(45.0f), aspect, 0.1f, 10.0f);
    // The Vulkan viewport has a positive height, so screen Y increases downwards.
    uniforms.mProjection[1][1] *= -1.0f;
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
    if (pixels.isEmpty())
        return;

    mFrame.mWidth = pixels.width();
    mFrame.mHeight = pixels.height();
    updateUniforms();

    auto& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(float(width()), float(height()));
    io.DisplayFramebufferScale = ImVec2(float(scale), float(scale));
    io.DeltaTime = mFrameTimer.isValid() ? float(mFrameTimer.nsecsElapsed()) * 1e-9f : 1.0f / 60.0f;
    mFrameTimer.start();

    gfx::Renderer::render(*mPipeline, mFrame);
    requestUpdate();
}
