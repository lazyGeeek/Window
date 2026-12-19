#pragma once

#include "window/inputs/key.hpp"
#include "window/inputs/mouse_button.hpp"

#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_scancode.h>

#include <array>
#include <utility>

// Translation between SDL3 and the library's input enums. EKey keeps its
// GLFW-compatible values and names physical keys by their US-layout meaning,
// so it maps to SDL scancodes, which are physical too.
namespace Window::Inputs::Mapping
{
    using KeyPair = std::pair<SDL_Scancode, EKey>;

    // clang-format off
    inline constexpr std::array KeyTable {
        KeyPair { SDL_SCANCODE_SPACE, EKey::Space },
        KeyPair { SDL_SCANCODE_APOSTROPHE, EKey::Apostrophe },
        KeyPair { SDL_SCANCODE_COMMA, EKey::Comma },
        KeyPair { SDL_SCANCODE_MINUS, EKey::Minus },
        KeyPair { SDL_SCANCODE_PERIOD, EKey::Period },
        KeyPair { SDL_SCANCODE_SLASH, EKey::Slash },
        KeyPair { SDL_SCANCODE_0, EKey::Key0 },
        KeyPair { SDL_SCANCODE_1, EKey::Key1 },
        KeyPair { SDL_SCANCODE_2, EKey::Key2 },
        KeyPair { SDL_SCANCODE_3, EKey::Key3 },
        KeyPair { SDL_SCANCODE_4, EKey::Key4 },
        KeyPair { SDL_SCANCODE_5, EKey::Key5 },
        KeyPair { SDL_SCANCODE_6, EKey::Key6 },
        KeyPair { SDL_SCANCODE_7, EKey::Key7 },
        KeyPair { SDL_SCANCODE_8, EKey::Key8 },
        KeyPair { SDL_SCANCODE_9, EKey::Key9 },
        KeyPair { SDL_SCANCODE_SEMICOLON, EKey::Semicolon },
        KeyPair { SDL_SCANCODE_EQUALS, EKey::Equal },
        KeyPair { SDL_SCANCODE_A, EKey::A },
        KeyPair { SDL_SCANCODE_B, EKey::B },
        KeyPair { SDL_SCANCODE_C, EKey::C },
        KeyPair { SDL_SCANCODE_D, EKey::D },
        KeyPair { SDL_SCANCODE_E, EKey::E },
        KeyPair { SDL_SCANCODE_F, EKey::F },
        KeyPair { SDL_SCANCODE_G, EKey::G },
        KeyPair { SDL_SCANCODE_H, EKey::H },
        KeyPair { SDL_SCANCODE_I, EKey::I },
        KeyPair { SDL_SCANCODE_J, EKey::J },
        KeyPair { SDL_SCANCODE_K, EKey::K },
        KeyPair { SDL_SCANCODE_L, EKey::L },
        KeyPair { SDL_SCANCODE_M, EKey::M },
        KeyPair { SDL_SCANCODE_N, EKey::N },
        KeyPair { SDL_SCANCODE_O, EKey::O },
        KeyPair { SDL_SCANCODE_P, EKey::P },
        KeyPair { SDL_SCANCODE_Q, EKey::Q },
        KeyPair { SDL_SCANCODE_R, EKey::R },
        KeyPair { SDL_SCANCODE_S, EKey::S },
        KeyPair { SDL_SCANCODE_T, EKey::T },
        KeyPair { SDL_SCANCODE_U, EKey::U },
        KeyPair { SDL_SCANCODE_V, EKey::V },
        KeyPair { SDL_SCANCODE_W, EKey::W },
        KeyPair { SDL_SCANCODE_X, EKey::X },
        KeyPair { SDL_SCANCODE_Y, EKey::Y },
        KeyPair { SDL_SCANCODE_Z, EKey::Z },
        KeyPair { SDL_SCANCODE_LEFTBRACKET, EKey::LeftBracket },
        KeyPair { SDL_SCANCODE_BACKSLASH, EKey::BackSlash },
        KeyPair { SDL_SCANCODE_RIGHTBRACKET, EKey::RightBracket },
        KeyPair { SDL_SCANCODE_GRAVE, EKey::GraveAccent },
        KeyPair { SDL_SCANCODE_NONUSBACKSLASH, EKey::World1 },
        KeyPair { SDL_SCANCODE_NONUSHASH, EKey::World2 },
        KeyPair { SDL_SCANCODE_ESCAPE, EKey::Escape },
        KeyPair { SDL_SCANCODE_RETURN, EKey::Enter },
        KeyPair { SDL_SCANCODE_TAB, EKey::Tab },
        KeyPair { SDL_SCANCODE_BACKSPACE, EKey::Backspace },
        KeyPair { SDL_SCANCODE_INSERT, EKey::Insert },
        KeyPair { SDL_SCANCODE_DELETE, EKey::Delete },
        KeyPair { SDL_SCANCODE_RIGHT, EKey::Right },
        KeyPair { SDL_SCANCODE_LEFT, EKey::Left },
        KeyPair { SDL_SCANCODE_DOWN, EKey::Down },
        KeyPair { SDL_SCANCODE_UP, EKey::Up },
        KeyPair { SDL_SCANCODE_PAGEUP, EKey::PageUp },
        KeyPair { SDL_SCANCODE_PAGEDOWN, EKey::PageDown },
        KeyPair { SDL_SCANCODE_HOME, EKey::Home },
        KeyPair { SDL_SCANCODE_END, EKey::End },
        KeyPair { SDL_SCANCODE_CAPSLOCK, EKey::CapsLock },
        KeyPair { SDL_SCANCODE_SCROLLLOCK, EKey::ScrollLock },
        KeyPair { SDL_SCANCODE_NUMLOCKCLEAR, EKey::NumLock },
        KeyPair { SDL_SCANCODE_PRINTSCREEN, EKey::PrintScreen },
        KeyPair { SDL_SCANCODE_PAUSE, EKey::Pause },
        KeyPair { SDL_SCANCODE_F1, EKey::F1 },
        KeyPair { SDL_SCANCODE_F2, EKey::F2 },
        KeyPair { SDL_SCANCODE_F3, EKey::F3 },
        KeyPair { SDL_SCANCODE_F4, EKey::F4 },
        KeyPair { SDL_SCANCODE_F5, EKey::F5 },
        KeyPair { SDL_SCANCODE_F6, EKey::F6 },
        KeyPair { SDL_SCANCODE_F7, EKey::F7 },
        KeyPair { SDL_SCANCODE_F8, EKey::F8 },
        KeyPair { SDL_SCANCODE_F9, EKey::F9 },
        KeyPair { SDL_SCANCODE_F10, EKey::F10 },
        KeyPair { SDL_SCANCODE_F11, EKey::F11 },
        KeyPair { SDL_SCANCODE_F12, EKey::F12 },
        KeyPair { SDL_SCANCODE_F13, EKey::F13 },
        KeyPair { SDL_SCANCODE_F14, EKey::F14 },
        KeyPair { SDL_SCANCODE_F15, EKey::F15 },
        KeyPair { SDL_SCANCODE_F16, EKey::F16 },
        KeyPair { SDL_SCANCODE_F17, EKey::F17 },
        KeyPair { SDL_SCANCODE_F18, EKey::F18 },
        KeyPair { SDL_SCANCODE_F19, EKey::F19 },
        KeyPair { SDL_SCANCODE_F20, EKey::F20 },
        KeyPair { SDL_SCANCODE_F21, EKey::F21 },
        KeyPair { SDL_SCANCODE_F22, EKey::F22 },
        KeyPair { SDL_SCANCODE_F23, EKey::F23 },
        KeyPair { SDL_SCANCODE_F24, EKey::F24 },
        KeyPair { SDL_SCANCODE_KP_0, EKey::KP0 },
        KeyPair { SDL_SCANCODE_KP_1, EKey::KP1 },
        KeyPair { SDL_SCANCODE_KP_2, EKey::KP2 },
        KeyPair { SDL_SCANCODE_KP_3, EKey::KP3 },
        KeyPair { SDL_SCANCODE_KP_4, EKey::KP4 },
        KeyPair { SDL_SCANCODE_KP_5, EKey::KP5 },
        KeyPair { SDL_SCANCODE_KP_6, EKey::KP6 },
        KeyPair { SDL_SCANCODE_KP_7, EKey::KP7 },
        KeyPair { SDL_SCANCODE_KP_8, EKey::KP8 },
        KeyPair { SDL_SCANCODE_KP_9, EKey::KP9 },
        KeyPair { SDL_SCANCODE_KP_PERIOD, EKey::KPDecimal },
        KeyPair { SDL_SCANCODE_KP_DIVIDE, EKey::KPDivide },
        KeyPair { SDL_SCANCODE_KP_MULTIPLY, EKey::KPMultiply },
        KeyPair { SDL_SCANCODE_KP_MINUS, EKey::KPSubtract },
        KeyPair { SDL_SCANCODE_KP_PLUS, EKey::KPAdd },
        KeyPair { SDL_SCANCODE_KP_ENTER, EKey::KPEnter },
        KeyPair { SDL_SCANCODE_KP_EQUALS, EKey::KPEqual },
        KeyPair { SDL_SCANCODE_LSHIFT, EKey::LeftShift },
        KeyPair { SDL_SCANCODE_LCTRL, EKey::LeftControl },
        KeyPair { SDL_SCANCODE_LALT, EKey::LeftAlt },
        KeyPair { SDL_SCANCODE_LGUI, EKey::LeftSuper },
        KeyPair { SDL_SCANCODE_RSHIFT, EKey::RightShift },
        KeyPair { SDL_SCANCODE_RCTRL, EKey::RightControl },
        KeyPair { SDL_SCANCODE_RALT, EKey::RightAlt },
        KeyPair { SDL_SCANCODE_RGUI, EKey::RightSuper },
        KeyPair { SDL_SCANCODE_MENU, EKey::Menu },
    };
    // clang-format on

    [[nodiscard]] constexpr EKey ToKey(SDL_Scancode scancode)
    {
        for (const auto& [code, key] : KeyTable) {
            if (code == scancode)
                return key;
        }
        return EKey::Unknown;
    }

    [[nodiscard]] constexpr SDL_Scancode ToScancode(EKey key)
    {
        for (const auto& [code, mapped] : KeyTable) {
            if (mapped == key)
                return code;
        }
        return SDL_SCANCODE_UNKNOWN;
    }

    // SDL numbers buttons from 1 (left, middle, right, X1, X2); EMouseButton
    // follows GLFW (left 0, right 1, middle 2, then 3...).
    [[nodiscard]] constexpr EMouseButton ToMouseButton(Uint8 button)
    {
        switch (button) {
        case SDL_BUTTON_LEFT:
            return EMouseButton::Left;
        case SDL_BUTTON_RIGHT:
            return EMouseButton::Right;
        case SDL_BUTTON_MIDDLE:
            return EMouseButton::Middle;
        case SDL_BUTTON_X1:
            return EMouseButton::B4;
        case SDL_BUTTON_X2:
            return EMouseButton::B5;
        default:
            return EMouseButton::Unknown;
        }
    }

    // 0 for buttons SDL does not have.
    [[nodiscard]] constexpr Uint8 ToSdlButton(EMouseButton button)
    {
        switch (button) {
        case EMouseButton::Left:
            return SDL_BUTTON_LEFT;
        case EMouseButton::Right:
            return SDL_BUTTON_RIGHT;
        case EMouseButton::Middle:
            return SDL_BUTTON_MIDDLE;
        case EMouseButton::B4:
            return SDL_BUTTON_X1;
        case EMouseButton::B5:
            return SDL_BUTTON_X2;
        default:
            return 0;
        }
    }
} // namespace Window::Inputs::Mapping
