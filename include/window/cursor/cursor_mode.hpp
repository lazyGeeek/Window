#pragma once

#include <cstdint>

namespace Window::Cursor
{
    enum class ECursorMode : std::uint8_t
    {
        Normal,  // Visible, moves freely.
        Hidden,  // Invisible over the window, moves freely.
        Disabled // Invisible and captured: relative mouse mode, for cameras.
    };
} // namespace Window::Cursor
