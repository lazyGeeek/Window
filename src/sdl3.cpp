#include "window/sdl3.hpp"
#include "window/eventing/input_events.hpp"
#include "window/eventing/window_events.hpp"

#include "inputs/key_mapping.hpp"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>

#include <array>
#include <format>
#include <mutex>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Window
{
    namespace
    {
        // SDL has one event queue per process. Every window registers here,
        // so whichever window polls hands each event to the window it
        // belongs to. Windows are created, polled and destroyed on the main
        // thread; the mutex only guards against misuse.
        std::mutex g_windowsMutex;
        std::unordered_map<SDL_WindowID, SDL3*> g_windows;

        SDL3* findWindow(SDL_WindowID id)
        {
            std::scoped_lock lock(g_windowsMutex);
            auto it = g_windows.find(id);
            return it != g_windows.end() ? it->second : nullptr;
        }

        [[noreturn]] void throwSdlError(const char* what)
        {
            throw std::runtime_error(
                std::format("SDL3 ERROR :: {} :: {}", what, SDL_GetError()));
        }

        // SDL uses 0 for "no limit".
        int limitValue(int32_t value)
        {
            return value == SDL3::DONT_CARE ? 0 : value;
        }

        // The window a raw event belongs to, or 0 for global events.
        SDL_WindowID eventWindowID(const SDL_Event& event)
        {
            if (event.type >= SDL_EVENT_WINDOW_FIRST &&
                event.type <= SDL_EVENT_WINDOW_LAST)
                return event.window.windowID;

            switch (event.type) {
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:
                return event.key.windowID;
            case SDL_EVENT_MOUSE_MOTION:
                return event.motion.windowID;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
                return event.button.windowID;
            case SDL_EVENT_MOUSE_WHEEL:
                return event.wheel.windowID;
            default:
                return 0;
            }
        }
    } // namespace

    SDL3::SDL3(const WindowInit& windowInit)
    {
        parseInit(windowInit);

        if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
            throwSdlError("Failed to initialize the video subsystem");

        try {
            createSDLWindow();
        } catch (...) {
            destroySDLWindow();
            SDL_QuitSubSystem(SDL_INIT_VIDEO);
            throw;
        }

        {
            std::scoped_lock lock(g_windowsMutex);
            g_windows[m_windowID] = this;
        }

        AddListener([this](Eventing::IEvent& event) {
            if (event.GetEventType() == Eventing::EEventType::WindowMove) {
                const auto& move =
                    dynamic_cast<Eventing::WindowMoveEvent&>(event);
                onMove(move.GetPosition());
            } else if (event.GetEventType() ==
                       Eventing::EEventType::WindowResize) {
                const auto& resize =
                    dynamic_cast<Eventing::WindowResizeEvent&>(event);
                onResize(resize.GetSize());
            }
        });
    }

    SDL3::~SDL3()
    {
        RemoveAllListeners();

        {
            std::scoped_lock lock(g_windowsMutex);
            g_windows.erase(m_windowID);
        }

        destroySDLWindow();
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }

    void SDL3::parseInit(const WindowInit& windowInit)
    {
        m_title = windowInit.Title;
        m_size = windowInit.Size;

        if (m_size.Width <= 0 || m_size.Height <= 0)
            throw std::invalid_argument(
                "SDL3 ERROR :: Window size must be positive");
    }

    void SDL3::createSDLWindow()
    {
        SDL_WindowFlags flags = SDL_WINDOW_HIGH_PIXEL_DENSITY;
        if (m_resizable)
            flags |= SDL_WINDOW_RESIZABLE;
        if (!m_visible)
            flags |= SDL_WINDOW_HIDDEN;

#ifdef WINDOW_USE_VULKAN
        flags |= SDL_WINDOW_VULKAN;
        m_window = SDL_CreateWindow(m_title.c_str(), m_size.Width,
                                    m_size.Height, flags);
        if (m_window == nullptr)
            throwSdlError("Failed to create a Vulkan window");
#else
        flags |= SDL_WINDOW_OPENGL;

        SDL_GL_ResetAttributes();
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                            SDL_GL_CONTEXT_PROFILE_CORE);
#ifdef __APPLE__
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS,
                            SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
        SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

        // The pixel format is chosen with the window, so multisampling is
        // requested here; without it if the driver has no such format.
        for (int32_t samples : { m_samples, 0 }) {
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, samples > 0 ? 1 : 0);
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, samples);
            m_window = SDL_CreateWindow(m_title.c_str(), m_size.Width,
                                        m_size.Height, flags);
            if (m_window != nullptr) {
                m_samples = samples;
                break;
            }
        }

        if (m_window == nullptr)
            throwSdlError("Failed to create an OpenGL window");

        // The newest OpenGL core profile the driver supports. Not every driver
        // has 4.6: macOS and virtual machines stop at 4.1, for example.
        constexpr std::array<std::pair<int, int>, 7> glVersions { {
            { 4, 6 },
            { 4, 5 },
            { 4, 3 },
            { 4, 1 },
            { 4, 0 },
            { 3, 3 },
            { 3, 2 },
        } };

        for (const auto& [major, minor] : glVersions) {
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, major);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, minor);
            m_context = SDL_GL_CreateContext(m_window);
            if (m_context != nullptr)
                break;
        }

        if (m_context == nullptr)
            throwSdlError("Failed to create an OpenGL context (needs a 3.2+ "
                          "core profile)");
#endif

        m_windowID = SDL_GetWindowID(m_window);

        if (m_pos == Utils::PositionInt32 { .X = DONT_CARE, .Y = DONT_CARE })
            SDL_GetWindowPosition(m_window, &m_pos.X, &m_pos.Y);
        else
            SDL_SetWindowPosition(m_window, m_pos.X, m_pos.Y);

        SDL_SetWindowMinimumSize(m_window, limitValue(m_minSize.Width),
                                 limitValue(m_minSize.Height));
        SDL_SetWindowMaximumSize(m_window, limitValue(m_maxSize.Width),
                                 limitValue(m_maxSize.Height));

        m_monitor = std::make_unique<Monitor>(m_pos);

        if (m_fullscreen)
            SetFullscreen(true);
    }

    void SDL3::destroySDLWindow()
    {
#ifndef WINDOW_USE_VULKAN
        if (m_context != nullptr) {
            SDL_GL_DestroyContext(m_context);
            m_context = nullptr;
        }
#endif
        if (m_window != nullptr) {
            SDL_DestroyWindow(m_window);
            m_window = nullptr;
        }
    }

    void SDL3::PollEvents()
    {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                // The user asked the application to quit: every window
                // should close.
                std::vector<SDL3*> windows;
                {
                    std::scoped_lock lock(g_windowsMutex);
                    for (const auto& entry : g_windows)
                        windows.push_back(entry.second);
                }
                for (SDL3* window : windows)
                    window->handleEvent(event);
                continue;
            }

            const SDL_WindowID id = eventWindowID(event);
            if (id == 0)
                continue;

            if (SDL3* window = findWindow(id))
                window->handleEvent(event);
        }
    }

    void SDL3::handleEvent(const SDL_Event& event)
    {
        switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
            // GLFW reported repeats separately; key events stay press/release.
            if (!event.key.repeat) {
                Eventing::KeyPressEvent pressEvent(
                    Inputs::Mapping::ToKey(event.key.scancode));
                Invoke(pressEvent);
            }
            break;
        case SDL_EVENT_KEY_UP: {
            Eventing::KeyReleaseEvent releaseEvent(
                Inputs::Mapping::ToKey(event.key.scancode));
            Invoke(releaseEvent);
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            Eventing::MousePressEvent pressEvent(
                Inputs::Mapping::ToMouseButton(event.button.button));
            Invoke(pressEvent);
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_UP: {
            Eventing::MouseReleaseEvent releaseEvent(
                Inputs::Mapping::ToMouseButton(event.button.button));
            Invoke(releaseEvent);
            break;
        }
        case SDL_EVENT_MOUSE_MOTION: {
            Eventing::MouseMoveEvent moveEvent(
                { .X = static_cast<double>(event.motion.x),
                  .Y = static_cast<double>(event.motion.y) });
            Invoke(moveEvent);
            break;
        }
        case SDL_EVENT_MOUSE_WHEEL: {
            const double direction =
                event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1.0 : 1.0;
            Eventing::MouseScrollEvent scrollEvent(
                { .X = direction * static_cast<double>(event.wheel.x),
                  .Y = direction * static_cast<double>(event.wheel.y) });
            Invoke(scrollEvent);
            break;
        }
        case SDL_EVENT_WINDOW_RESIZED: {
            Eventing::WindowResizeEvent resizeEvent(
                { .Width = event.window.data1, .Height = event.window.data2 });
            Invoke(resizeEvent);
            break;
        }
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: {
            Eventing::FramebufferResizeEvent resizeEvent(
                { .Width = event.window.data1, .Height = event.window.data2 });
            Invoke(resizeEvent);
            break;
        }
        case SDL_EVENT_WINDOW_MOVED: {
            Eventing::WindowMoveEvent moveEvent(
                { .X = event.window.data1, .Y = event.window.data2 });
            Invoke(moveEvent);
            break;
        }
        case SDL_EVENT_WINDOW_MINIMIZED: {
            Eventing::WindowMinimizeEvent minimizeEvent;
            Invoke(minimizeEvent);
            break;
        }
        case SDL_EVENT_WINDOW_MAXIMIZED: {
            Eventing::WindowMaximizeEvent maximizeEvent;
            Invoke(maximizeEvent);
            break;
        }
        case SDL_EVENT_WINDOW_RESTORED: {
            Eventing::WindowRestoreEvent restoreEvent;
            Invoke(restoreEvent);
            break;
        }
        case SDL_EVENT_WINDOW_FOCUS_GAINED: {
            Eventing::WindowGainFocusEvent gainEvent;
            Invoke(gainEvent);
            break;
        }
        case SDL_EVENT_WINDOW_FOCUS_LOST: {
            Eventing::WindowLostFocusEvent lostEvent;
            Invoke(lostEvent);
            break;
        }
        case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
            if (m_monitor)
                m_monitor->UpdateMonitor(GetPosition());
            break;
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        case SDL_EVENT_QUIT: {
            m_shouldClose = true;
            Eventing::WindowCloseEvent closeEvent;
            Invoke(closeEvent);
            break;
        }
        default:
            break;
        }
    }

    void SDL3::onResize(Utils::SizeInt32 size)
    {
        if (m_fullscreen)
            return;

        m_size = size;
    }

    void SDL3::onMove(Utils::PositionInt32 pos)
    {
        if (m_fullscreen)
            return;

        m_pos = pos;

        if (m_monitor)
            m_monitor->UpdateMonitor(m_pos);
    }

    void SDL3::CloseWindow()
    {
        m_shouldClose = true;
    }

    void SDL3::MakeCurrentContext() const
    {
#ifndef WINDOW_USE_VULKAN
        if (!SDL_GL_MakeCurrent(m_window, m_context))
            throwSdlError("Failed to make the OpenGL context current");
#endif
    }

    void SDL3::ClearCurrentContext() const
    {
#ifndef WINDOW_USE_VULKAN
        SDL_GL_MakeCurrent(m_window, nullptr);
#endif
    }

    void SDL3::SetSize(Utils::SizeInt32 size)
    {
        SDL_SetWindowSize(m_window, size.Width, size.Height);
        SDL_SyncWindow(m_window);
    }

    void SDL3::SetPosition(Utils::PositionInt32 pos)
    {
        SDL_SetWindowPosition(m_window, pos.X, pos.Y);
        SDL_SyncWindow(m_window);
    }

    void SDL3::SetMinimumSize(Utils::SizeInt32 size)
    {
        m_minSize = size;
        SDL_SetWindowMinimumSize(m_window, limitValue(m_minSize.Width),
                                 limitValue(m_minSize.Height));
    }

    void SDL3::SetMaximumSize(Utils::SizeInt32 size)
    {
        m_maxSize = size;
        SDL_SetWindowMaximumSize(m_window, limitValue(m_maxSize.Width),
                                 limitValue(m_maxSize.Height));
    }

    void SDL3::SetFullscreen(bool value)
    {
        // Borderless fullscreen on the window's display, in its desktop mode.
        if (SDL_SetWindowFullscreen(m_window, value))
            m_fullscreen = value;
        SDL_SyncWindow(m_window);
    }

    void SDL3::SetTitle(const std::string& title)
    {
        m_title = title;
        SDL_SetWindowTitle(m_window, title.c_str());
    }

    void SDL3::SetVsync(bool vsync)
    {
        m_vsync = vsync;
#ifndef WINDOW_USE_VULKAN
        SDL_GL_SetSwapInterval(vsync ? 1 : 0);
#endif
    }

    void SDL3::SetShouldClose(bool value)
    {
        m_shouldClose = value;
    }

    void SDL3::Minimize() const
    {
        SDL_MinimizeWindow(m_window);
    }

    void SDL3::Maximize() const
    {
        SDL_MaximizeWindow(m_window);
    }

    void SDL3::Restore() const
    {
        SDL_RestoreWindow(m_window);
    }

    void SDL3::Hide() const
    {
        SDL_HideWindow(m_window);
    }

    void SDL3::Show() const
    {
        SDL_ShowWindow(m_window);
    }

    void SDL3::Focus() const
    {
        SDL_RaiseWindow(m_window);
    }

    bool SDL3::ShouldClose() const
    {
        return m_shouldClose;
    }

    void SDL3::ToggleFullscreen()
    {
        SetFullscreen(!IsFullscreen());
    }

    bool SDL3::IsFullscreen() const
    {
        return m_fullscreen;
    }

    bool SDL3::IsHidden() const
    {
        return (SDL_GetWindowFlags(m_window) & SDL_WINDOW_HIDDEN) != 0;
    }

    bool SDL3::IsVisible() const
    {
        return !IsHidden();
    }

    bool SDL3::IsMaximized() const
    {
        return (SDL_GetWindowFlags(m_window) & SDL_WINDOW_MAXIMIZED) != 0;
    }

    bool SDL3::IsMinimized() const
    {
        return (SDL_GetWindowFlags(m_window) & SDL_WINDOW_MINIMIZED) != 0;
    }

    bool SDL3::IsFocused() const
    {
        return (SDL_GetWindowFlags(m_window) & SDL_WINDOW_INPUT_FOCUS) != 0;
    }

    bool SDL3::IsResizable() const
    {
        return (SDL_GetWindowFlags(m_window) & SDL_WINDOW_RESIZABLE) != 0;
    }

    bool SDL3::IsDecorated() const
    {
        return (SDL_GetWindowFlags(m_window) & SDL_WINDOW_BORDERLESS) == 0;
    }

#ifndef WINDOW_USE_VULKAN
    void SDL3::SwapBuffers() const
    {
        SDL_GL_SwapWindow(m_window);
    }
#endif

    std::string SDL3::GetTitle() const
    {
        return m_title;
    }

    Utils::SizeInt32 SDL3::GetSize() const
    {
        Utils::SizeInt32 size { .Width = DONT_CARE, .Height = DONT_CARE };
        SDL_GetWindowSize(m_window, &size.Width, &size.Height);
        return size;
    }

    Utils::SizeInt32 SDL3::GetMinimumSize() const
    {
        return m_minSize;
    }

    Utils::SizeInt32 SDL3::GetMaximumSize() const
    {
        return m_maxSize;
    }

    Utils::PositionInt32 SDL3::GetPosition() const
    {
        Utils::PositionInt32 pos { .X = DONT_CARE, .Y = DONT_CARE };
        SDL_GetWindowPosition(m_window, &pos.X, &pos.Y);
        return pos;
    }

    Utils::SizeInt32 SDL3::GetFramebufferSize() const
    {
        Utils::SizeInt32 size { .Width = DONT_CARE, .Height = DONT_CARE };
        SDL_GetWindowSizeInPixels(m_window, &size.Width, &size.Height);
        return size;
    }

    bool SDL3::HasVsync() const
    {
        return m_vsync;
    }

    SDL_Window* SDL3::GetWindow() const
    {
        return m_window;
    }

    SDL_WindowID SDL3::GetWindowID() const
    {
        return m_windowID;
    }

#ifndef WINDOW_USE_VULKAN
    SDL_GLContext SDL3::GetContext() const
    {
        return m_context;
    }
#endif

    const Monitor& SDL3::GetMonitor() const
    {
        return *m_monitor;
    }
} // namespace Window
