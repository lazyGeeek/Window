#include "window/monitor.hpp"

#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_stdinc.h>

#include <bit>
#include <cmath>
#include <span>

namespace Window
{
    namespace
    {
        VideoMode toVideoMode(const SDL_DisplayMode& mode)
        {
            int bpp = 0;
            Uint32 red = 0;
            Uint32 green = 0;
            Uint32 blue = 0;
            Uint32 alpha = 0;
            SDL_GetMasksForPixelFormat(mode.format, &bpp, &red, &green, &blue,
                                       &alpha);

            return { .Size = { .Width = mode.w, .Height = mode.h },
                     .RedBits = std::popcount(red),
                     .GreenBits = std::popcount(green),
                     .BlueBits = std::popcount(blue),
                     .RefreshRate =
                         static_cast<int32_t>(std::lround(mode.refresh_rate)) };
        }

        SDL_Rect displayBounds(SDL_DisplayID display)
        {
            SDL_Rect rect { .x = 0, .y = 0, .w = 0, .h = 0 };
            if (display != 0)
                SDL_GetDisplayBounds(display, &rect);
            return rect;
        }

        SDL_Rect usableBounds(SDL_DisplayID display)
        {
            SDL_Rect rect { .x = 0, .y = 0, .w = 0, .h = 0 };
            if (display != 0)
                SDL_GetDisplayUsableBounds(display, &rect);
            return rect;
        }
    } // namespace

    Monitor::Monitor(SDL_DisplayID display) : m_monitor { display }
    {}

    Monitor::Monitor(Utils::PositionInt32 pos)
    {
        UpdateMonitor(pos);
    }

    SDL_DisplayID Monitor::GetPrimaryMonitor()
    {
        return SDL_GetPrimaryDisplay();
    }

    SDL_DisplayID Monitor::GetMonitor() const
    {
        return m_monitor;
    }

    void Monitor::UpdateMonitor(Utils::PositionInt32 pos)
    {
        const SDL_Point point { .x = pos.X, .y = pos.Y };
        SDL_DisplayID display = SDL_GetDisplayForPoint(&point);

        m_monitor = display != 0 ? display : SDL_GetPrimaryDisplay();
    }

    bool Monitor::IsPrimary() const
    {
        return m_monitor != 0 && m_monitor == SDL_GetPrimaryDisplay();
    }

    Utils::SizeInt32 Monitor::GetWorkareaSize() const
    {
        const SDL_Rect rect = usableBounds(m_monitor);
        return { .Width = rect.w, .Height = rect.h };
    }

    Utils::PositionInt32 Monitor::GetWorkareaPosition() const
    {
        const SDL_Rect rect = usableBounds(m_monitor);
        return { .X = rect.x, .Y = rect.y };
    }

    Utils::SizeInt32 Monitor::GetSize() const
    {
        const SDL_Rect rect = displayBounds(m_monitor);
        return { .Width = rect.w, .Height = rect.h };
    }

    Utils::ScaleFloat Monitor::GetContentScale() const
    {
        const float scale =
            m_monitor != 0 ? SDL_GetDisplayContentScale(m_monitor) : 0.0f;
        return { .X = scale, .Y = scale };
    }

    Utils::PositionInt32 Monitor::GetPosition() const
    {
        const SDL_Rect rect = displayBounds(m_monitor);
        return { .X = rect.x, .Y = rect.y };
    }

    std::string Monitor::GetName() const
    {
        const char* name =
            m_monitor != 0 ? SDL_GetDisplayName(m_monitor) : nullptr;
        return name != nullptr ? name : "";
    }

    std::vector<VideoMode> Monitor::GetVideoModes() const
    {
        std::vector<VideoMode> modes;
        if (m_monitor == 0)
            return modes;

        int count = 0;
        SDL_DisplayMode** list =
            SDL_GetFullscreenDisplayModes(m_monitor, &count);
        if (list == nullptr)
            return modes;

        for (const SDL_DisplayMode* mode :
             std::span(list, static_cast<size_t>(count)))
            modes.push_back(toVideoMode(*mode));

        SDL_free(static_cast<void*>(list));

        // Some drivers (offscreen, dummy) list no fullscreen modes; the
        // desktop mode is always valid.
        if (modes.empty())
            modes.push_back(GetVideoMode());

        return modes;
    }

    VideoMode Monitor::GetVideoMode() const
    {
        const SDL_DisplayMode* mode =
            m_monitor != 0 ? SDL_GetCurrentDisplayMode(m_monitor) : nullptr;

        if (mode == nullptr)
            return { .Size = { .Width = 0, .Height = 0 },
                     .RedBits = 0,
                     .GreenBits = 0,
                     .BlueBits = 0,
                     .RefreshRate = 0 };

        return toVideoMode(*mode);
    }
} // namespace Window
