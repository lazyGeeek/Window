#pragma once

#include "window/utils/non_copyable.hpp"
#include "window/utils/types.hpp"

#include <cstdint>
#include <string>
#include <vector>

#include <SDL3/SDL_video.h>

namespace Window
{
    struct VideoMode
    {
        Utils::SizeInt32 Size;
        int32_t RedBits;
        int32_t GreenBits;
        int32_t BlueBits;
        int32_t RefreshRate;
    };

    // A display, as SDL3 reports it. SDL3 has no gamma ramps and no physical
    // display size, so unlike the GLFW version this class has neither;
    // GetSize() is the display's size in screen coordinates.
    class Monitor : public Utils::NonCopyable
    {
    public:
        explicit Monitor(SDL_DisplayID display);
        explicit Monitor(Utils::PositionInt32 pos);

        // 0 when no display is connected or the video subsystem is not
        // initialized.
        static SDL_DisplayID GetPrimaryMonitor();
        [[nodiscard]] SDL_DisplayID GetMonitor() const;

        void UpdateMonitor(Utils::PositionInt32 pos);

        [[nodiscard]] bool IsPrimary() const;

        [[nodiscard]] Utils::SizeInt32 GetWorkareaSize() const;
        [[nodiscard]] Utils::PositionInt32 GetWorkareaPosition() const;
        [[nodiscard]] Utils::SizeInt32 GetSize() const;
        [[nodiscard]] Utils::ScaleFloat GetContentScale() const;
        [[nodiscard]] Utils::PositionInt32 GetPosition() const;

        [[nodiscard]] std::string GetName() const;
        [[nodiscard]] std::vector<VideoMode> GetVideoModes() const;
        [[nodiscard]] VideoMode GetVideoMode() const;

    private:
        SDL_DisplayID m_monitor = 0;
    };
} // namespace Window
