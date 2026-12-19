#pragma once

#include "window/sdl3.hpp"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>

namespace Window::Test
{
    inline WindowInit MakeTestWindowInit()
    {
        return WindowInit { .Title = "WindowTests",
                            .Size = { .Width = 320, .Height = 240 } };
    }

    class SDL3Fixture : public ::testing::Test
    {
    protected:
        void SetUp() override
        {
            try {
                m_window = std::make_unique<SDL3>(MakeTestWindowInit());
            } catch (const std::runtime_error& error) {
                GTEST_SKIP() << "No usable video driver: " << error.what();
            }
            ASSERT_NE(m_window->GetWindow(), nullptr);
        }

        void TearDown() override
        {
            m_window.reset();
        }

        std::unique_ptr<SDL3> m_window;
    };
} // namespace Window::Test
