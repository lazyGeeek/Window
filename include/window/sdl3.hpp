#pragma once

#include <memory>
#include <string>

#include <SDL3/SDL_video.h>

#include "window/eventing/event_dispatcher.hpp"
#include "window/monitor.hpp"
#include "window/utils/non_copyable.hpp"
#include "window/utils/types.hpp"

union SDL_Event;

namespace Window
{
    struct WindowInit
    {
        std::string Title = "";
        Utils::SizeInt32 Size { .Width = 1280, .Height = 720 };
    };

    // One SDL3 window. With OpenGL (the default) it owns an OpenGL core
    // context, made current on creation; with WINDOW_USE_VULKAN it is created
    // for Vulkan and has no context.
    //
    // SDL delivers events through one queue for the whole process.
    // PollEvents() drains it and turns the events of this window into typed
    // events for the listeners. Other code that needs the raw events (an ImGui
    // backend, for example) can register an SDL event watch, which sees every
    // event before PollEvents() takes it from the queue.
    class SDL3 : public Utils::NonCopyable, public Eventing::Dispatcher
    {
    public:
        SDL3(const WindowInit& windowInit = {});
        ~SDL3() override;

        void SetSize(Utils::SizeInt32 size);
        void SetPosition(Utils::PositionInt32 pos);
        void SetMinimumSize(Utils::SizeInt32 size);
        void SetMaximumSize(Utils::SizeInt32 size);
        void SetFullscreen(bool value);
        void SetTitle(const std::string& title);
        void SetVsync(bool vsync);
        void SetShouldClose(bool value);

        void Minimize() const;
        void Maximize() const;
        void Restore() const;
        void Hide() const;
        void Show() const;
        void Focus() const;

        [[nodiscard]] bool ShouldClose() const;

        void ToggleFullscreen();

        [[nodiscard]] bool IsFullscreen() const;
        [[nodiscard]] bool IsHidden() const;
        [[nodiscard]] bool IsVisible() const;
        [[nodiscard]] bool IsMaximized() const;
        [[nodiscard]] bool IsMinimized() const;
        [[nodiscard]] bool IsFocused() const;
        [[nodiscard]] bool IsResizable() const;
        [[nodiscard]] bool IsDecorated() const;

#ifndef WINDOW_USE_VULKAN
        void SwapBuffers() const;
#endif
        // Processes all pending events. Call it from the thread that created
        // the window, once per frame.
        void PollEvents();

        [[nodiscard]] std::string GetTitle() const;

        [[nodiscard]] Utils::SizeInt32 GetSize() const;
        [[nodiscard]] Utils::SizeInt32 GetMinimumSize() const;
        [[nodiscard]] Utils::SizeInt32 GetMaximumSize() const;
        [[nodiscard]] Utils::PositionInt32 GetPosition() const;
        [[nodiscard]] Utils::SizeInt32 GetFramebufferSize() const;

        [[nodiscard]] bool HasVsync() const;

        [[nodiscard]] SDL_Window* GetWindow() const;
        [[nodiscard]] SDL_WindowID GetWindowID() const;

#ifndef WINDOW_USE_VULKAN
        // The OpenGL context; for an ImGui backend, for example.
        [[nodiscard]] SDL_GLContext GetContext() const;
#endif

        // The display the window is on.
        [[nodiscard]] const Monitor& GetMonitor() const;

        void CloseWindow();

        void MakeCurrentContext() const;
        void ClearCurrentContext() const;

        static const inline int32_t DONT_CARE = -1;

    private:
        void parseInit(const WindowInit& windowInit);
        void createSDLWindow();
        void destroySDLWindow();

        void handleEvent(const SDL_Event& event);

        void onResize(Utils::SizeInt32 size);
        void onMove(Utils::PositionInt32 pos);

        SDL_Window* m_window = nullptr;
#ifndef WINDOW_USE_VULKAN
        SDL_GLContext m_context = nullptr;
#endif
        SDL_WindowID m_windowID = 0;
        std::unique_ptr<Monitor> m_monitor = nullptr;

        std::string m_title = "";

        Utils::SizeInt32 m_size { .Width = 1280, .Height = 720 };
        Utils::SizeInt32 m_minSize { .Width = DONT_CARE, .Height = DONT_CARE };
        Utils::SizeInt32 m_maxSize { .Width = DONT_CARE, .Height = DONT_CARE };
        Utils::PositionInt32 m_pos { .X = DONT_CARE, .Y = DONT_CARE };

        bool m_fullscreen = false;
        bool m_resizable = true;
        bool m_visible = true;
        bool m_shouldClose = false;

#ifndef WINDOW_USE_VULKAN
        int32_t m_samples = 4;
#endif

        bool m_vsync = false;
    };
} // namespace Window
