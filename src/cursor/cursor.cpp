#include "window/cursor/cursor.hpp"

#include <SDL3/SDL_mouse.h>

#include <array>
#include <utility>

namespace Window::Cursor
{
    namespace
    {
        constexpr std::array<std::pair<ECursorShape, SDL_SystemCursor>, 6>
            ShapeTable { {
                { ECursorShape::Arrow, SDL_SYSTEM_CURSOR_DEFAULT },
                { ECursorShape::IBeam, SDL_SYSTEM_CURSOR_TEXT },
                { ECursorShape::CrossHair, SDL_SYSTEM_CURSOR_CROSSHAIR },
                { ECursorShape::Hand, SDL_SYSTEM_CURSOR_POINTER },
                { ECursorShape::HResize, SDL_SYSTEM_CURSOR_EW_RESIZE },
                { ECursorShape::VResize, SDL_SYSTEM_CURSOR_NS_RESIZE },
            } };
    } // namespace

    Cursor::Cursor(const SDL3& window) : m_window { window }
    {
        // Some video drivers (offscreen, dummy) have no system cursors; the
        // shape is then left unchanged.
        for (const auto& [shape, systemCursor] : ShapeTable)
            m_cursors[shape] = SDL_CreateSystemCursor(systemCursor);
    }

    Cursor::~Cursor()
    {
        for (auto& [shape, cursor] : m_cursors) {
            if (cursor != nullptr)
                SDL_DestroyCursor(cursor);
            cursor = nullptr;
        }
    }

    void Cursor::SetPosition(Utils::PositionDouble pos)
    {
        if (!isWindowValid())
            return;

        float x = 0.0f;
        float y = 0.0f;
        SDL_GetMouseState(&x, &y);
        m_positionBeforeWarp = { .X = static_cast<double>(x),
                                 .Y = static_cast<double>(y) };

        SDL_WarpMouseInWindow(m_window.GetWindow(), static_cast<float>(pos.X),
                              static_cast<float>(pos.Y));
        m_lastPosition = pos;
        m_warpPending = true;
    }

    Utils::PositionDouble Cursor::GetPosition() const
    {
        if (!isWindowValid())
            return { .X = 0.0, .Y = 0.0 };

        // SDL only tracks the pointer over the window that has mouse focus.
        // Without focus (a hidden or headless window) the last position this
        // class set is the best answer.
        if (SDL_GetMouseFocus() != m_window.GetWindow())
            return m_lastPosition;

        float x = 0.0f;
        float y = 0.0f;
        SDL_GetMouseState(&x, &y);
        const Utils::PositionDouble current { .X = static_cast<double>(x),
                                              .Y = static_cast<double>(y) };

        // SDL updates its state when it handles the motion a warp causes, which
        // can come after SetPosition returns (X11). Until then the target is
        // the better answer.
        if (m_warpPending) {
            if (current == m_positionBeforeWarp)
                return m_lastPosition;
            m_warpPending = false;
        }
        return current;
    }

    void Cursor::SetMode(ECursorMode mode)
    {
        if (!isWindowValid())
            return;

        SDL_Window* window = m_window.GetWindow();

        switch (mode) {
        case ECursorMode::Normal:
            SDL_SetWindowRelativeMouseMode(window, false);
            SDL_ShowCursor();
            break;
        case ECursorMode::Hidden:
            SDL_SetWindowRelativeMouseMode(window, false);
            SDL_HideCursor();
            break;
        case ECursorMode::Disabled:
            SDL_SetWindowRelativeMouseMode(window, true);
            break;
        }

        m_mode = mode;
    }

    ECursorMode Cursor::GetMode() const
    {
        return m_mode;
    }

    void Cursor::SetShape(ECursorShape cursorShape)
    {
        if (!isWindowValid())
            return;

        auto it = m_cursors.find(cursorShape);
        if (it != m_cursors.end() && it->second != nullptr)
            SDL_SetCursor(it->second);
    }

    bool Cursor::isWindowValid() const
    {
        return m_window.GetWindow() != nullptr;
    }
} // namespace Window::Cursor
