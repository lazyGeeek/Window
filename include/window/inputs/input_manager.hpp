#pragma once

#include "window/inputs/key.hpp"
#include "window/inputs/key_state.hpp"
#include "window/inputs/mouse_button.hpp"
#include "window/inputs/mouse_button_state.hpp"
#include "window/sdl3.hpp"
#include "window/utils/non_copyable.hpp"

namespace Window::Inputs
{
    // Current key and mouse button state. SDL updates it while events are
    // processed, so the state is as of the last SDL3::PollEvents(). Keys are
    // reported only while the window has keyboard focus, buttons only while
    // it has mouse focus.
    class InputManager : public Utils::NonCopyable
    {
    public:
        InputManager(const SDL3& window);

        [[nodiscard]] EKeyState GetKeyState(EKey key) const;
        [[nodiscard]] EMouseButtonState
        GetMouseButtonState(EMouseButton button) const;

        [[nodiscard]] bool IsKeyPressed(EKey key) const;
        [[nodiscard]] bool IsKeyReleased(EKey key) const;
        [[nodiscard]] bool IsMouseButtonPressed(EMouseButton button) const;
        [[nodiscard]] bool IsMouseButtonReleased(EMouseButton button) const;

    private:
        const SDL3& m_window;
    };
} // namespace Window::Inputs
