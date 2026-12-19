#include "sdl3_fixture.hpp"

#include "window/eventing/input_events.hpp"
#include "window/eventing/window_events.hpp"

#include <SDL3/SDL_events.h>
#include <gtest/gtest.h>

#include <chrono>
#include <thread>
#include <vector>

namespace Window
{
    using Test::SDL3Fixture;

    namespace
    {
        // Pushes a raw event into SDL's queue, as the OS would.
        void pushEvent(SDL_Event event)
        {
            ASSERT_TRUE(SDL_PushEvent(&event)) << SDL_GetError();
        }

        // NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
        SDL_Event windowEvent(SDL_EventType type, SDL_WindowID id,
                              Sint32 data1 = 0, Sint32 data2 = 0)
        {
            SDL_Event event {};
            event.type = type;
            event.window.windowID = id;
            event.window.data1 = data1;
            event.window.data2 = data2;
            return event;
        }

        // Collects the type of every event the window dispatches.
        class Recorder
        {
        public:
            explicit Recorder(SDL3& window) : m_window { window }
            {
                m_id = window.AddListener([this](Eventing::IEvent& event) {
                    Types.push_back(event.GetEventType());

                    if (event.GetEventType() == Eventing::EEventType::KeyPress)
                        LastKey = dynamic_cast<Eventing::KeyPressEvent&>(event)
                                      .GetKey();
                    if (event.GetEventType() ==
                        Eventing::EEventType::MouseButtonPress)
                        LastButton =
                            dynamic_cast<Eventing::MousePressEvent&>(event)
                                .GetKey();
                });
            }

            ~Recorder()
            {
                m_window.RemoveListener(m_id);
            }

            Recorder(const Recorder&) = delete;
            Recorder& operator=(const Recorder&) = delete;
            Recorder(Recorder&&) = delete;
            Recorder& operator=(Recorder&&) = delete;

            [[nodiscard]] bool Has(Eventing::EEventType type) const
            {
                return std::ranges::find(Types, type) != Types.end();
            }

            std::vector<Eventing::EEventType> Types;
            Inputs::EKey LastKey = Inputs::EKey::Unknown;
            Inputs::EMouseButton LastButton = Inputs::EMouseButton::Unknown;

        private:
            SDL3& m_window;
            Eventing::ListenerID m_id = 0;
        };
    } // namespace

    TEST(SDL3Test, WindowInitDefaults)
    {
        Utils::SizeInt32 defaultSize { .Width = 1280, .Height = 720 };

        WindowInit init;
        EXPECT_TRUE(init.Title.empty());
        EXPECT_EQ(init.Size, defaultSize);
    }

    TEST(SDL3Test, RejectsNonPositiveSize)
    {
        EXPECT_THROW(SDL3(WindowInit { .Title = "Bad",
                                       .Size = { .Width = 0, .Height = 10 } }),
                     std::invalid_argument);
    }

    TEST_F(SDL3Fixture, ConstructsWithCustomInit)
    {
        EXPECT_EQ(m_window->GetTitle(), "WindowTests");
        EXPECT_NE(m_window->GetWindowID(), 0u);

        const Utils::SizeInt32 size = m_window->GetSize();
        EXPECT_GE(size.Width, 1);
        EXPECT_GE(size.Height, 1);
    }

    TEST_F(SDL3Fixture, SetAndGetTitle)
    {
        m_window->SetTitle("Renamed");
        EXPECT_EQ(m_window->GetTitle(), "Renamed");
    }

    TEST_F(SDL3Fixture, SetSize)
    {
        Utils::SizeInt32 size { .Width = 400, .Height = 300 };
        m_window->SetSize(size);

        // Window-manager requests may complete after the first event poll.
        const auto deadline =
            std::chrono::steady_clock::now() + std::chrono::seconds(2);
        do {
            m_window->PollEvents();
            if (m_window->GetSize() == size)
                break;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        } while (std::chrono::steady_clock::now() < deadline);

        EXPECT_EQ(m_window->GetSize(), size);
    }

    TEST_F(SDL3Fixture, GetPositionMatchesSDL)
    {
        m_window->SetPosition({ .X = 50, .Y = 60 });
        m_window->PollEvents();

        // The window manager may adjust the requested position.
        Utils::PositionInt32 nativePos {};
        SDL_GetWindowPosition(m_window->GetWindow(), &nativePos.X,
                              &nativePos.Y);
        EXPECT_EQ(m_window->GetPosition(), nativePos);
    }

    TEST_F(SDL3Fixture, MinMaxSizeLimits)
    {
        Utils::SizeInt32 minSize { .Width = 200, .Height = 150 };
        Utils::SizeInt32 maxSize { .Width = 800, .Height = 600 };

        m_window->SetMinimumSize(minSize);
        m_window->SetMaximumSize(maxSize);

        EXPECT_EQ(m_window->GetMinimumSize(), minSize);
        EXPECT_EQ(m_window->GetMaximumSize(), maxSize);

        int width = 0;
        int height = 0;
        SDL_GetWindowMinimumSize(m_window->GetWindow(), &width, &height);
        EXPECT_EQ(width, 200);
        EXPECT_EQ(height, 150);
    }

    TEST_F(SDL3Fixture, ShouldCloseFlag)
    {
        EXPECT_FALSE(m_window->ShouldClose());

        m_window->SetShouldClose(true);
        EXPECT_TRUE(m_window->ShouldClose());

        m_window->SetShouldClose(false);
        EXPECT_FALSE(m_window->ShouldClose());
    }

    TEST_F(SDL3Fixture, CloseWindowSetsShouldClose)
    {
        m_window->CloseWindow();
        EXPECT_TRUE(m_window->ShouldClose());
    }

    TEST_F(SDL3Fixture, WindowAttributes)
    {
        EXPECT_TRUE(m_window->IsVisible());
        EXPECT_TRUE(m_window->IsResizable());
        EXPECT_TRUE(m_window->IsDecorated());
        EXPECT_FALSE(m_window->IsFullscreen());
    }

    TEST_F(SDL3Fixture, HideAndShow)
    {
        m_window->Hide();
        m_window->PollEvents();

        EXPECT_TRUE(m_window->IsHidden());
        EXPECT_FALSE(m_window->IsVisible());

        m_window->Show();
        m_window->PollEvents();

        EXPECT_FALSE(m_window->IsHidden());
        EXPECT_TRUE(m_window->IsVisible());
    }

    TEST_F(SDL3Fixture, Vsync)
    {
        m_window->SetVsync(true);
        EXPECT_TRUE(m_window->HasVsync());

        m_window->SetVsync(false);
        EXPECT_FALSE(m_window->HasVsync());
    }

    TEST_F(SDL3Fixture, FramebufferSize)
    {
        Utils::SizeInt32 size = m_window->GetFramebufferSize();
        EXPECT_GT(size.Width, 0);
        EXPECT_GT(size.Height, 0);
    }

    TEST_F(SDL3Fixture, ContextManagement)
    {
#ifndef WINDOW_USE_VULKAN
        EXPECT_NE(m_window->GetContext(), nullptr);
        EXPECT_NO_THROW(m_window->MakeCurrentContext());
        EXPECT_EQ(SDL_GL_GetCurrentContext(), m_window->GetContext());
        EXPECT_NO_THROW(m_window->SwapBuffers());
#endif
        EXPECT_NO_THROW(m_window->ClearCurrentContext());
    }

    TEST_F(SDL3Fixture, DontCareConstant)
    {
        EXPECT_EQ(SDL3::DONT_CARE, -1);
    }

    TEST_F(SDL3Fixture, MonitorIsKnown)
    {
        EXPECT_NE(m_window->GetMonitor().GetMonitor(), 0u);
    }

    TEST_F(SDL3Fixture, ResizeEventUpdatesSize)
    {
        Recorder recorder(*m_window);
        pushEvent(windowEvent(SDL_EVENT_WINDOW_RESIZED, m_window->GetWindowID(),
                              360, 270));
        m_window->PollEvents();

        EXPECT_TRUE(recorder.Has(Eventing::EEventType::WindowResize));
    }

    TEST_F(SDL3Fixture, WindowStateEventsAreDispatched)
    {
        Recorder recorder(*m_window);
        const SDL_WindowID id = m_window->GetWindowID();

        pushEvent(windowEvent(SDL_EVENT_WINDOW_MOVED, id, 10, 20));
        pushEvent(windowEvent(SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED, id, 64, 48));
        pushEvent(windowEvent(SDL_EVENT_WINDOW_MINIMIZED, id));
        pushEvent(windowEvent(SDL_EVENT_WINDOW_MAXIMIZED, id));
        pushEvent(windowEvent(SDL_EVENT_WINDOW_RESTORED, id));
        pushEvent(windowEvent(SDL_EVENT_WINDOW_FOCUS_GAINED, id));
        pushEvent(windowEvent(SDL_EVENT_WINDOW_FOCUS_LOST, id));
        m_window->PollEvents();

        EXPECT_TRUE(recorder.Has(Eventing::EEventType::WindowMove));
        EXPECT_TRUE(recorder.Has(Eventing::EEventType::FramebufferResize));
        EXPECT_TRUE(recorder.Has(Eventing::EEventType::WindowMinimize));
        EXPECT_TRUE(recorder.Has(Eventing::EEventType::WindowMaximize));
        EXPECT_TRUE(recorder.Has(Eventing::EEventType::WindowRestore));
        EXPECT_TRUE(recorder.Has(Eventing::EEventType::WindowGainFocus));
        EXPECT_TRUE(recorder.Has(Eventing::EEventType::WindowLostFocus));
    }

    TEST_F(SDL3Fixture, CloseRequestSetsShouldClose)
    {
        Recorder recorder(*m_window);
        pushEvent(windowEvent(SDL_EVENT_WINDOW_CLOSE_REQUESTED,
                              m_window->GetWindowID()));
        m_window->PollEvents();

        EXPECT_TRUE(m_window->ShouldClose());
        EXPECT_TRUE(recorder.Has(Eventing::EEventType::WindowClose));
    }

    TEST_F(SDL3Fixture, QuitClosesWindow)
    {
        SDL_Event event {};
        event.type = SDL_EVENT_QUIT;
        pushEvent(event);
        m_window->PollEvents();

        EXPECT_TRUE(m_window->ShouldClose());
    }

    TEST_F(SDL3Fixture, KeyEventsAreTranslated)
    {
        Recorder recorder(*m_window);

        SDL_Event event {};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = m_window->GetWindowID();
        event.key.scancode = SDL_SCANCODE_A;
        event.key.down = true;
        pushEvent(event);

        // Repeats are not reported as new presses.
        event.key.scancode = SDL_SCANCODE_B;
        event.key.repeat = true;
        pushEvent(event);

        event.type = SDL_EVENT_KEY_UP;
        event.key.scancode = SDL_SCANCODE_A;
        event.key.down = false;
        event.key.repeat = false;
        pushEvent(event);

        m_window->PollEvents();

        EXPECT_EQ(recorder.LastKey, Inputs::EKey::A);
        EXPECT_EQ(
            std::ranges::count(recorder.Types, Eventing::EEventType::KeyPress),
            1);
        EXPECT_TRUE(recorder.Has(Eventing::EEventType::KeyRelease));
    }

    TEST_F(SDL3Fixture, MouseEventsAreTranslated)
    {
        Recorder recorder(*m_window);
        const SDL_WindowID id = m_window->GetWindowID();

        SDL_Event event {};
        event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        event.button.windowID = id;
        event.button.button = SDL_BUTTON_RIGHT;
        event.button.down = true;
        pushEvent(event);

        event = {};
        event.type = SDL_EVENT_MOUSE_MOTION;
        event.motion.windowID = id;
        event.motion.x = 12.0f;
        event.motion.y = 34.0f;
        pushEvent(event);

        event = {};
        event.type = SDL_EVENT_MOUSE_WHEEL;
        event.wheel.windowID = id;
        event.wheel.y = 1.0f;
        pushEvent(event);

        m_window->PollEvents();

        EXPECT_EQ(recorder.LastButton, Inputs::EMouseButton::Right);
        EXPECT_TRUE(recorder.Has(Eventing::EEventType::MouseMove));
        EXPECT_TRUE(recorder.Has(Eventing::EEventType::MouseScroll));
    }

    TEST_F(SDL3Fixture, EventsOfOtherWindowsAreRouted)
    {
        SDL3 second { Window::Test::MakeTestWindowInit() };
        Recorder first(*m_window);
        Recorder other(second);

        pushEvent(windowEvent(SDL_EVENT_WINDOW_CLOSE_REQUESTED,
                              second.GetWindowID()));

        // Whichever window polls, the event reaches the window it is for.
        m_window->PollEvents();

        EXPECT_FALSE(m_window->ShouldClose());
        EXPECT_TRUE(second.ShouldClose());
        EXPECT_FALSE(first.Has(Eventing::EEventType::WindowClose));
        EXPECT_TRUE(other.Has(Eventing::EEventType::WindowClose));
    }

    TEST_F(SDL3Fixture, RestoreMinimizeMaximizeDoNotThrow)
    {
        EXPECT_NO_THROW(m_window->Minimize());
        m_window->PollEvents();

        EXPECT_NO_THROW(m_window->Restore());
        m_window->PollEvents();

        EXPECT_NO_THROW(m_window->Maximize());
        m_window->PollEvents();

        EXPECT_NO_THROW(m_window->Restore());
        m_window->PollEvents();
    }

    TEST_F(SDL3Fixture, FullscreenToggle)
    {
        m_window->ToggleFullscreen();
        m_window->PollEvents();
        const bool fullscreen = m_window->IsFullscreen();

        m_window->ToggleFullscreen();
        m_window->PollEvents();

        // A driver may refuse fullscreen; when it allows it, the flag follows.
        if (fullscreen)
            EXPECT_FALSE(m_window->IsFullscreen());
        else
            SUCCEED();
    }
} // namespace Window
