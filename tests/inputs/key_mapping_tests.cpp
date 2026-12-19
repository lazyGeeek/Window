#include "inputs/key_mapping.hpp"

#include <gtest/gtest.h>

namespace Window::Inputs::Mapping
{
    TEST(KeyMappingTest, EveryKeyRoundTrips)
    {
        for (const auto& [scancode, key] : KeyTable) {
            EXPECT_EQ(ToKey(scancode), key);
            EXPECT_EQ(ToScancode(key), scancode);
        }
    }

    TEST(KeyMappingTest, CommonKeys)
    {
        EXPECT_EQ(ToKey(SDL_SCANCODE_A), EKey::A);
        EXPECT_EQ(ToKey(SDL_SCANCODE_ESCAPE), EKey::Escape);
        EXPECT_EQ(ToKey(SDL_SCANCODE_RETURN), EKey::Enter);
        EXPECT_EQ(ToKey(SDL_SCANCODE_KP_ENTER), EKey::KPEnter);
        EXPECT_EQ(ToKey(SDL_SCANCODE_LSHIFT), EKey::LeftShift);
    }

    TEST(KeyMappingTest, UnknownValues)
    {
        EXPECT_EQ(ToKey(SDL_SCANCODE_UNKNOWN), EKey::Unknown);
        EXPECT_EQ(ToKey(SDL_SCANCODE_AC_BACK), EKey::Unknown);
        EXPECT_EQ(ToScancode(EKey::Unknown), SDL_SCANCODE_UNKNOWN);
        EXPECT_EQ(ToScancode(EKey::F25), SDL_SCANCODE_UNKNOWN);
    }

    TEST(KeyMappingTest, MouseButtons)
    {
        EXPECT_EQ(ToMouseButton(SDL_BUTTON_LEFT), EMouseButton::Left);
        EXPECT_EQ(ToMouseButton(SDL_BUTTON_RIGHT), EMouseButton::Right);
        EXPECT_EQ(ToMouseButton(SDL_BUTTON_MIDDLE), EMouseButton::Middle);
        EXPECT_EQ(ToMouseButton(SDL_BUTTON_X1), EMouseButton::B4);
        EXPECT_EQ(ToMouseButton(SDL_BUTTON_X2), EMouseButton::B5);
        EXPECT_EQ(ToMouseButton(42), EMouseButton::Unknown);

        EXPECT_EQ(ToSdlButton(EMouseButton::Left), SDL_BUTTON_LEFT);
        EXPECT_EQ(ToSdlButton(EMouseButton::Middle), SDL_BUTTON_MIDDLE);
        EXPECT_EQ(ToSdlButton(EMouseButton::B8), 0);
    }
} // namespace Window::Inputs::Mapping
