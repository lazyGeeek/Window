#include "sdl3_fixture.hpp"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_video.h>

#include <array>
#include <chrono>
#include <gtest/gtest.h>
#include <thread>

#include "window/cursor/cursor.hpp"

namespace Window::Cursor
{
    class CursorFixture : public Window::Test::SDL3Fixture
    {
    protected:
        void SetUp() override
        {
            SDL3Fixture::SetUp();
            if (IsSkipped() || HasFatalFailure())
                return;
            m_cursor = std::make_unique<Cursor>(*m_window);
        }

        void TearDown() override
        {
            m_cursor.reset();
            SDL3Fixture::TearDown();
        }

        std::unique_ptr<Cursor> m_cursor;
    };

    TEST_F(CursorFixture, SetAndGetPosition)
    {
        Utils::PositionDouble pos { .X = 100.0, .Y = 150.0 };
        m_cursor->SetPosition(pos);
        EXPECT_EQ(m_cursor->GetPosition(), pos);
    }

    // With the pointer over the window, GetPosition reads SDL's pointer state,
    // which follows a warp only once SDL has handled the motion it causes
    // (on Xvfb that is after SetPosition returns).
    TEST_F(CursorFixture, SetAndGetPositionWhileHovered)
    {
        SDL_Window* window = m_window->GetWindow();
        int x = 0;
        int y = 0;
        ASSERT_TRUE(SDL_GetWindowPosition(window, &x, &y));
        SDL_WarpMouseGlobal(static_cast<float>(x + 160),
                            static_cast<float>(y + 120));

        const auto deadline =
            std::chrono::steady_clock::now() + std::chrono::seconds(2);
        while (SDL_GetMouseFocus() != window &&
               std::chrono::steady_clock::now() < deadline) {
            SDL_PumpEvents();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        if (SDL_GetMouseFocus() != window)
            GTEST_SKIP() << "The pointer can't be moved over the window here";

        const Utils::PositionDouble pos { .X = 100.0, .Y = 150.0 };
        m_cursor->SetPosition(pos);
        EXPECT_EQ(m_cursor->GetPosition(), pos);
    }

    TEST_F(CursorFixture, AllModes)
    {
        EXPECT_EQ(m_cursor->GetMode(), ECursorMode::Normal);
        EXPECT_NO_THROW(m_cursor->SetMode(ECursorMode::Normal));
        EXPECT_NO_THROW(m_cursor->SetMode(ECursorMode::Hidden));
        EXPECT_NO_THROW(m_cursor->SetMode(ECursorMode::Disabled));
        EXPECT_NO_THROW(m_cursor->SetMode(ECursorMode::Normal));
        EXPECT_EQ(m_cursor->GetMode(), ECursorMode::Normal);
    }

    TEST_F(CursorFixture, AllShapes)
    {
        const std::array shapes {
            ECursorShape::Arrow, ECursorShape::IBeam,   ECursorShape::CrossHair,
            ECursorShape::Hand,  ECursorShape::HResize, ECursorShape::VResize,
        };

        for (auto shape : shapes) {
            EXPECT_NO_THROW(m_cursor->SetShape(shape));
        }
    }

    TEST_F(CursorFixture, DestructorReleasesCursors)
    {
        auto temporary = std::make_unique<Cursor>(*m_window);
        temporary.reset();
        SUCCEED();
    }
} // namespace Window::Cursor
