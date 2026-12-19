#pragma once

#include "window/cursor/cursor_mode.hpp"
#include "window/cursor/cursor_shape.hpp"
#include "window/sdl3.hpp"
#include "window/utils/non_copyable.hpp"
#include "window/utils/types.hpp"

#include <unordered_map>

struct SDL_Cursor;

namespace Window::Cursor
{
    class Cursor : public Utils::NonCopyable
    {
    public:
        explicit Cursor(const SDL3& window);
        ~Cursor() override;

        // Position in the window's coordinates.
        void SetPosition(Utils::PositionDouble pos);
        [[nodiscard]] Utils::PositionDouble GetPosition() const;

        void SetMode(ECursorMode mode);
        [[nodiscard]] ECursorMode GetMode() const;

        void SetShape(ECursorShape cursor);

    private:
        [[nodiscard]] bool isWindowValid() const;

        const SDL3& m_window;
        ECursorMode m_mode = ECursorMode::Normal;
        Utils::PositionDouble m_lastPosition { .X = 0.0, .Y = 0.0 };
        // SDL's pointer state lags a warp until it handles the motion the warp
        // causes: until it moves off where it was, report the warp target.
        Utils::PositionDouble m_positionBeforeWarp { .X = 0.0, .Y = 0.0 };
        mutable bool m_warpPending = false;
        std::unordered_map<ECursorShape, SDL_Cursor*> m_cursors;
    };
} // namespace Window::Cursor
