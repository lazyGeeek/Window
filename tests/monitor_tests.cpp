#include "sdl3_fixture.hpp"

#include <gtest/gtest.h>

#include "window/monitor.hpp"

namespace Window
{
    using Test::SDL3Fixture;

    TEST_F(SDL3Fixture, GetPrimaryMonitorNotNull)
    {
        ASSERT_NE(Monitor::GetPrimaryMonitor(), 0u);
    }

    TEST_F(SDL3Fixture, MonitorFromPosition)
    {
        auto [x, y] = m_window->GetPosition();
        Monitor monitor({ .X = x, .Y = y });
        EXPECT_NE(monitor.GetMonitor(), 0u);
    }

    TEST_F(SDL3Fixture, MonitorFromDisplayID)
    {
        Monitor monitor(Monitor::GetPrimaryMonitor());
        EXPECT_NE(monitor.GetMonitor(), 0u);
        EXPECT_TRUE(monitor.IsPrimary());
        EXPECT_FALSE(monitor.GetName().empty());
    }

    TEST_F(SDL3Fixture, MonitorGeometry)
    {
        Monitor monitor(Monitor::GetPrimaryMonitor());

        Utils::SizeInt32 wsize = monitor.GetWorkareaSize();
        Utils::PositionInt32 wpos = monitor.GetWorkareaPosition();
        Utils::SizeInt32 size = monitor.GetSize();
        Utils::PositionInt32 pos = monitor.GetPosition();
        Utils::ScaleFloat scale = monitor.GetContentScale();

        EXPECT_GT(wsize.Width, 0);
        EXPECT_GT(wsize.Height, 0);
        EXPECT_GE(wpos.X, pos.X);
        EXPECT_GE(wpos.Y, pos.Y);
        EXPECT_GT(size.Width, 0);
        EXPECT_GT(size.Height, 0);
        EXPECT_GT(scale.X, 0.0f);
        EXPECT_GT(scale.Y, 0.0f);
    }

    TEST_F(SDL3Fixture, MonitorVideoModes)
    {
        Monitor monitor(Monitor::GetPrimaryMonitor());
        auto modes = monitor.GetVideoModes();
        ASSERT_FALSE(modes.empty());

        VideoMode current = monitor.GetVideoMode();
        EXPECT_GT(current.Size.Width, 0);
        EXPECT_GT(current.Size.Height, 0);
        EXPECT_GE(current.RefreshRate, 0);
    }

    TEST_F(SDL3Fixture, InvalidMonitorIsHarmless)
    {
        Monitor monitor(SDL_DisplayID { 0 });
        EXPECT_FALSE(monitor.IsPrimary());
        EXPECT_TRUE(monitor.GetName().empty());
        EXPECT_EQ(monitor.GetSize().Width, 0);
        EXPECT_TRUE(monitor.GetVideoModes().size() <= 1);
    }

    TEST_F(SDL3Fixture, UpdateMonitorKeepsAValidDisplay)
    {
        auto [x, y] = m_window->GetPosition();
        Monitor monitor({ .X = 0, .Y = 0 });
        monitor.UpdateMonitor({ .X = x, .Y = y });
        EXPECT_NE(monitor.GetMonitor(), 0u);

        // A point outside every display falls back to the primary one.
        monitor.UpdateMonitor({ .X = -100000, .Y = -100000 });
        EXPECT_EQ(monitor.GetMonitor(), Monitor::GetPrimaryMonitor());
    }
} // namespace Window
