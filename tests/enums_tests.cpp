#include <gtest/gtest.h>
#include <utility>

#include "window/cursor/cursor_mode.hpp"
#include "window/cursor/cursor_shape.hpp"
#include "window/inputs/key.hpp"
#include "window/inputs/key_state.hpp"
#include "window/inputs/mouse_button.hpp"
#include "window/inputs/mouse_button_state.hpp"

namespace Window
{
    TEST(KeyEnumTest, GLFWKeyValues)
    {
        EXPECT_EQ(std::to_underlying(Inputs::EKey::Space), 32);
        EXPECT_EQ(std::to_underlying(Inputs::EKey::A), 65);
        EXPECT_EQ(std::to_underlying(Inputs::EKey::Escape), 256);
        EXPECT_EQ(std::to_underlying(Inputs::EKey::F1), 290);
        EXPECT_EQ(std::to_underlying(Inputs::EKey::Unknown), -1);
    }

    TEST(MouseButtonEnumTest, AliasesMatchGLFW)
    {
        EXPECT_EQ(std::to_underlying(Inputs::EMouseButton::Left), 0);
        EXPECT_EQ(std::to_underlying(Inputs::EMouseButton::Right), 1);
        EXPECT_EQ(std::to_underlying(Inputs::EMouseButton::Middle), 2);
        EXPECT_EQ(Inputs::EMouseButton::Left, Inputs::EMouseButton::B1);
        EXPECT_EQ(Inputs::EMouseButton::Right, Inputs::EMouseButton::B2);
        EXPECT_EQ(Inputs::EMouseButton::Middle, Inputs::EMouseButton::B3);
    }

    TEST(InputStateEnumTest, Values)
    {
        EXPECT_NE(Inputs::EKeyState::Pressed, Inputs::EKeyState::Released);
        EXPECT_NE(Inputs::EMouseButtonState::Pressed,
                  Inputs::EMouseButtonState::Released);
    }

    TEST(CursorEnumTest, DistinctValues)
    {
        EXPECT_NE(Cursor::ECursorMode::Normal, Cursor::ECursorMode::Hidden);
        EXPECT_NE(Cursor::ECursorMode::Hidden, Cursor::ECursorMode::Disabled);
        EXPECT_NE(Cursor::ECursorShape::Arrow, Cursor::ECursorShape::VResize);
    }
} // namespace Window
