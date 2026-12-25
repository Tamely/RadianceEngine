#include "Viewport.h"
#include "Panel.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>

#include <imgui.h>

#include <cfloat>

namespace
{
    void updateModifiers(ImGuiIO& io, Qt::KeyboardModifiers mods)
    {
        // Qt names Command "Control" on macOS. ImGui expects physical modifiers.
#ifdef Q_OS_MACOS
        io.AddKeyEvent(ImGuiMod_Super, mods.testFlag(Qt::ControlModifier));
        io.AddKeyEvent(ImGuiMod_Ctrl, mods.testFlag(Qt::MetaModifier));
#else
        io.AddKeyEvent(ImGuiMod_Ctrl, mods.testFlag(Qt::ControlModifier));
        io.AddKeyEvent(ImGuiMod_Super, mods.testFlag(Qt::MetaModifier));
#endif
        io.AddKeyEvent(ImGuiMod_Shift, mods.testFlag(Qt::ShiftModifier));
        io.AddKeyEvent(ImGuiMod_Alt, mods.testFlag(Qt::AltModifier));
    }

    ImGuiKey mapKey(int key)
    {
        if (key >= Qt::Key_A && key <= Qt::Key_Z)
            return ImGuiKey(ImGuiKey_A + (key - Qt::Key_A));
        if (key >= Qt::Key_0 && key <= Qt::Key_9)
            return ImGuiKey(ImGuiKey_0 + (key - Qt::Key_0));
        if (key >= Qt::Key_F1 && key <= Qt::Key_F12)
            return ImGuiKey(ImGuiKey_F1 + (key - Qt::Key_F1));

        switch (key)
        {
            case Qt::Key_Backtab:
            case Qt::Key_Tab: return ImGuiKey_Tab;
            case Qt::Key_Left: return ImGuiKey_LeftArrow;
            case Qt::Key_Right: return ImGuiKey_RightArrow;
            case Qt::Key_Up: return ImGuiKey_UpArrow;
            case Qt::Key_Down: return ImGuiKey_DownArrow;
            case Qt::Key_PageUp: return ImGuiKey_PageUp;
            case Qt::Key_PageDown: return ImGuiKey_PageDown;
            case Qt::Key_Home: return ImGuiKey_Home;
            case Qt::Key_End: return ImGuiKey_End;
            case Qt::Key_Insert: return ImGuiKey_Insert;
            case Qt::Key_Delete: return ImGuiKey_Delete;
            case Qt::Key_Backspace: return ImGuiKey_Backspace;
            case Qt::Key_Space: return ImGuiKey_Space;
            case Qt::Key_Return: return ImGuiKey_Enter;
            case Qt::Key_Enter: return ImGuiKey_KeypadEnter;
            case Qt::Key_Escape: return ImGuiKey_Escape;
            default: return ImGuiKey_None;
        }
    }
}

void app::Viewport::forwardInput(QEvent* event)
{
    auto& io = ImGui::GetIO();
    switch (event->type())
    {
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonDblClick:
        case QEvent::MouseButtonRelease:
        case QEvent::MouseMove:
        {
            const auto* mouse = static_cast<QMouseEvent*>(event);
            updateModifiers(io, mouse->modifiers());
            io.AddMousePosEvent(mouse->position().x(), mouse->position().y());
            if (event->type() == QEvent::MouseMove)
                break;

            const bool down = event->type() != QEvent::MouseButtonRelease;
            if (down && !isActive())
                requestActivate();
            switch (mouse->button())
            {
                case Qt::LeftButton: io.AddMouseButtonEvent(0, down); break;
                case Qt::RightButton: io.AddMouseButtonEvent(1, down); break;
                case Qt::MiddleButton: io.AddMouseButtonEvent(2, down); break;
                default: break;
            }
            break;
        }
        case QEvent::Wheel:
        {
            const auto* wheel = static_cast<QWheelEvent*>(event);
            updateModifiers(io, wheel->modifiers());
            io.AddMousePosEvent(wheel->position().x(), wheel->position().y());
            const auto delta = wheel->angleDelta();
            io.AddMouseWheelEvent(delta.x() / 120.0f, delta.y() / 120.0f);
            break;
        }
        case QEvent::KeyPress:
        case QEvent::KeyRelease:
        {
            const auto* key = static_cast<QKeyEvent*>(event);
            const bool down = event->type() == QEvent::KeyPress;
            if (key->key() == Qt::Key_F1)
            {
                if (down && !key->isAutoRepeat())
                    mFrame.mOverlay = mFrame.mOverlay ? nullptr : drawPanel;
                break;
            }

            updateModifiers(io, key->modifiers());
            const auto mapped = mapKey(key->key());
            if (mapped != ImGuiKey_None && !key->isAutoRepeat())
                io.AddKeyEvent(mapped, down);
            if (down && !key->text().isEmpty() && key->text().front().isPrint())
                io.AddInputCharactersUTF8(key->text().toUtf8().constData());
            break;
        }
        case QEvent::Leave:
            io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
            break;
        case QEvent::FocusIn:
        case QEvent::FocusOut:
            io.AddFocusEvent(event->type() == QEvent::FocusIn);
            break;
        default: break;
    }
}
