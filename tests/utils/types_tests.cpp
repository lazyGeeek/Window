#include <gtest/gtest.h>

#include "window/utils/types.hpp"

namespace Window::Utils
{
    TEST(SizeTest, IntEquality)
    {
        Size<int> x { .Width = 3, .Height = 4 };
        Size<int> y { .Width = 3, .Height = 4 };
        Size<int> z { .Width = 5, .Height = 6 };

        EXPECT_TRUE(x == y);
        EXPECT_FALSE(x == z);
    }

    TEST(PositionTest, UnsignedEquality)
    {
        Position<uint32_t> x { .X = 4u, .Y = 6u };
        Position<uint32_t> y { .X = 4u, .Y = 6u };
        Position<uint32_t> z { .X = 8u, .Y = 9u };

        EXPECT_TRUE(x == y);
        EXPECT_FALSE(x == z);
    }

    TEST(OffsetTest, LongEquality)
    {
        Offset<long> x { .X = 5l, .Y = 6l };
        Offset<long> y { .X = 5l, .Y = 6l };
        Offset<long> z { .X = 7l, .Y = 9l };

        EXPECT_TRUE(x == y);
        EXPECT_FALSE(x == z);
    }

    TEST(SizeTest, DoubleEquality)
    {
        Size<double> x { .Width = 1.5, .Height = 2.5 };
        Size<double> y { .Width = 1.5, .Height = 2.5 };
        Size<double> z { .Width = 4.5, .Height = 5.3 };

        EXPECT_TRUE(x == y);
        EXPECT_FALSE(x == z);
    }

    TEST(PositionTest, FloatEquality)
    {
        Position<float> x { .X = 2.5f, .Y = 3.3f };
        Position<float> y { .X = 2.5f, .Y = 3.3f };
        Position<float> z { .X = 5.3f, .Y = 8.5f };

        EXPECT_TRUE(x == y);
        EXPECT_FALSE(x == z);
    }

    TEST(ScaleTest, FloatEquality)
    {
        Scale<float> x { .X = 2.5f, .Y = 3.3f };
        Scale<float> y { .X = 2.5f, .Y = 3.3f };
        Scale<float> z { .X = 5.3f, .Y = 8.5f };

        EXPECT_TRUE(x == y);
        EXPECT_FALSE(x == z);
    }

    struct EqLike
    {
        int v;
        friend bool operator==(EqLike x, EqLike y)
        {
            return x.v == y.v;
        }
    };

    TEST(SizeTest, CustomEqualityType)
    {
        Size<EqLike> sx { .Width = { 1 }, .Height = { 2 } };
        Size<EqLike> sy { .Width = { 1 }, .Height = { 2 } };
        Size<EqLike> sz { .Width = { 2 }, .Height = { 3 } };

        EXPECT_TRUE(sx == sy);
        EXPECT_FALSE(sx == sz);

        Position<EqLike> px { .X = { 1 }, .Y = { 2 } };
        Position<EqLike> py { .X = { 1 }, .Y = { 2 } };
        Position<EqLike> pz { .X = { 2 }, .Y = { 3 } };

        EXPECT_TRUE(px == py);
        EXPECT_FALSE(px == pz);

        Offset<EqLike> ox { .X = { 1 }, .Y = { 2 } };
        Offset<EqLike> oy { .X = { 1 }, .Y = { 2 } };
        Offset<EqLike> oz { .X = { 2 }, .Y = { 3 } };

        EXPECT_TRUE(ox == oy);
        EXPECT_FALSE(ox == oz);

        Scale<EqLike> scx { .X = { 1 }, .Y = { 2 } };
        Scale<EqLike> scy { .X = { 1 }, .Y = { 2 } };
        Scale<EqLike> scz { .X = { 2 }, .Y = { 3 } };

        EXPECT_TRUE(scx == scy);
        EXPECT_FALSE(scx == scz);
    }

    static_assert(std::is_same_v<Size<int>, Size<int>>);       // numeric
    static_assert(std::is_same_v<Size<EqLike>, Size<EqLike>>); // has operator==

    static_assert(std::is_same_v<Position<long>, Position<long>>);
    static_assert(std::is_same_v<Position<EqLike>, Position<EqLike>>);

    static_assert(std::is_same_v<Offset<float>, Offset<float>>);
    static_assert(std::is_same_v<Offset<EqLike>, Offset<EqLike>>);

    static_assert(std::is_same_v<Scale<float>, Scale<float>>);
    static_assert(std::is_same_v<Scale<EqLike>, Scale<EqLike>>);

    template <typename T, typename = void>
    struct is_size_instantiable : std::false_type
    {
    };

    template <typename T>
    struct is_size_instantiable<T, std::void_t<Size<T>>> : std::true_type
    {
    };

    struct NoEq
    {
        int a; /* no operator== */
    };

    static_assert(!is_size_instantiable<NoEq>::value,
                  "Size<NoEq> should not be instantiable");

    template <typename T, typename = void>
    struct is_position_instantiable : std::false_type
    {
    };

    template <typename T>
    struct is_position_instantiable<T, std::void_t<Position<T>>>
        : std::true_type
    {
    };

    static_assert(!is_position_instantiable<NoEq>::value,
                  "Position<NoEq> should not be instantiable");

    template <typename T, typename = void>
    struct is_offset_instantiable : std::false_type
    {
    };

    template <typename T>
    struct is_offset_instantiable<T, std::void_t<Offset<T>>> : std::true_type
    {
    };

    static_assert(!is_offset_instantiable<NoEq>::value,
                  "Offset<NoEq> should not be instantiable");

    template <typename T, typename = void>
    struct is_scale_instantiable : std::false_type
    {
    };

    template <typename T>
    struct is_scale_instantiable<T, std::void_t<Scale<T>>> : std::true_type
    {
    };

    static_assert(!is_scale_instantiable<NoEq>::value,
                  "Scale<NoEq> should not be instantiable");

} // namespace Window::Utils
