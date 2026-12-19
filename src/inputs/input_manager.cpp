#include "window/inputs/input_manager.hpp"

#include "inputs/key_mapping.hpp"

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_mouse.h>

#include <span>

namespace Window::Inputs
{
    InputManager::InputManager(const SDL3& window) : m_window { window }
    {}

    EKeyState InputManager::GetKeyState(EKey key) const
    {
        SDL_Window* window = m_window.GetWindow();
        if (window == nullptr || SDL_GetKeyboardFocus() != window)
            return EKeyState::Released;

        const SDL_Scancode scancode = Mapping::ToScancode(key);
        if (scancode == SDL_SCANCODE_UNKNOWN)
            return EKeyState::Released;

        int count = 0;
        const bool* state = SDL_GetKeyboardState(&count);
        const std::span keys(state, static_cast<size_t>(count));
        const auto index = static_cast<size_t>(scancode);

        return index < keys.size() && keys[index] ? EKeyState::Pressed
                                                  : EKeyState::Released;
    }

    EMouseButtonState
    InputManager::GetMouseButtonState(EMouseButton button) const
    {
        SDL_Window* window = m_window.GetWindow();
        if (window == nullptr || SDL_GetMouseFocus() != window)
            return EMouseButtonState::Released;

        const Uint8 sdlButton = Mapping::ToSdlButton(button);
        if (sdlButton == 0)
            return EMouseButtonState::Released;

        const SDL_MouseButtonFlags buttons =
            SDL_GetMouseState(nullptr, nullptr);

        return (buttons & SDL_BUTTON_MASK(sdlButton)) != 0
                   ? EMouseButtonState::Pressed
                   : EMouseButtonState::Released;
    }

    bool InputManager::IsKeyPressed(EKey key) const
    {
        return GetKeyState(key) == EKeyState::Pressed;
    }

    bool InputManager::IsKeyReleased(EKey key) const
    {
        return GetKeyState(key) == EKeyState::Released;
    }

    bool InputManager::IsMouseButtonPressed(EMouseButton button) const
    {
        return GetMouseButtonState(button) == EMouseButtonState::Pressed;
    }

    bool InputManager::IsMouseButtonReleased(EMouseButton button) const
    {
        return GetMouseButtonState(button) == EMouseButtonState::Released;
    }
} // namespace Window::Inputs
