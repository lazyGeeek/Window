#pragma once

#include <cstdint>

namespace Window::Cursor
{
    enum class ECursorShape : std::uint8_t
    {
        Arrow,
        IBeam,
        CrossHair,
        Hand,
        HResize,
        VResize
    };
} // namespace Window::Cursor
