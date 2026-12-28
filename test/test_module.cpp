// Smoke test for the C++20 module interface.
//
// This translation unit intentionally does not include any EirinMath header:
// everything must come from `import eirin;`.  Standard library headers are
// included normally.

#include <gtest/gtest.h>
#include <cstdint>
#include <limits>
#include <string>
#include <tuple>
#include <type_traits>
#include <version>

#ifdef __cpp_lib_format
#    include <format>
#endif

import eirin;

using namespace eirin;

static_assert(is_fixed_point_v<fixed32>);
static_assert(fixed_point<fixed32>);
static_assert(vector_type<vec3f>);
static_assert(matrix_type<mat3f>);
static_assert(square_matrix<mat3f>);
static_assert(traits::is_integral_v<int>);
static_assert(traits::is_signed_v<int>);
static_assert(traits::is_unsigned_v<unsigned int>);
static_assert(traits::is_fractional_scalar_v<float>);
static_assert(std::is_same_v<traits::make_unsigned_t<int>, unsigned int>);
static_assert(std::numeric_limits<fixed32>::is_specialized);
static_assert(std::numeric_limits<fixed32>::digits == 31);

TEST(Module, FixedPoint)
{
    // Fixed-point arithmetic, literals and math functions.
    const fixed32 one = 1.5_f32;
    const fixed32 two = "2.25"_f32;
    EXPECT_EQ(one.internal_value(), 98304);
    EXPECT_EQ(two, fixed32(2.25));
    EXPECT_EQ(one + two, fixed32(3.75));
    EXPECT_EQ(one * 2, fixed32(3));
    EXPECT_EQ(eirin::abs(-one), one);
    EXPECT_EQ(eirin::floor(two), fixed32(2));
    EXPECT_EQ(eirin::sqrt(fixed32(4)), fixed32(2));
    EXPECT_EQ(eirin::sin(fixed32(0)), fixed32(0));

    // Constants, version and formatting.
    EXPECT_EQ(numbers::pi, numbers::pi_v<fixed32>());
    const auto version = get_version();
    EXPECT_EQ(std::get<0>(version), 1);
#ifdef __cpp_lib_format
    EXPECT_EQ(std::format("{:f}", fixed32(0.5)), "0.500000");
#endif
}

TEST(Module, Numeric)
{
    // Saturating and wrapping arithmetic.
    EXPECT_EQ(saturating_add(std::numeric_limits<int>::max(), 1), std::numeric_limits<int>::max());
    EXPECT_EQ(saturating_sub(std::numeric_limits<int>::min(), 1), std::numeric_limits<int>::min());
    EXPECT_EQ(
        saturating_add(fixed32::from_internal_value(0x7FFFFFFF), fixed32(1)),
        fixed32::from_internal_value(0x7FFFFFFF)
    );
    EXPECT_EQ(
        modwarp_add(fixed32::from_internal_value(0x7FFFFFFF), fixed32::from_internal_value(1)),
        fixed32::from_internal_value(0x80000000u)
    );
}

TEST(Module, Io)
{
    // IO parsing.
    fixed32 parsed;
    const char text[] = "3.5!";
    const char* const stop = text + 3;
    EXPECT_EQ(eirin::io::parse(text, stop, parsed), stop);
    EXPECT_EQ(parsed, fixed32(3.5));
}

TEST(Module, VectorAndMatrix)
{
    // Vectors, swizzles and matrices.
    const vec3f v(1.0f, 2.0f, 3.0f);
    EXPECT_EQ(dot(v, v), 14.0f);
    EXPECT_EQ(cross(vec3f(1.0f, 0.0f, 0.0f), vec3f(0.0f, 1.0f, 0.0f)), vec3f(0.0f, 0.0f, 1.0f));
    EXPECT_EQ(splat(v, 1), vec3f(2.0f, 2.0f, 2.0f));
    EXPECT_EQ(v.xy(), vec2f(1.0f, 2.0f));

    const mat3f identity(1.0f);
    EXPECT_EQ(determinant(identity), 1.0f);
    EXPECT_EQ(inverse(identity)(0, 0), 1.0f);
    EXPECT_EQ(transpose(identity)(1, 1), 1.0f);
}

TEST(Module, RandomAndExtensions)
{
    // Random engines and adapters.
    fixed_random_engine_adapter<fixed32, mt19937> adapter;
    adapter.seed(42);
    const fixed32 random_value = adapter();
    (void) random_value;
    pcg2014 pcg;
    EXPECT_NE(pcg(), 0u);

    // Optional extensions.
    const ext::int128 large(5);
    EXPECT_EQ(static_cast<int>(large), 5);
    (void) cordic_sine(fixed32(0));
    (void) simd::platform_support::supports_sse2();
}
