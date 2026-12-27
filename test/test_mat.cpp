#include <gtest/gtest.h>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <eirin/eirin.hpp>
#include <eirin/io/format.hpp>
#include "compile_check.hpp"

using namespace eirin;
using namespace eirin::literals;

#if defined(EIRIN_TEST_MAT_INIT_IDENTIFY)
static_assert(EIRIN_MATRIX_INIT_IDENTIFY == EIRIN_ENABLE, "this test target must enable the feature");
#endif

namespace
{
template <typename T>
::testing::AssertionResult mat_nearly_eq(
    const tmat<2, 2, T>& a, const tmat<2, 2, T>& b, T eps = T{1e-5}
)
{
    using std::abs;
    for(std::size_t c = 0; c < 2; ++c)
    {
        for(std::size_t r = 0; r < 2; ++r)
        {
            if(abs(a(r, c) - b(r, c)) > eps)
                return ::testing::AssertionFailure()
                       << "a(" << r << ", " << c << ") = " << a(r, c)
                       << ", b(" << r << ", " << c << ") = " << b(r, c);
        }
    }
    return ::testing::AssertionSuccess();
}

    /// Tolerance comparison for matrices of any shape, used by the new
    /// non-square shape tests.
    template <typename M>
    ::testing::AssertionResult mat_nearly_eq(
        const M& a, const M& b, typename M::value_type eps = typename M::value_type{1e-5}
    )
    {
        using std::abs;
        for(std::size_t c = 0; c < M::cols(); ++c)
        {
            for(std::size_t r = 0; r < M::rows(); ++r)
            {
                if(abs(a(r, c) - b(r, c)) > eps)
                    return ::testing::AssertionFailure()
                           << "a(" << r << ", " << c << ") = " << a(r, c)
                           << ", b(" << r << ", " << c << ") = " << b(r, c);
            }
        }
        return ::testing::AssertionSuccess();
    }

    /// Independent reference for a matrix product of any two shapes, used to
    /// check the hand written (and the cross shape) product overloads.
    template <typename A, typename B>
    auto mat_product_reference(const A& lhs, const B& rhs)
    {
        using result_type = decltype(lhs * rhs);
        using value_type = typename result_type::value_type;
        result_type result(value_type{0});
        for(std::size_t c = 0; c < result_type::cols(); ++c)
        {
            for(std::size_t r = 0; r < result_type::rows(); ++r)
            {
                value_type sum{0};
                for(std::size_t k = 0; k < A::cols(); ++k)
                    sum += lhs[k][r] * rhs[c][k];
                result[c][r] = sum;
            }
        }
        return result;
    }

    /// True iff `m` is the identity (1 on the main diagonal, 0 elsewhere).
    template <typename M>
    bool is_identity_matrix(const M& m)
    {
        for(std::size_t c = 0; c < M::cols(); ++c)
        {
            for(std::size_t r = 0; r < M::rows(); ++r)
            {
                if(m[c][r] != (r == c ? typename M::value_type{1} : typename M::value_type{0}))
                    return false;
            }
        }
        return true;
    }

    /// True iff every element of `m` is zero.
    template <typename M>
    bool is_zero_matrix(const M& m)
    {
        for(std::size_t c = 0; c < M::cols(); ++c)
        {
            for(std::size_t r = 0; r < M::rows(); ++r)
            {
                if(m[c][r] != typename M::value_type{0})
                    return false;
            }
        }
        return true;
    }

    /// Convert `Src` to `Dst` and verify the documented embedding rule:
    /// the top-left block is copied, missing diagonal entries are 1 and every
    /// other missing entry is 0.
    template <typename Dst, typename Src>
    void check_shape_conversion()
    {
        Src src;
        using src_value_type = typename Src::value_type;
        for(std::size_t c = 0; c < Src::cols(); ++c)
        {
            for(std::size_t r = 0; r < Src::rows(); ++r)
                src[c][r] = static_cast<src_value_type>(c * 100 + r * 10 + 2);
        }

        Dst dst(src);
        using dst_value_type = typename Dst::value_type;
        for(std::size_t c = 0; c < Dst::cols(); ++c)
        {
            for(std::size_t r = 0; r < Dst::rows(); ++r)
            {
                dst_value_type expected;
                if(c < Src::cols() && r < Src::rows())
                    expected = static_cast<dst_value_type>(src[c][r]);
                else if(c == r)
                    expected = dst_value_type{1};
                else
                    expected = dst_value_type{0};

                EXPECT_EQ(dst[c][r], expected)
                    << "conversion " << Src::cols() << "x" << Src::rows()
                    << " -> " << Dst::cols() << "x" << Dst::rows()
                    << " at (" << r << ", " << c << ")";
            }
        }
    }

    template <typename Dst, typename... Sources>
    void check_all_shape_conversions()
    {
        (check_shape_conversion<Dst, Sources>(), ...);
    }
} // namespace

// ==================== Construction ====================
TEST(Mat, Constructors)
{
    // Default construct does not initialize, `{}` value initializes to zero.
    mat2<int> zero{};
#if EIRIN_MATRIX_INIT_IDENTIFY == EIRIN_ENABLE
    EXPECT_EQ(zero(0, 0), 1);
#else
    EXPECT_EQ(zero(0, 0), 0);
#endif
    EXPECT_EQ(zero(0, 1), 0);
    EXPECT_EQ(zero(1, 0), 0);
#if EIRIN_MATRIX_INIT_IDENTIFY == EIRIN_ENABLE
    EXPECT_EQ(zero(1, 1), 1);
#else
    EXPECT_EQ(zero(1, 1), 0);
#endif

    // Construct from a scalar: GLSL `mat(2.0)` semantics, diagonal matrix.
    mat2<int> diag(2);
    EXPECT_EQ(diag(0, 0), 2);
    EXPECT_EQ(diag(1, 1), 2);
    EXPECT_EQ(diag(0, 1), 0);
    EXPECT_EQ(diag(1, 0), 0);

    // Construct from 4 scalars, column major: first column (1, 2), second (3, 4).
    mat2<int> cols(1, 2, 3, 4);
    EXPECT_EQ(cols(0, 0), 1);
    EXPECT_EQ(cols(1, 0), 2);
    EXPECT_EQ(cols(0, 1), 3);
    EXPECT_EQ(cols(1, 1), 4);
    EXPECT_EQ(cols[0], (tvec<2, int>(1, 2)));
    EXPECT_EQ(cols[1], (tvec<2, int>(3, 4)));

    // Construct from two columns, including mixed component types.
    mat2<int> from_cols(tvec<2, int>(1, 2), tvec<2, int>(3, 4));
    EXPECT_EQ(from_cols, cols);
    mat2<int> mixed_cols(tvec<2, double>(1.0, 2.0), tvec<2, float>(3.0f, 4.0f));
    EXPECT_EQ(mixed_cols, cols);

    // Construct from mixed scalar types.
    mat2<float> mixed(1, 2.5, 3u, 4.0f);
    EXPECT_FLOAT_EQ(mixed(0, 0), 1.0f);
    EXPECT_FLOAT_EQ(mixed(1, 0), 2.5f);
    EXPECT_FLOAT_EQ(mixed(0, 1), 3.0f);
    EXPECT_FLOAT_EQ(mixed(1, 1), 4.0f);

    // Conversion construct and conversion assignment, both element wise.
    mat2<double> conv(cols);
    EXPECT_DOUBLE_EQ(conv(1, 0), 2.0);
    mat2<int> assigned{};
    assigned = cols;
    EXPECT_EQ(assigned, cols);
    assigned = mat2<double>(1.9, 2.9, 3.9, 4.9);
    EXPECT_EQ(assigned, mat2<int>(1, 2, 3, 4));

    // Fixed point matrix, same rules.
    mat2<fixed32> fdiag(3_f32);
    EXPECT_EQ(fdiag(0, 0), 3_f32);
    EXPECT_EQ(fdiag(0, 1), 0_f32);
    mat2<fixed32> fcols(1_f32, 2_f32, 3_f32, 4_f32);
    EXPECT_EQ(fcols(1, 0), 2_f32);
    EXPECT_EQ(fcols[1], vec2<fixed32>(3_f32, 4_f32));
}

// ==================== Cross-Shape Conversions ====================
TEST(Mat, ShapeConversions)
{
    // Every supported shape can be converted from every other supported shape.
    check_all_shape_conversions<
        mat2i,
        mat2i, mat3i, mat4i, mat2x3i, mat3x2i, mat2x4i, mat4x2i, mat3x4i, mat4x3i>();
    check_all_shape_conversions<
        mat3i,
        mat2i, mat3i, mat4i, mat2x3i, mat3x2i, mat2x4i, mat4x2i, mat3x4i, mat4x3i>();
    check_all_shape_conversions<
        mat4i,
        mat2i, mat3i, mat4i, mat2x3i, mat3x2i, mat2x4i, mat4x2i, mat3x4i, mat4x3i>();
    check_all_shape_conversions<
        mat2x3i,
        mat2i, mat3i, mat4i, mat2x3i, mat3x2i, mat2x4i, mat4x2i, mat3x4i, mat4x3i>();
    check_all_shape_conversions<
        mat3x2i,
        mat2i, mat3i, mat4i, mat2x3i, mat3x2i, mat2x4i, mat4x2i, mat3x4i, mat4x3i>();
    check_all_shape_conversions<
        mat2x4i,
        mat2i, mat3i, mat4i, mat2x3i, mat3x2i, mat2x4i, mat4x2i, mat3x4i, mat4x3i>();
    check_all_shape_conversions<
        mat4x2i,
        mat2i, mat3i, mat4i, mat2x3i, mat3x2i, mat2x4i, mat4x2i, mat3x4i, mat4x3i>();
    check_all_shape_conversions<
        mat3x4i,
        mat2i, mat3i, mat4i, mat2x3i, mat3x2i, mat2x4i, mat4x2i, mat3x4i, mat4x3i>();
    check_all_shape_conversions<
        mat4x3i,
        mat2i, mat3i, mat4i, mat2x3i, mat3x2i, mat2x4i, mat4x2i, mat3x4i, mat4x3i>();

    // A rectangular matrix embedded in a larger square matrix contributes
    // identity entries for the missing diagonal positions.
    constexpr mat3i from23(mat2x3i(1, 2, 3, 4, 5, 6));
    static_assert(from23 == mat3i(1, 2, 3, 4, 5, 6, 0, 0, 1));
    constexpr mat4i from42(mat4x2i(1, 2, 3, 4, 5, 6, 7, 8));
    static_assert(from42 == mat4i(1, 2, 0, 0, 3, 4, 0, 0, 5, 6, 1, 0, 7, 8, 0, 1));
}

// ==================== Default Construction Semantics ====================
TEST(Mat, DefaultConstructionSemantics)
{
    // `tmat<T>(1)` is the identity and `tmat<T>(0)` the zero matrix for every
    // shape, independently of the initialization switch.
    EXPECT_TRUE(is_identity_matrix(mat2<int>(1)));
    EXPECT_TRUE(is_identity_matrix(mat2x3i(1)));
    EXPECT_TRUE(is_identity_matrix(mat3x2i(1)));
    EXPECT_TRUE(is_identity_matrix(mat2x4i(1)));
    EXPECT_TRUE(is_identity_matrix(mat3x4i(1)));
    EXPECT_TRUE(is_identity_matrix(mat4x2i(1)));
    EXPECT_TRUE(is_identity_matrix(mat4x3i(1)));
    EXPECT_TRUE(is_identity_matrix(mat3<int>(1)));
    EXPECT_TRUE(is_identity_matrix(mat4<int>(1)));
    EXPECT_TRUE(is_zero_matrix(mat2<int>(0)));
    EXPECT_TRUE(is_zero_matrix(mat2x3i(0)));
    EXPECT_TRUE(is_zero_matrix(mat3x2i(0)));
    EXPECT_TRUE(is_zero_matrix(mat2x4i(0)));
    EXPECT_TRUE(is_zero_matrix(mat3x4i(0)));
    EXPECT_TRUE(is_zero_matrix(mat4x2i(0)));
    EXPECT_TRUE(is_zero_matrix(mat4x3i(0)));
    EXPECT_TRUE(is_zero_matrix(mat3<int>(0)));
    EXPECT_TRUE(is_zero_matrix(mat4<int>(0)));

#if EIRIN_MATRIX_INIT_IDENTIFY == EIRIN_ENABLE
    // Feature enabled: both the braced and the plain default construction give
    // the identity matrix (the sentinel above proves the feature is on).
    mat2<int> v2{};
    mat2x3i v23{};
    mat3x2i v32{};
    mat2x4i v24{};
    mat3x4i v34{};
    mat4x2i v42{};
    mat4x3i v43{};
    mat3<int> v3{};
    mat4<int> v4{};
    EXPECT_TRUE(is_identity_matrix(v2));
    EXPECT_TRUE(is_identity_matrix(v23));
    EXPECT_TRUE(is_identity_matrix(v32));
    EXPECT_TRUE(is_identity_matrix(v24));
    EXPECT_TRUE(is_identity_matrix(v34));
    EXPECT_TRUE(is_identity_matrix(v42));
    EXPECT_TRUE(is_identity_matrix(v43));
    EXPECT_TRUE(is_identity_matrix(v3));
    EXPECT_TRUE(is_identity_matrix(v4));
    mat2<int> u2;
    mat2x3i u23;
    mat3x2i u32;
    mat2x4i u24;
    mat3x4i u34;
    mat4x2i u42;
    mat4x3i u43;
    mat3<int> u3;
    mat4<int> u4;
    EXPECT_TRUE(is_identity_matrix(u2));
    EXPECT_TRUE(is_identity_matrix(u23));
    EXPECT_TRUE(is_identity_matrix(u32));
    EXPECT_TRUE(is_identity_matrix(u24));
    EXPECT_TRUE(is_identity_matrix(u34));
    EXPECT_TRUE(is_identity_matrix(u42));
    EXPECT_TRUE(is_identity_matrix(u43));
    EXPECT_TRUE(is_identity_matrix(u3));
    EXPECT_TRUE(is_identity_matrix(u4));
#else
    // Feature disabled: `{}` is the documented zero initialization; the plain
    // form is intentionally left uninitialized and is not read here.
    mat2<int> v2{};
    mat2x3i v23{};
    mat3x2i v32{};
    mat2x4i v24{};
    mat3x4i v34{};
    mat4x2i v42{};
    mat4x3i v43{};
    mat3<int> v3{};
    mat4<int> v4{};
    EXPECT_TRUE(is_zero_matrix(v2));
    EXPECT_TRUE(is_zero_matrix(v23));
    EXPECT_TRUE(is_zero_matrix(v32));
    EXPECT_TRUE(is_zero_matrix(v24));
    EXPECT_TRUE(is_zero_matrix(v34));
    EXPECT_TRUE(is_zero_matrix(v42));
    EXPECT_TRUE(is_zero_matrix(v43));
    EXPECT_TRUE(is_zero_matrix(v3));
    EXPECT_TRUE(is_zero_matrix(v4));
#endif
}

// ==================== Type Traits and Aliases ====================
TEST(Mat, TypeTraits)
{
    static_assert(std::is_same_v<mat2<int>, tmat<2, 2, int>>);
    static_assert(std::is_same_v<mat2x2<int>, tmat<2, 2, int>>);
    static_assert(std::is_same_v<mat2i, tmat<2, 2, int>>);
    static_assert(std::is_same_v<mat2u, tmat<2, 2, unsigned int>>);
    static_assert(std::is_same_v<mat2x2i, tmat<2, 2, int>>);
    static_assert(std::is_same_v<mat2i32, tmat<2, 2, std::int32_t>>);
    static_assert(std::is_same_v<mat2u64, tmat<2, 2, std::uint64_t>>);
    static_assert(std::is_same_v<mat2f, tmat<2, 2, float>>);
    static_assert(std::is_same_v<mat2x2d, tmat<2, 2, double>>);
    static_assert(std::is_same_v<mat2fixed32, tmat<2, 2, fixed32>>);
    // fixed: `long` is 4 bytes on Windows (and wasm32), replace with int64_t
    static_assert(std::is_same_v<mat2fixed<int, std::int64_t, 16>, tmat<2, 2, fixed_num<int, std::int64_t, 16, false>>>);
    static_assert(std::is_same_v<mat3<int>, tmat<3, 3, int>>);
    static_assert(std::is_same_v<mat3x3<int>, tmat<3, 3, int>>);
    static_assert(std::is_same_v<mat3i, tmat<3, 3, int>>);
    static_assert(std::is_same_v<mat3x3u, tmat<3, 3, unsigned int>>);
    static_assert(std::is_same_v<mat3i32, tmat<3, 3, std::int32_t>>);
    static_assert(std::is_same_v<mat3u64, tmat<3, 3, std::uint64_t>>);
    static_assert(std::is_same_v<mat3f, tmat<3, 3, float>>);
    static_assert(std::is_same_v<mat3x3d, tmat<3, 3, double>>);
    static_assert(std::is_same_v<mat3fixed32, tmat<3, 3, fixed32>>);
    static_assert(std::is_same_v<mat3fixed<int, std::int64_t, 16>, tmat<3, 3, fixed_num<int, std::int64_t, 16, false>>>);
    static_assert(std::is_same_v<mat3<int>::col_type, tvec<3, int>>);
    static_assert(std::is_same_v<mat3<int>::transpose_type, tmat<3, 3, int>>);
    static_assert(std::is_same_v<mat4<int>, tmat<4, 4, int>>);
    static_assert(std::is_same_v<mat4x4<int>, tmat<4, 4, int>>);
    static_assert(std::is_same_v<mat4i, tmat<4, 4, int>>);
    static_assert(std::is_same_v<mat4x4u, tmat<4, 4, unsigned int>>);
    static_assert(std::is_same_v<mat4i32, tmat<4, 4, std::int32_t>>);
    static_assert(std::is_same_v<mat4u64, tmat<4, 4, std::uint64_t>>);
    static_assert(std::is_same_v<mat4f, tmat<4, 4, float>>);
    static_assert(std::is_same_v<mat4x4d, tmat<4, 4, double>>);
    static_assert(std::is_same_v<mat4fixed32, tmat<4, 4, fixed32>>);
    static_assert(std::is_same_v<mat4fixed<int, std::int64_t, 16>, tmat<4, 4, fixed_num<int, std::int64_t, 16, false>>>);
    static_assert(std::is_same_v<mat4<int>::col_type, tvec<4, int>>);
    static_assert(std::is_same_v<mat4<int>::transpose_type, tmat<4, 4, int>>);
    static_assert(std::is_same_v<mat2x3<int>, tmat<2, 3, int>>);
    static_assert(std::is_same_v<mat3x2<int>, tmat<3, 2, int>>);
    static_assert(std::is_same_v<mat2x3i, tmat<2, 3, int>>);
    static_assert(std::is_same_v<mat3x2u, tmat<3, 2, unsigned int>>);
    static_assert(std::is_same_v<mat2x3i32, tmat<2, 3, std::int32_t>>);
    static_assert(std::is_same_v<mat3x2u64, tmat<3, 2, std::uint64_t>>);
    static_assert(std::is_same_v<mat2x3f, tmat<2, 3, float>>);
    static_assert(std::is_same_v<mat3x2d, tmat<3, 2, double>>);
    static_assert(std::is_same_v<mat2x3fixed32, tmat<2, 3, fixed32>>);
    static_assert(std::is_same_v<mat3x2fixed32, tmat<3, 2, fixed32>>);
    static_assert(std::is_same_v<mat2x3fixed<int, std::int64_t, 16>, tmat<2, 3, fixed_num<int, std::int64_t, 16, false>>>);
    static_assert(std::is_same_v<mat2x3<int>::transpose_type, tmat<3, 2, int>>);
    static_assert(std::is_same_v<mat3x2<int>::transpose_type, tmat<2, 3, int>>);

    // The four new non-square shapes: matCxR is C columns and R rows.
    // 2x4 shape
    static_assert(std::is_same_v<mat2x4<int>, tmat<2, 4, int>>);
    static_assert(std::is_same_v<mat2x4i, tmat<2, 4, int>>);
    static_assert(std::is_same_v<mat2x4u, tmat<2, 4, unsigned int>>);
    static_assert(std::is_same_v<mat2x4i8, tmat<2, 4, std::int8_t>>);
    static_assert(std::is_same_v<mat2x4u8, tmat<2, 4, std::uint8_t>>);
    static_assert(std::is_same_v<mat2x4i16, tmat<2, 4, std::int16_t>>);
    static_assert(std::is_same_v<mat2x4u16, tmat<2, 4, std::uint16_t>>);
    static_assert(std::is_same_v<mat2x4i32, tmat<2, 4, std::int32_t>>);
    static_assert(std::is_same_v<mat2x4u32, tmat<2, 4, std::uint32_t>>);
    static_assert(std::is_same_v<mat2x4i64, tmat<2, 4, std::int64_t>>);
    static_assert(std::is_same_v<mat2x4u64, tmat<2, 4, std::uint64_t>>);
#ifdef EIRIN_MATH_HAS_INT128
    static_assert(std::is_same_v<mat2x4i128, tmat<2, 4, detail::int128_t>>);
    static_assert(std::is_same_v<mat2x4u128, tmat<2, 4, detail::uint128_t>>);
#endif
    static_assert(std::is_same_v<mat2x4f, tmat<2, 4, float>>);
    static_assert(std::is_same_v<mat2x4d, tmat<2, 4, double>>);
#ifdef __STDCPP_FLOAT16_T__
    static_assert(std::is_same_v<mat2x4f16, tmat<2, 4, std::float16_t>>);
#endif
#ifdef __STDCPP_FLOAT32_T__
    static_assert(std::is_same_v<mat2x4f32, tmat<2, 4, std::float32_t>>);
#endif
#ifdef __STDCPP_FLOAT64_T__
    static_assert(std::is_same_v<mat2x4f64, tmat<2, 4, std::float64_t>>);
#endif
#ifdef __STDCPP_FLOAT128_T__
    static_assert(std::is_same_v<mat2x4f128, tmat<2, 4, std::float128_t>>);
#endif
#ifdef __STDCPP_BFLOAT16_T__
    static_assert(std::is_same_v<mat2x4bf16, tmat<2, 4, std::bfloat16_t>>);
#endif
    static_assert(std::is_same_v<mat2x4fixed<int, std::int64_t, 16>, tmat<2, 4, fixed_num<int, std::int64_t, 16, false>>>);
    static_assert(std::is_same_v<mat2x4fixed32, tmat<2, 4, fixed32>>);
#ifdef EIRIN_MATH_HAS_INT128
    static_assert(std::is_same_v<mat2x4fixed64, tmat<2, 4, fixed64>>);
#endif
    static_assert(std::is_same_v<mat2x4<int>::value_type, int>);
    static_assert(std::is_same_v<mat2x4<int>::col_type, tvec<4, int>>);
    static_assert(std::is_same_v<mat2x4<int>::row_type, tvec<2, int>>);
    static_assert(std::is_same_v<mat2x4<int>::transpose_type, tmat<4, 2, int>>);
    static_assert(std::is_same_v<mat2x4<int>::transpose_type::transpose_type, mat2x4<int>>);
    static_assert(std::is_same_v<mat2x4<int>::type, tmat<2, 4, int>>);
    static_assert(std::is_same_v<mat2x4<int>::is_tmat_type, std::true_type>);
    static_assert(matrix_type<mat2x4<int>>);
    static_assert(sizeof(mat2x4<int>) == 8 * sizeof(int));
    static_assert(sizeof(mat2x4<float>) == 32);
    static_assert(std::is_trivially_copyable_v<mat2x4<int>>);
    static_assert(std::is_trivially_copy_constructible_v<mat2x4<int>>);
    static_assert(std::is_nothrow_copy_constructible_v<mat2x4<int>>);
    static_assert(std::is_standard_layout_v<mat2x4<int>>);
    static_assert(std::is_trivially_destructible_v<mat2x4<fixed32>>);

    // 3x4 shape
    static_assert(std::is_same_v<mat3x4<int>, tmat<3, 4, int>>);
    static_assert(std::is_same_v<mat3x4i, tmat<3, 4, int>>);
    static_assert(std::is_same_v<mat3x4u, tmat<3, 4, unsigned int>>);
    static_assert(std::is_same_v<mat3x4i8, tmat<3, 4, std::int8_t>>);
    static_assert(std::is_same_v<mat3x4u8, tmat<3, 4, std::uint8_t>>);
    static_assert(std::is_same_v<mat3x4i16, tmat<3, 4, std::int16_t>>);
    static_assert(std::is_same_v<mat3x4u16, tmat<3, 4, std::uint16_t>>);
    static_assert(std::is_same_v<mat3x4i32, tmat<3, 4, std::int32_t>>);
    static_assert(std::is_same_v<mat3x4u32, tmat<3, 4, std::uint32_t>>);
    static_assert(std::is_same_v<mat3x4i64, tmat<3, 4, std::int64_t>>);
    static_assert(std::is_same_v<mat3x4u64, tmat<3, 4, std::uint64_t>>);
#ifdef EIRIN_MATH_HAS_INT128
    static_assert(std::is_same_v<mat3x4i128, tmat<3, 4, detail::int128_t>>);
    static_assert(std::is_same_v<mat3x4u128, tmat<3, 4, detail::uint128_t>>);
#endif
    static_assert(std::is_same_v<mat3x4f, tmat<3, 4, float>>);
    static_assert(std::is_same_v<mat3x4d, tmat<3, 4, double>>);
#ifdef __STDCPP_FLOAT16_T__
    static_assert(std::is_same_v<mat3x4f16, tmat<3, 4, std::float16_t>>);
#endif
#ifdef __STDCPP_FLOAT32_T__
    static_assert(std::is_same_v<mat3x4f32, tmat<3, 4, std::float32_t>>);
#endif
#ifdef __STDCPP_FLOAT64_T__
    static_assert(std::is_same_v<mat3x4f64, tmat<3, 4, std::float64_t>>);
#endif
#ifdef __STDCPP_FLOAT128_T__
    static_assert(std::is_same_v<mat3x4f128, tmat<3, 4, std::float128_t>>);
#endif
#ifdef __STDCPP_BFLOAT16_T__
    static_assert(std::is_same_v<mat3x4bf16, tmat<3, 4, std::bfloat16_t>>);
#endif
    static_assert(std::is_same_v<mat3x4fixed<int, std::int64_t, 16>, tmat<3, 4, fixed_num<int, std::int64_t, 16, false>>>);
    static_assert(std::is_same_v<mat3x4fixed32, tmat<3, 4, fixed32>>);
#ifdef EIRIN_MATH_HAS_INT128
    static_assert(std::is_same_v<mat3x4fixed64, tmat<3, 4, fixed64>>);
#endif
    static_assert(std::is_same_v<mat3x4<int>::value_type, int>);
    static_assert(std::is_same_v<mat3x4<int>::col_type, tvec<4, int>>);
    static_assert(std::is_same_v<mat3x4<int>::row_type, tvec<3, int>>);
    static_assert(std::is_same_v<mat3x4<int>::transpose_type, tmat<4, 3, int>>);
    static_assert(std::is_same_v<mat3x4<int>::transpose_type::transpose_type, mat3x4<int>>);
    static_assert(std::is_same_v<mat3x4<int>::type, tmat<3, 4, int>>);
    static_assert(std::is_same_v<mat3x4<int>::is_tmat_type, std::true_type>);
    static_assert(matrix_type<mat3x4<int>>);
    static_assert(sizeof(mat3x4<int>) == 12 * sizeof(int));
    static_assert(sizeof(mat3x4<float>) == 48);
    static_assert(std::is_trivially_copyable_v<mat3x4<int>>);
    static_assert(std::is_trivially_copy_constructible_v<mat3x4<int>>);
    static_assert(std::is_nothrow_copy_constructible_v<mat3x4<int>>);
    static_assert(std::is_standard_layout_v<mat3x4<int>>);
    static_assert(std::is_trivially_destructible_v<mat3x4<fixed32>>);

    // 4x2 shape
    static_assert(std::is_same_v<mat4x2<int>, tmat<4, 2, int>>);
    static_assert(std::is_same_v<mat4x2i, tmat<4, 2, int>>);
    static_assert(std::is_same_v<mat4x2u, tmat<4, 2, unsigned int>>);
    static_assert(std::is_same_v<mat4x2i8, tmat<4, 2, std::int8_t>>);
    static_assert(std::is_same_v<mat4x2u8, tmat<4, 2, std::uint8_t>>);
    static_assert(std::is_same_v<mat4x2i16, tmat<4, 2, std::int16_t>>);
    static_assert(std::is_same_v<mat4x2u16, tmat<4, 2, std::uint16_t>>);
    static_assert(std::is_same_v<mat4x2i32, tmat<4, 2, std::int32_t>>);
    static_assert(std::is_same_v<mat4x2u32, tmat<4, 2, std::uint32_t>>);
    static_assert(std::is_same_v<mat4x2i64, tmat<4, 2, std::int64_t>>);
    static_assert(std::is_same_v<mat4x2u64, tmat<4, 2, std::uint64_t>>);
#ifdef EIRIN_MATH_HAS_INT128
    static_assert(std::is_same_v<mat4x2i128, tmat<4, 2, detail::int128_t>>);
    static_assert(std::is_same_v<mat4x2u128, tmat<4, 2, detail::uint128_t>>);
#endif
    static_assert(std::is_same_v<mat4x2f, tmat<4, 2, float>>);
    static_assert(std::is_same_v<mat4x2d, tmat<4, 2, double>>);
#ifdef __STDCPP_FLOAT16_T__
    static_assert(std::is_same_v<mat4x2f16, tmat<4, 2, std::float16_t>>);
#endif
#ifdef __STDCPP_FLOAT32_T__
    static_assert(std::is_same_v<mat4x2f32, tmat<4, 2, std::float32_t>>);
#endif
#ifdef __STDCPP_FLOAT64_T__
    static_assert(std::is_same_v<mat4x2f64, tmat<4, 2, std::float64_t>>);
#endif
#ifdef __STDCPP_FLOAT128_T__
    static_assert(std::is_same_v<mat4x2f128, tmat<4, 2, std::float128_t>>);
#endif
#ifdef __STDCPP_BFLOAT16_T__
    static_assert(std::is_same_v<mat4x2bf16, tmat<4, 2, std::bfloat16_t>>);
#endif
    static_assert(std::is_same_v<mat4x2fixed<int, std::int64_t, 16>, tmat<4, 2, fixed_num<int, std::int64_t, 16, false>>>);
    static_assert(std::is_same_v<mat4x2fixed32, tmat<4, 2, fixed32>>);
#ifdef EIRIN_MATH_HAS_INT128
    static_assert(std::is_same_v<mat4x2fixed64, tmat<4, 2, fixed64>>);
#endif
    static_assert(std::is_same_v<mat4x2<int>::value_type, int>);
    static_assert(std::is_same_v<mat4x2<int>::col_type, tvec<2, int>>);
    static_assert(std::is_same_v<mat4x2<int>::row_type, tvec<4, int>>);
    static_assert(std::is_same_v<mat4x2<int>::transpose_type, tmat<2, 4, int>>);
    static_assert(std::is_same_v<mat4x2<int>::transpose_type::transpose_type, mat4x2<int>>);
    static_assert(std::is_same_v<mat4x2<int>::type, tmat<4, 2, int>>);
    static_assert(std::is_same_v<mat4x2<int>::is_tmat_type, std::true_type>);
    static_assert(matrix_type<mat4x2<int>>);
    static_assert(sizeof(mat4x2<int>) == 8 * sizeof(int));
    static_assert(sizeof(mat4x2<float>) == 32);
    static_assert(std::is_trivially_copyable_v<mat4x2<int>>);
    static_assert(std::is_trivially_copy_constructible_v<mat4x2<int>>);
    static_assert(std::is_nothrow_copy_constructible_v<mat4x2<int>>);
    static_assert(std::is_standard_layout_v<mat4x2<int>>);
    static_assert(std::is_trivially_destructible_v<mat4x2<fixed32>>);

    // 4x3 shape
    static_assert(std::is_same_v<mat4x3<int>, tmat<4, 3, int>>);
    static_assert(std::is_same_v<mat4x3i, tmat<4, 3, int>>);
    static_assert(std::is_same_v<mat4x3u, tmat<4, 3, unsigned int>>);
    static_assert(std::is_same_v<mat4x3i8, tmat<4, 3, std::int8_t>>);
    static_assert(std::is_same_v<mat4x3u8, tmat<4, 3, std::uint8_t>>);
    static_assert(std::is_same_v<mat4x3i16, tmat<4, 3, std::int16_t>>);
    static_assert(std::is_same_v<mat4x3u16, tmat<4, 3, std::uint16_t>>);
    static_assert(std::is_same_v<mat4x3i32, tmat<4, 3, std::int32_t>>);
    static_assert(std::is_same_v<mat4x3u32, tmat<4, 3, std::uint32_t>>);
    static_assert(std::is_same_v<mat4x3i64, tmat<4, 3, std::int64_t>>);
    static_assert(std::is_same_v<mat4x3u64, tmat<4, 3, std::uint64_t>>);
#ifdef EIRIN_MATH_HAS_INT128
    static_assert(std::is_same_v<mat4x3i128, tmat<4, 3, detail::int128_t>>);
    static_assert(std::is_same_v<mat4x3u128, tmat<4, 3, detail::uint128_t>>);
#endif
    static_assert(std::is_same_v<mat4x3f, tmat<4, 3, float>>);
    static_assert(std::is_same_v<mat4x3d, tmat<4, 3, double>>);
#ifdef __STDCPP_FLOAT16_T__
    static_assert(std::is_same_v<mat4x3f16, tmat<4, 3, std::float16_t>>);
#endif
#ifdef __STDCPP_FLOAT32_T__
    static_assert(std::is_same_v<mat4x3f32, tmat<4, 3, std::float32_t>>);
#endif
#ifdef __STDCPP_FLOAT64_T__
    static_assert(std::is_same_v<mat4x3f64, tmat<4, 3, std::float64_t>>);
#endif
#ifdef __STDCPP_FLOAT128_T__
    static_assert(std::is_same_v<mat4x3f128, tmat<4, 3, std::float128_t>>);
#endif
#ifdef __STDCPP_BFLOAT16_T__
    static_assert(std::is_same_v<mat4x3bf16, tmat<4, 3, std::bfloat16_t>>);
#endif
    static_assert(std::is_same_v<mat4x3fixed<int, std::int64_t, 16>, tmat<4, 3, fixed_num<int, std::int64_t, 16, false>>>);
    static_assert(std::is_same_v<mat4x3fixed32, tmat<4, 3, fixed32>>);
#ifdef EIRIN_MATH_HAS_INT128
    static_assert(std::is_same_v<mat4x3fixed64, tmat<4, 3, fixed64>>);
#endif
    static_assert(std::is_same_v<mat4x3<int>::value_type, int>);
    static_assert(std::is_same_v<mat4x3<int>::col_type, tvec<3, int>>);
    static_assert(std::is_same_v<mat4x3<int>::row_type, tvec<4, int>>);
    static_assert(std::is_same_v<mat4x3<int>::transpose_type, tmat<3, 4, int>>);
    static_assert(std::is_same_v<mat4x3<int>::transpose_type::transpose_type, mat4x3<int>>);
    static_assert(std::is_same_v<mat4x3<int>::type, tmat<4, 3, int>>);
    static_assert(std::is_same_v<mat4x3<int>::is_tmat_type, std::true_type>);
    static_assert(matrix_type<mat4x3<int>>);
    static_assert(sizeof(mat4x3<int>) == 12 * sizeof(int));
    static_assert(sizeof(mat4x3<float>) == 48);
    static_assert(std::is_trivially_copyable_v<mat4x3<int>>);
    static_assert(std::is_trivially_copy_constructible_v<mat4x3<int>>);
    static_assert(std::is_nothrow_copy_constructible_v<mat4x3<int>>);
    static_assert(std::is_standard_layout_v<mat4x3<int>>);
    static_assert(std::is_trivially_destructible_v<mat4x3<fixed32>>);

    static_assert(std::is_same_v<mat2<int>::value_type, int>);
    static_assert(std::is_same_v<mat2<int>::col_type, tvec<2, int>>);
    static_assert(std::is_same_v<mat2<int>::row_type, tvec<2, int>>);
    static_assert(std::is_same_v<mat2<int>::transpose_type, tmat<2, 2, int>>);
    static_assert(std::is_same_v<mat2<int>::type, tmat<2, 2, int>>);
    static_assert(std::is_same_v<mat2<int>::is_tmat_type, std::true_type>);
    static_assert(matrix_type<mat2<int>>);
    static_assert(!matrix_type<tvec<2, int>>);
    static_assert(vector_type<tvec<2, int>>);
    static_assert(scalar_type<int>);
    static_assert(scalar_type<float>);
    static_assert(scalar_type<fixed32>);
    static_assert(!scalar_type<mat2<int>>);
    static_assert(!scalar_type<tvec<2, int>>);
    static_assert(fractional_scalar<float>);
    static_assert(fractional_scalar<fixed32>);
    static_assert(!fractional_scalar<int>);

    // Layout: a plain column array, no padding, trivially copyable.
    static_assert(sizeof(mat2<int>) == 4 * sizeof(int));
    static_assert(sizeof(mat2<float>) == 16);
    static_assert(std::is_trivially_copyable_v<mat2<int>>);
    static_assert(std::is_trivially_copy_constructible_v<mat2<int>>);
    static_assert(std::is_nothrow_copy_constructible_v<mat2<int>>);
    static_assert(std::is_standard_layout_v<mat2<int>>);
    static_assert(std::is_trivially_destructible_v<mat2<fixed32>>);

    EXPECT_EQ(mat2<int>::size(), 2u);
    EXPECT_EQ(mat2<int>::rows(), 2u);
    EXPECT_EQ(mat2<int>::cols(), 2u);
    EXPECT_EQ(mat3<int>::size(), 3u);
    EXPECT_EQ(mat3<int>::rows(), 3u);
    EXPECT_EQ(mat3<int>::cols(), 3u);
    EXPECT_EQ(mat4<int>::size(), 4u);
    EXPECT_EQ(mat4<int>::rows(), 4u);
    EXPECT_EQ(mat4<int>::cols(), 4u);
    EXPECT_EQ(mat2x4<int>::size(), 2u);
    EXPECT_EQ(mat2x4<int>::rows(), 4u);
    EXPECT_EQ(mat2x4<int>::cols(), 2u);
    EXPECT_EQ(mat3x4<int>::size(), 3u);
    EXPECT_EQ(mat3x4<int>::rows(), 4u);
    EXPECT_EQ(mat3x4<int>::cols(), 3u);
    EXPECT_EQ(mat4x2<int>::size(), 4u);
    EXPECT_EQ(mat4x2<int>::rows(), 2u);
    EXPECT_EQ(mat4x2<int>::cols(), 4u);
    EXPECT_EQ(mat4x3<int>::size(), 4u);
    EXPECT_EQ(mat4x3<int>::rows(), 3u);
    EXPECT_EQ(mat4x3<int>::cols(), 4u);
}

// ==================== Element Access ====================
TEST(Mat, ElementAccess)
{
    mat2<int> m(1, 2, 3, 4); // column major: col0 = (1, 2), col1 = (3, 4)

    // operator[] gives a column, operator() gives an element.
    EXPECT_EQ(m[0][0], 1);
    EXPECT_EQ(m[0][1], 2);
    EXPECT_EQ(m[1][0], 3);
    EXPECT_EQ(m[1][1], 4);
    EXPECT_EQ(m(0, 0), 1);
    EXPECT_EQ(m(1, 0), 2);
    EXPECT_EQ(m(0, 1), 3);
    EXPECT_EQ(m(1, 1), 4);

    // m[col][row] and m(row, col) are the same element.
    EXPECT_EQ(m[1][0], m(0, 1));
    EXPECT_EQ(m[0][1], m(1, 0));

    m[1][0] = 30;
    EXPECT_EQ(m(0, 1), 30);
    m(1, 0) = 20;
    EXPECT_EQ(m[0][1], 20);

    const mat2<int> cm(1, 2, 3, 4);
    EXPECT_EQ(cm[1][1], 4);
    EXPECT_EQ(cm(1, 1), 4);

#ifdef EIRIN_HAS_CXX_FEATURE_MULTIDIM_SUBSCRIPT
    // Note: `m[r, c]` needs its own parentheses inside gtest macros, the
    // preprocessor splits the comma of the subscript otherwise.
    EXPECT_EQ((m[0, 1]), m(0, 1));
    EXPECT_EQ((m[1, 0]), m(1, 0));
    m[1, 1] = 40;
    EXPECT_EQ(m(1, 1), 40);
#endif
}

// ==================== Checked Access (at / element) ====================
TEST(Mat, CheckedAccess)
{
    mat2<int> m(1, 2, 3, 4); // col0 = (1, 2), col1 = (3, 4)
    const mat2<int> cm(1, 2, 3, 4);

    // at() is bounds checked: index in [0, rows()) / [0, cols()).
    EXPECT_EQ(m.at(0)[0], 1);
    EXPECT_EQ(m.at(1)[1], 4);
    EXPECT_EQ(m.at(0, 1), 3);
    EXPECT_EQ(m.at(1, 0), 2);
    EXPECT_EQ(cm.at(1)[0], 3);
    EXPECT_EQ(cm.at(0, 1), 3);
    m.at(1)[0] = 30;
    EXPECT_EQ(m(0, 1), 30);
    m.at(1, 0) = 20;
    EXPECT_EQ(m(1, 0), 20);
#ifndef EIRIN_NO_EXCEPTIONS
    EXPECT_THROW((void)m.at(2), std::out_of_range);
    EXPECT_THROW((void)cm.at(2), std::out_of_range);
    EXPECT_THROW((void)m.at(0, 2), std::out_of_range);
    EXPECT_THROW((void)m.at(2, 0), std::out_of_range);
    EXPECT_THROW((void)m.at(-1, -1), std::out_of_range);
#endif

    // element() wraps: negative counts from the end, out of range wraps around.
    EXPECT_EQ(m.element(1)[1], 4);
    EXPECT_EQ(m.element(-1)[0], 30);
    EXPECT_EQ(m.element(-1, -1), 4);
    EXPECT_EQ(m.element(2, 2), 1);
    EXPECT_EQ(cm.element(-1, 0), 2);
    m.element(-1, -1) = 44;
    EXPECT_EQ(m(1, 1), 44);
}

// ==================== Arithmetic ====================
TEST(Mat, Arithmetic)
{
    mat2<int> a(1, 2, 3, 4); // col0 = (1, 2), col1 = (3, 4)
    mat2<int> b(5, 6, 7, 8);

    EXPECT_EQ(a + b, mat2<int>(6, 8, 10, 12));
    EXPECT_EQ(a - b, mat2<int>(-4, -4, -4, -4));
    EXPECT_EQ(+a, a);
    EXPECT_EQ(-a, mat2<int>(-1, -2, -3, -4));

    // Scalar on both sides (an extension over GLSL, consistent with tvec).
    EXPECT_EQ(a + 1, mat2<int>(2, 3, 4, 5));
    EXPECT_EQ(1 + a, mat2<int>(2, 3, 4, 5));
    EXPECT_EQ(a - 1, mat2<int>(0, 1, 2, 3));
    EXPECT_EQ(10 - a, mat2<int>(9, 8, 7, 6));
    EXPECT_EQ(a * 2, mat2<int>(2, 4, 6, 8));
    EXPECT_EQ(2 * a, mat2<int>(2, 4, 6, 8));
    EXPECT_EQ(a / 2, mat2<int>(0, 1, 1, 2));
    EXPECT_EQ(100 / a, mat2<int>(100, 50, 33, 25));

    mat2<int> c(a);
    c += b;
    EXPECT_EQ(c, a + b);
    c = a;
    c -= b;
    EXPECT_EQ(c, a - b);
    c = a;
    c += 1;
    EXPECT_EQ(c, a + 1);
    c = a;
    c -= 1;
    EXPECT_EQ(c, a - 1);
    c = a;
    c *= 2;
    EXPECT_EQ(c, a * 2);
    c = a;
    c /= 2;
    EXPECT_EQ(c, a / 2);
    c = a;
    c *= b;
    EXPECT_EQ(c, a * b);

    c = a;
    EXPECT_EQ(++c, a + 1);
    c = a;
    EXPECT_EQ(c++, a);
    EXPECT_EQ(c, a + 1);
    c = a;
    EXPECT_EQ(--c, a - 1);
    c = a;
    EXPECT_EQ(c--, a);
    EXPECT_EQ(c, a - 1);
}

// ==================== Matrix and Vector Products ====================
TEST(Mat, Multiply)
{
    // a = [[1, 2], [3, 4]], b = [[5, 6], [7, 8]]
    mat2<int> a(1, 3, 2, 4);
    mat2<int> b(5, 7, 6, 8);

    // a * b = [[19, 22], [43, 50]], column major.
    EXPECT_EQ(a * b, mat2<int>(19, 43, 22, 50));
    EXPECT_NE(a * b, b * a);

    // Matrix * vector, vector * matrix.
    EXPECT_EQ((a * tvec<2, int>(1, 2)), (tvec<2, int>(5, 11)));
    EXPECT_EQ((tvec<2, int>(1, 2) * a), (tvec<2, int>(7, 10)));

    // Identity behaves as identity, on both sides.
    mat2<int> identity(1, 0, 0, 1);
    EXPECT_EQ(a * identity, a);
    EXPECT_EQ(identity * a, a);
    EXPECT_EQ((a * tvec<2, int>(1, 2)), ((a * identity) * tvec<2, int>(1, 2)));

    // Fixed point products are exact for these values.
    mat2<fixed32> fa(1_f32, 3_f32, 2_f32, 4_f32);
    mat2<fixed32> fb(5_f32, 7_f32, 6_f32, 8_f32);
    EXPECT_EQ(fa * fb, mat2<fixed32>(19_f32, 43_f32, 22_f32, 50_f32));
    EXPECT_EQ(fa * vec2<fixed32>(1_f32, 2_f32), vec2<fixed32>(5_f32, 11_f32));
    EXPECT_EQ(vec2<fixed32>(1_f32, 2_f32) * fa, vec2<fixed32>(7_f32, 10_f32));
}

// ==================== Comparison ====================
TEST(Mat, Compare)
{
    mat2<int> a(1, 2, 3, 4);
    mat2<int> b(1, 2, 3, 5);
    EXPECT_TRUE(a == a);
    EXPECT_FALSE(a == b);
    EXPECT_TRUE(a != b);
    EXPECT_FALSE(a != a);

    mat2<float> f(1.f, 2.f, 3.f, 4.f);
    EXPECT_TRUE(f.nearly_eq(f));
    EXPECT_FALSE(f == mat2<float>(1.f + 1e-4f, 2.f, 3.f, 4.f));
    EXPECT_TRUE(f.nearly_eq(mat2<float>(1.f + 1e-7f, 2.f, 3.f, 4.f)));
    EXPECT_FALSE(f.nearly_eq(mat2<float>(1.f + 1e-4f, 2.f, 3.f, 4.f)));
    EXPECT_FALSE(f.nearly_eq(mat2<float>(1.f + 1e-1f, 2.f, 3.f, 4.f)));

    mat2<fixed32> fm(1_f32, 2_f32, 3_f32, 4_f32);
    EXPECT_TRUE(fm.nearly_eq(fm));
    EXPECT_FALSE(fm.nearly_eq(mat2<fixed32>(2_f32, 2_f32, 3_f32, 4_f32)));
}

// ==================== Transpose and Determinant ====================
TEST(Mat, TransposeDeterminant)
{
    // a = [[1, 2], [3, 4]], transpose = [[1, 3], [2, 4]].
    mat2<int> a(1, 3, 2, 4);
    EXPECT_EQ(transpose(a), mat2<int>(1, 2, 3, 4));
    EXPECT_EQ(transpose(transpose(a)), a);
    EXPECT_EQ(transpose(a)(0, 1), a(1, 0));
    EXPECT_EQ(transpose(a)(1, 0), a(0, 1));

    EXPECT_EQ(determinant(a), -2);
    EXPECT_EQ(determinant(transpose(a)), determinant(a));
    EXPECT_EQ(determinant(mat2<int>(1, 0, 0, 1)), 1);

    mat2<fixed32> fa(1_f32, 3_f32, 2_f32, 4_f32);
    EXPECT_EQ(determinant(fa), -2_f32);
    EXPECT_EQ(transpose(fa), mat2<fixed32>(1_f32, 2_f32, 3_f32, 4_f32));
}

// ==================== Inverse ====================
TEST(Mat, Inverse)
{
    // a = [[4, 2], [7, 6]], det = 10, inverse = [[0.6, -0.2], [-0.7, 0.4]].
    mat2<float> a(4.f, 7.f, 2.f, 6.f);
    EXPECT_FLOAT_EQ(determinant(a), 10.f);

    const mat2<float> identity(1.f, 0.f, 0.f, 1.f);
    mat2<float> inv = inverse(a);
    EXPECT_TRUE(mat_nearly_eq(a * inv, identity, 1e-5f));
    EXPECT_TRUE(mat_nearly_eq(inv * a, identity, 1e-5f));
    EXPECT_TRUE(mat_nearly_eq(inv, mat2<float>(0.6f, -0.7f, -0.2f, 0.4f), 1e-5f));

    // a / b is defined as a * inverse(b).
    mat2<float> b(1.f, 2.f, 3.f, 5.f);
    EXPECT_TRUE(mat_nearly_eq(a / b, a * inverse(b), 1e-5f));

    // Fixed point inverse is only accurate to the fixed point precision.
    mat2<fixed32> fa(4_f32, 7_f32, 2_f32, 6_f32);
    EXPECT_TRUE(mat_nearly_eq(fa * inverse(fa), mat2<fixed32>(1_f32, 0_f32, 0_f32, 1_f32), 0.01_f32));
}

// ==================== 3x3 ====================
TEST(Mat, ThreeByThree)
{
    using mat3 = tmat<3, 3, int>;

    // Columns (1, 2, 3), (0, 1, 4), (5, 6, 0): det = 1, so the inverse is the
    // cofactor matrix and stays exact for integers, floats and fixed point.
    mat3 a(tvec<3, int>(1, 2, 3), tvec<3, int>(0, 1, 4), tvec<3, int>(5, 6, 0));
    mat3 b(tvec<3, int>(2, 1, 0), tvec<3, int>(0, 3, 1), tvec<3, int>(1, 0, 4));
    mat3 identity(1, 0, 0, 0, 1, 0, 0, 0, 1);

    static_assert(mat3::size() == 3);
    static_assert(mat3::rows() == 3);
    static_assert(mat3::cols() == 3);
    static_assert(sizeof(mat3) == 9 * sizeof(int));
    static_assert(std::is_trivially_copyable_v<mat3>);

    EXPECT_EQ(a(0, 0), 1);
    EXPECT_EQ(a(1, 0), 2);
    EXPECT_EQ(a(0, 2), 5);
    EXPECT_EQ(a[2], (tvec<3, int>(5, 6, 0)));
    EXPECT_EQ(determinant(a), 1);

    // Comparison, increment and compound assignment.
    EXPECT_TRUE(a == a);
    EXPECT_TRUE(a != b);
    EXPECT_FALSE(a == b);
    mat3 c(a);
    EXPECT_EQ(++c, a + 1);
    c = a;
    EXPECT_EQ(c++, a);
    EXPECT_EQ(c, a + 1);
    c = a;
    EXPECT_EQ(--c, a - 1);
    c = a;
    c *= b;
    EXPECT_EQ(c, a * b);
    c = a;
    c -= a;
    EXPECT_EQ(c, mat3(0)); // diagonal scalar construct
    EXPECT_TRUE(a.nearly_eq(a));
    EXPECT_FALSE(a.nearly_eq(b));

    // Products: the matrix/matrix product must agree with the row by column
    // definition, and the matrix/vector products follow it.
    mat3 by_definition;
    for(std::size_t col = 0; col < 3; ++col)
    {
        for(std::size_t row = 0; row < 3; ++row)
        {
            int sum = 0;
            for(std::size_t k = 0; k < 3; ++k)
                sum += a[k][row] * b[col][k];
            by_definition[col][row] = sum;
        }
    }
    EXPECT_EQ(a * b, by_definition);
    EXPECT_EQ(a * identity, a);
    EXPECT_EQ(identity * a, a);
    // a * v uses the rows of a, v * a uses its columns.
    EXPECT_EQ((a * tvec<3, int>(1, 2, 3)), (tvec<3, int>(16, 22, 11)));
    EXPECT_EQ((tvec<3, int>(1, 2, 3) * a), (tvec<3, int>(14, 14, 17)));
    EXPECT_EQ(a / 2, mat3(0, 1, 1, 0, 0, 2, 2, 3, 0));
    // Scalar on the left divides element wise; skip the zero entries (a[1][0]
    // and a[2][2] are zero and integer division by zero would trap).
    mat3 nz(1, 2, 3, 1, 1, 4, 5, 6, 7);
    EXPECT_EQ(100 / nz, mat3(100, 50, 33, 100, 100, 25, 20, 16, 14));

    // transpose
    mat3 t = transpose(a);
    EXPECT_EQ(t(0, 1), a(1, 0));
    EXPECT_EQ(t(2, 0), a(0, 2));
    EXPECT_EQ(transpose(t), a);
    EXPECT_EQ(determinant(t), determinant(a));

    // inverse() needs a fractional scalar type; the entries of this example are
    // plain integers, so float and fixed point stay exact.
    tmat<3, 3, float> fa(1.f, 2.f, 3.f, 0.f, 1.f, 4.f, 5.f, 6.f, 0.f);
    EXPECT_FLOAT_EQ(determinant(fa), 1.f);
    tmat<3, 3, float> fb = inverse(fa);
    EXPECT_FLOAT_EQ(fb[0][0], -24.f);
    EXPECT_FLOAT_EQ(fb[0][1], 18.f);
    EXPECT_FLOAT_EQ(fb[0][2], 5.f);
    EXPECT_FLOAT_EQ(fb[1][0], 20.f);
    EXPECT_FLOAT_EQ(fb[1][1], -15.f);
    EXPECT_FLOAT_EQ(fb[1][2], -4.f);
    EXPECT_FLOAT_EQ(fb[2][0], -5.f);
    EXPECT_FLOAT_EQ(fb[2][1], 4.f);
    EXPECT_FLOAT_EQ(fb[2][2], 1.f);
    // Row i of the inverse is the cross product of the other two columns.
    EXPECT_EQ((tvec<3, float>(fb[0][0], fb[1][0], fb[2][0])), fa[1].cross(fa[2]));
    tmat<3, 3, float> fIdentity(1.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 1.f);
    EXPECT_EQ(fa * fb, fIdentity);
    EXPECT_EQ(fb * fa, fIdentity);
    EXPECT_EQ(fa / fa, fIdentity);

    tmat<3, 3, fixed32> f(1_f32, 2_f32, 3_f32, 0_f32, 1_f32, 4_f32, 5_f32, 6_f32, 0_f32);
    EXPECT_EQ(determinant(f), 1_f32);
    EXPECT_EQ(inverse(f)[0][0], -24_f32);
    EXPECT_EQ(inverse(f)[1][1], -15_f32);
    EXPECT_EQ(transpose(f)(0, 2), f(2, 0));
    EXPECT_EQ(f * inverse(f), (tmat<3, 3, fixed32>(1_f32, 0_f32, 0_f32, 0_f32, 1_f32, 0_f32, 0_f32, 0_f32, 1_f32)));

    // A 2x2 matrix is embedded into the top left corner, the remaining diagonal
    // element is 1 and everything else is 0.
    mat2<int> m22(1, 2, 3, 4);
    EXPECT_EQ(mat3(m22), mat3(1, 2, 0, 3, 4, 0, 0, 0, 1));
    EXPECT_EQ((tmat<3, 3, float>(m22)), (tmat<3, 3, float>(1.f, 2.f, 0.f, 3.f, 4.f, 0.f, 0.f, 0.f, 1.f)));
    // and the reverse conversion takes the top left corner back.
    EXPECT_EQ(mat2<int>(mat3(m22)), m22);
}

// ==================== 4x4 ====================
TEST(Mat, FourByFour)
{
    using mat4 = tmat<4, 4, float>;

    // Column major: columns (4, 7, 2, 6), (0, 1, 4, 3), (5, 6, 0, 1), (2, 1, 3, 8).
    mat4 a(tvec<4, float>(4, 7, 2, 6), tvec<4, float>(0, 1, 4, 3), tvec<4, float>(5, 6, 0, 1), tvec<4, float>(2, 1, 3, 8));
    mat4 identity(1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f);

    static_assert(mat4::size() == 4);
    static_assert(mat4::rows() == 4);
    static_assert(mat4::cols() == 4);
    static_assert(sizeof(mat4) == 16 * sizeof(float));
    static_assert(std::is_trivially_copyable_v<mat4>);

    // Construction and access: 16 scalars are column major, and m[c][r] is the
    // same element as m(r, c).
    mat4 byScalars(1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 9.f, 10.f, 11.f, 12.f, 13.f, 14.f, 15.f, 16.f);
    EXPECT_FLOAT_EQ(byScalars(0, 0), 1.f);
    EXPECT_FLOAT_EQ(byScalars(3, 0), 4.f);
    EXPECT_FLOAT_EQ(byScalars(0, 3), 13.f);
    EXPECT_FLOAT_EQ(byScalars[2][3], 12.f);
    EXPECT_EQ(a[3], (tvec<4, float>(2, 1, 3, 8)));
    EXPECT_EQ(a(2, 1), a[1][2]);
    mat4 diagonal(2.f);
    EXPECT_FLOAT_EQ(diagonal(0, 0), 2.f);
    EXPECT_FLOAT_EQ(diagonal(1, 1), 2.f);
    EXPECT_FLOAT_EQ(diagonal(0, 1), 0.f);
    EXPECT_FLOAT_EQ(diagonal(3, 2), 0.f);
#ifdef EIRIN_HAS_CXX_FEATURE_MULTIDIM_SUBSCRIPT
    EXPECT_FLOAT_EQ((a[1, 2]), a[2][1]);
#endif

    // Arithmetic, comparison and increments.
    mat4 sum = a + identity;
    EXPECT_FLOAT_EQ(sum(0, 0), a(0, 0) + 1.f);
    EXPECT_FLOAT_EQ(sum(1, 1), a(1, 1) + 1.f);
    EXPECT_FLOAT_EQ(sum(0, 1), a(0, 1)); // the identity only touches the diagonal
    EXPECT_EQ(a - a, mat4(0.f));
    EXPECT_EQ(-(-a), a);
    // Note: the scalar type has to match the element type, `a * 2` would deduce
    // conflicting types for the element type (float and int).
    EXPECT_EQ(a * 2.f, a + a);
    EXPECT_EQ(2.f * a, a + a);
    EXPECT_EQ(a / 2.f, a * 0.5f);
    EXPECT_TRUE(a == a);
    EXPECT_FALSE(a == identity);
    EXPECT_TRUE(a != identity);
    mat4 c(a);
    EXPECT_EQ(++c, a + 1.f);
    c = a;
    EXPECT_EQ(c--, a);
    EXPECT_EQ(c, a - 1.f);
    c = a;
    c *= 2.f;
    EXPECT_EQ(c, a + a);
    EXPECT_TRUE(a.nearly_eq(a));
    EXPECT_FALSE(a.nearly_eq(identity));

    // Products.
    mat4 b(tvec<4, float>(1, 0, 2, 1), tvec<4, float>(3, 1, 0, 2), tvec<4, float>(0, 2, 1, 0), tvec<4, float>(4, 1, 1, 3));
    mat4 byDefinition;
    for(std::size_t col = 0; col < 4; ++col)
    {
        for(std::size_t row = 0; row < 4; ++row)
        {
            float sum = 0.f;
            for(std::size_t k = 0; k < 4; ++k)
                sum += a[k][row] * b[col][k];
            byDefinition[col][row] = sum;
        }
    }
    EXPECT_EQ(a * b, byDefinition);
    EXPECT_EQ(a * identity, a);
    EXPECT_EQ(a * b * identity, byDefinition);

    // transpose
    mat4 t = transpose(a);
    for(std::size_t col = 0; col < 4; ++col)
    {
        for(std::size_t row = 0; row < 4; ++row)
            EXPECT_FLOAT_EQ(t[col][row], a[row][col]);
    }
    EXPECT_EQ(transpose(t), a);
    EXPECT_EQ(determinant(t), determinant(a));
    EXPECT_NEAR(determinant(a), 341.f, 1e-3f);

    // inverse
    mat4 inv = inverse(a);
    mat4 product = a * inv;
    for(std::size_t col = 0; col < 4; ++col)
    {
        for(std::size_t row = 0; row < 4; ++row)
            EXPECT_NEAR(product[col][row], col == row ? 1.f : 0.f, 1e-5);
    }
    EXPECT_NEAR(determinant(inv), 1.f / 341.f, 1e-7f);

    // a 3x3 or 2x2 matrix is embedded into the top left corner, the remaining
    // diagonal elements are 1 and everything else is 0.
    tmat<3, 3, float> m33(1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 9.f);
    mat4 from33(m33);
    EXPECT_FLOAT_EQ(from33[2][2], 9.f);
    EXPECT_FLOAT_EQ(from33[0][3], 0.f);
    EXPECT_FLOAT_EQ(from33[3][3], 1.f);
    EXPECT_FLOAT_EQ(from33[3][0], 0.f);
    tmat<2, 2, float> m22(1.f, 2.f, 3.f, 4.f);
    mat4 from22(m22);
    EXPECT_FLOAT_EQ(from22[1][1], 4.f);
    EXPECT_FLOAT_EQ(from22[2][2], 1.f);
    EXPECT_FLOAT_EQ(from22[3][3], 1.f);
    EXPECT_FLOAT_EQ(from22[2][0], 0.f);

    // Fixed point: same kernels, only accurate to the fixed point precision.
    tmat<4, 4, fixed32> f(4_f32, 7_f32, 2_f32, 6_f32, 0_f32, 1_f32, 4_f32, 3_f32, 5_f32, 6_f32, 0_f32, 1_f32, 2_f32, 1_f32, 3_f32, 8_f32);
    tmat<4, 4, fixed32> fIdentity(1_f32, 0_f32, 0_f32, 0_f32, 0_f32, 1_f32, 0_f32, 0_f32, 0_f32, 0_f32, 1_f32, 0_f32, 0_f32, 0_f32, 0_f32, 1_f32);
    EXPECT_EQ(determinant(f), 341_f32);
    tmat<4, 4, fixed32> fProduct = f * inverse(f);
    for(std::size_t col = 0; col < 4; ++col)
    {
        for(std::size_t row = 0; row < 4; ++row)
            EXPECT_LT(abs(fProduct[col][row] - fIdentity[col][row]), 0.01_f32);
    }
    EXPECT_EQ(transpose(f)(1, 2), f(2, 1));
}

// ==================== 2x3 (2 columns, 3 rows) ====================
TEST(Mat, TwoByThree)
{
    using mat23 = tmat<2, 3, int>; // 2 columns, 3 rows
    using mat32 = tmat<3, 2, int>;
    mat23 a(tvec<3, int>(1, 2, 3), tvec<3, int>(4, 5, 6));

    static_assert(mat23::cols() == 2);
    static_assert(mat23::rows() == 3);
    static_assert(mat23::size() == 2); // the operator[] domain is the column count
    static_assert(sizeof(mat23) == 6 * sizeof(int));
    static_assert(std::is_same_v<mat23::col_type, tvec<3, int>>);
    static_assert(std::is_same_v<mat23::row_type, tvec<2, int>>);
    static_assert(std::is_same_v<mat23::transpose_type, mat32>);
    static_assert(std::is_same_v<mat2x3<int>, mat23>);
    static_assert(std::is_trivially_copyable_v<mat23>);

    // Element access: m[c][r] is the same element as m(r, c).
    EXPECT_EQ(a(0, 0), 1);
    EXPECT_EQ(a(1, 0), 2);
    EXPECT_EQ(a(2, 0), 3);
    EXPECT_EQ(a(0, 1), 4);
    EXPECT_EQ(a(1, 1), 5);
    EXPECT_EQ(a(2, 1), 6);
    EXPECT_EQ(a[1][2], a(2, 1));
    a(0, 0) = 10;
    EXPECT_EQ(a[0][0], 10);
    a[0][0] = 1;
    EXPECT_EQ(a.to_array(), (std::array<int, 6>{1, 2, 3, 4, 5, 6}));
    EXPECT_EQ(a.data()[5], 6);
    EXPECT_EQ(a.data() + 3, a[1].data()); // the columns are contiguous

    // 6 scalars are column major; mixed component types convert.
    EXPECT_EQ(mat23(1, 2, 3, 4, 5, 6), a);
    EXPECT_EQ(mat23(1.0, 2.0, 3.0, 4.0, 5.0, 6.0), a);
    EXPECT_EQ(mat23(tvec<3, float>(1, 2, 3), tvec<3, double>(4, 5, 6)), a);
    // A scalar sets the diagonal, a smaller matrix is embedded top left.
    mat23 diagonal(2);
    EXPECT_EQ(diagonal(0, 0), 2);
    EXPECT_EQ(diagonal(1, 1), 2);
    EXPECT_EQ(diagonal(0, 1), 0);
    EXPECT_EQ(diagonal(2, 0), 0);
    EXPECT_EQ(diagonal(2, 1), 0);
    mat2<int> m22(1, 2, 3, 4);
    EXPECT_EQ(mat23(m22), mat23(1, 2, 0, 3, 4, 0));
    mat3<int> m33(1, 2, 3, 4, 5, 6, 7, 8, 9);
    EXPECT_EQ(mat23(m33), mat23(1, 2, 3, 4, 5, 6));
    tmat<4, 4, int> m44(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
    EXPECT_EQ(mat23(m44), mat23(1, 2, 3, 5, 6, 7));

    // Comparison, compound assignment and increment.
    EXPECT_TRUE(a == a);
    EXPECT_TRUE(a != mat23(0));
    EXPECT_FALSE(a == mat23(0));
    mat23 c(a);
    c += a;
    EXPECT_EQ(c, a + a);
    c = a;
    c -= a;
    EXPECT_EQ(c, mat23(0));
    c = a;
    c *= 2;
    EXPECT_EQ(c, a + a);
    c = a;
    EXPECT_EQ(++c, a + 1);
    c = a;
    EXPECT_EQ(c--, a);
    EXPECT_EQ(c, a - 1);
    EXPECT_EQ(a * 2, a + a);
    EXPECT_EQ(a / 2, mat23(0, 1, 1, 2, 2, 3));
    EXPECT_TRUE(a.nearly_eq(a));
    EXPECT_FALSE(a.nearly_eq(mat23(0)));

    // Products: (2x3) * (2x2) = 2x3 and (2x3) * (3x2) = 3x3.
    mat2<int> b(1, 2, 3, 4);
    EXPECT_EQ(a * b, mat_product_reference(a, b));
    mat32 bt(tvec<2, int>(1, 2), tvec<2, int>(3, 4), tvec<2, int>(5, 6));
    EXPECT_EQ(a * bt, mat_product_reference(a, bt));
    EXPECT_EQ((a * tvec<2, int>(1, 2)), (tvec<3, int>(1 * 1 + 4 * 2, 2 * 1 + 5 * 2, 3 * 1 + 6 * 2)));
    EXPECT_EQ((tvec<3, int>(1, 2, 3) * a), (tvec<2, int>(1 * 1 + 2 * 2 + 3 * 3, 1 * 4 + 2 * 5 + 3 * 6)));
    // (3x3) * (2x3) = 2x3: the columns of the result are the left hand matrix
    // applied to the columns of the right hand side.
    EXPECT_EQ(m33 * a, mat_product_reference(m33, a));
    EXPECT_EQ(m33 * a, mat23(tvec<3, int>(30, 36, 42), tvec<3, int>(66, 81, 96)));

    // transpose: (2x3) -> (3x2); the column j of the result is the row j of a.
    mat32 t = transpose(a);
    EXPECT_EQ(t, mat32(tvec<2, int>(1, 4), tvec<2, int>(2, 5), tvec<2, int>(3, 6)));
    EXPECT_EQ(transpose(t), a);
    EXPECT_EQ(transpose(mat23(0)), mat32(0));
}

// ==================== 3x2 (3 columns, 2 rows) ====================
TEST(Mat, ThreeByTwo)
{
    using mat32 = tmat<3, 2, int>; // 3 columns, 2 rows
    using mat23 = tmat<2, 3, int>;
    mat32 a(tvec<2, int>(1, 2), tvec<2, int>(3, 4), tvec<2, int>(5, 6));

    static_assert(mat32::cols() == 3);
    static_assert(mat32::rows() == 2);
    static_assert(mat32::size() == 3);
    static_assert(sizeof(mat32) == 6 * sizeof(int));
    static_assert(std::is_same_v<mat32::col_type, tvec<2, int>>);
    static_assert(std::is_same_v<mat32::row_type, tvec<3, int>>);
    static_assert(std::is_same_v<mat32::transpose_type, mat23>);
    static_assert(std::is_same_v<mat3x2<int>, mat32>);
    static_assert(std::is_trivially_copyable_v<mat32>);

    EXPECT_EQ(a(0, 0), 1);
    EXPECT_EQ(a(1, 0), 2);
    EXPECT_EQ(a(0, 1), 3);
    EXPECT_EQ(a(1, 1), 4);
    EXPECT_EQ(a(0, 2), 5);
    EXPECT_EQ(a(1, 2), 6);
    EXPECT_EQ(a[2][1], a(1, 2));
    a[2][1] = 60;
    EXPECT_EQ(a(1, 2), 60);
    a(1, 2) = 6;
    EXPECT_EQ(a.to_array(), (std::array<int, 6>{1, 2, 3, 4, 5, 6}));
    EXPECT_EQ(a.data()[5], 6);
    EXPECT_EQ(a.data() + 2, a[1].data());

    EXPECT_EQ(mat32(1, 2, 3, 4, 5, 6), a);
    EXPECT_EQ(mat32(1.0, 2.0, 3.0, 4.0, 5.0, 6.0), a);
    EXPECT_EQ(mat32(tvec<2, float>(1, 2), tvec<2, double>(3, 4), tvec<2, int>(5, 6)), a);
    mat32 diagonal(2);
    EXPECT_EQ(diagonal(0, 0), 2);
    EXPECT_EQ(diagonal(1, 1), 2);
    EXPECT_EQ(diagonal(0, 1), 0);
    EXPECT_EQ(diagonal(1, 0), 0);
    EXPECT_EQ(diagonal(0, 2), 0); // the third column is zero
    EXPECT_EQ(diagonal(1, 2), 0);
    mat2<int> m22(1, 2, 3, 4);
    EXPECT_EQ(mat32(m22), mat32(1, 2, 3, 4, 0, 0)); // the extra column is zero
    mat3<int> m33(1, 2, 3, 4, 5, 6, 7, 8, 9);
    EXPECT_EQ(mat32(m33), mat32(tvec<2, int>(1, 2), tvec<2, int>(4, 5), tvec<2, int>(7, 8)));
    tmat<4, 4, int> m44(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
    EXPECT_EQ(mat32(m44), mat32(tvec<2, int>(1, 2), tvec<2, int>(5, 6), tvec<2, int>(9, 10)));

    EXPECT_TRUE(a == a);
    EXPECT_TRUE(a != mat32(0));
    mat32 c(a);
    c -= a;
    EXPECT_EQ(c, mat32(0));
    c = a;
    c *= 3;
    EXPECT_EQ(c, a + a + a);
    c = a;
    EXPECT_EQ(c++, a);
    EXPECT_EQ(c, a + 1);
    c = a;
    EXPECT_EQ(--c, a - 1);
    EXPECT_EQ(a / 3, mat32(0, 0, 1, 1, 1, 2));
    EXPECT_TRUE(a.nearly_eq(a));
    EXPECT_FALSE(a.nearly_eq(mat32(0)));

    // Products: (3x2) * (3x3) = 3x2 and (3x2) * (2x3) = 2x2.
    mat3<int> id(1, 0, 0, 0, 1, 0, 0, 0, 1);
    EXPECT_EQ(a * id, a);
    EXPECT_EQ(a * id, mat_product_reference(a, id));
    mat23 b(tvec<3, int>(1, 2, 3), tvec<3, int>(4, 5, 6));
    EXPECT_EQ(a * b, mat_product_reference(a, b));
    EXPECT_EQ((a * tvec<3, int>(1, 2, 3)), (tvec<2, int>(1 * 1 + 3 * 2 + 5 * 3, 2 * 1 + 4 * 2 + 6 * 3)));
    EXPECT_EQ((tvec<2, int>(1, 2) * a), (tvec<3, int>(1 * 1 + 2 * 2, 1 * 3 + 2 * 4, 1 * 5 + 2 * 6)));
    // (2x2) * (3x2) = 3x2
    EXPECT_EQ(m22 * a, mat_product_reference(m22, a));
    EXPECT_EQ(m22 * a, mat32(tvec<2, int>(7, 10), tvec<2, int>(15, 22), tvec<2, int>(23, 34)));

    mat23 t = transpose(a);
    EXPECT_EQ(t, mat23(tvec<3, int>(1, 3, 5), tvec<3, int>(2, 4, 6)));
    EXPECT_EQ(transpose(t), a);
}

// ==================== 2x4 (2 columns, 4 rows) ====================
TEST(Mat, TwoByFour)
{
    using mat24 = tmat<2, 4, int>; // 2 columns, 4 rows
    using mat42 = tmat<4, 2, int>;
    mat24 a(tvec<4, int>(1, 2, 3, 4), tvec<4, int>(5, 6, 7, 8));

    static_assert(mat24::cols() == 2);
    static_assert(mat24::rows() == 4);
    static_assert(mat24::size() == 2); // the operator[] domain is the column count
    static_assert(sizeof(mat24) == 8 * sizeof(int));
    static_assert(std::is_same_v<mat24::col_type, tvec<4, int>>);
    static_assert(std::is_same_v<mat24::row_type, tvec<2, int>>);
    static_assert(std::is_same_v<mat24::transpose_type, mat42>);
    static_assert(std::is_same_v<mat2x4<int>, mat24>);
    static_assert(std::is_trivially_copyable_v<mat24>);

    // Element access: m[c][r] is the same element as m(r, c).
    EXPECT_EQ(a(0, 0), 1);
    EXPECT_EQ(a(1, 0), 2);
    EXPECT_EQ(a(2, 0), 3);
    EXPECT_EQ(a(3, 0), 4);
    EXPECT_EQ(a(0, 1), 5);
    EXPECT_EQ(a(1, 1), 6);
    EXPECT_EQ(a(2, 1), 7);
    EXPECT_EQ(a(3, 1), 8);
    EXPECT_EQ(a[1][3], a(3, 1));
    a(0, 0) = 10;
    EXPECT_EQ(a[0][0], 10);
    a[0][0] = 1;
    EXPECT_EQ(a.to_array(), (std::array<int, 8>{1, 2, 3, 4, 5, 6, 7, 8}));
    EXPECT_EQ(a.data()[7], 8);
    EXPECT_EQ(a.data() + 4, a[1].data()); // the columns are contiguous

    // 8 scalars are column major; mixed component types convert.
    EXPECT_EQ(mat24(1, 2, 3, 4, 5, 6, 7, 8), a);
    EXPECT_EQ(mat24(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0), a);
    EXPECT_EQ(mat24(tvec<4, float>(1, 2, 3, 4), tvec<4, double>(5, 6, 7, 8)), a);
    // A scalar sets the diagonal, a smaller matrix is embedded top left.
    mat24 diagonal(2);
    EXPECT_EQ(diagonal(0, 0), 2);
    EXPECT_EQ(diagonal(1, 1), 2);
    EXPECT_EQ(diagonal(2, 0), 0);
    EXPECT_EQ(diagonal(3, 0), 0);
    EXPECT_EQ(diagonal(0, 1), 0);
    EXPECT_EQ(diagonal(1, 0), 0);
    mat2<int> m22(1, 2, 3, 4);
    EXPECT_EQ(mat24(m22), mat24(1, 2, 0, 0, 3, 4, 0, 0));
    mat3<int> m33(1, 2, 3, 4, 5, 6, 7, 8, 9);
    EXPECT_EQ(mat24(m33), mat24(1, 2, 3, 0, 4, 5, 6, 0));
    tmat<4, 4, int> m44(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
    EXPECT_EQ(mat24(m44), a);

    // Comparison, compound assignment, scalar arithmetic and increment.
    EXPECT_TRUE(a == a);
    EXPECT_TRUE(a != mat24(0));
    EXPECT_FALSE(a == mat24(0));
    mat24 c(a);
    c += a;
    EXPECT_EQ(c, a + a);
    c = a;
    c -= a;
    EXPECT_EQ(c, mat24(0));
    c = a;
    c *= 2;
    EXPECT_EQ(c, a + a);
    c = a;
    c /= 2;
    EXPECT_EQ(c, mat24(0, 1, 1, 2, 2, 3, 3, 4));
    c = a;
    c += 1;
    EXPECT_EQ(c, a + 1);
    c = a;
    c -= 1;
    EXPECT_EQ(c, a - 1);
    c = a;
    EXPECT_EQ(++c, a + 1);
    c = a;
    EXPECT_EQ(c++, a);
    EXPECT_EQ(c, a + 1);
    c = a;
    EXPECT_EQ(--c, a - 1);
    c = a;
    EXPECT_EQ(c--, a);
    EXPECT_EQ(c, a - 1);
    EXPECT_EQ(a + 1, mat24(2, 3, 4, 5, 6, 7, 8, 9));
    EXPECT_EQ(1 + a, a + 1);
    EXPECT_EQ(a - 1, mat24(0, 1, 2, 3, 4, 5, 6, 7));
    EXPECT_EQ(10 - a, mat24(9, 8, 7, 6, 5, 4, 3, 2));
    EXPECT_EQ(a * 2, a + a);
    EXPECT_EQ(2 * a, a + a);
    EXPECT_EQ(a / 2, mat24(0, 1, 1, 2, 2, 3, 3, 4));
    EXPECT_EQ(100 / a, mat24(100, 50, 33, 25, 20, 16, 14, 12));
    EXPECT_TRUE(a.nearly_eq(a));
    EXPECT_FALSE(a.nearly_eq(mat24(0)));

    // Products: (2x4) * (2x2) = 2x4 and (2x4) * (4x2) = 4x4.
    mat2<int> b(1, 2, 3, 4);
    EXPECT_EQ(a * b, mat_product_reference(a, b));
    mat42 bt(tvec<2, int>(1, 2), tvec<2, int>(3, 4), tvec<2, int>(5, 6), tvec<2, int>(7, 8));
    EXPECT_EQ(a * bt, mat_product_reference(a, bt));
    EXPECT_EQ((a * tvec<2, int>(1, 2)), (tvec<4, int>(11, 14, 17, 20)));
    EXPECT_EQ((tvec<4, int>(1, 2, 3, 4) * a), (tvec<2, int>(30, 70)));

    // transpose: (2x4) -> (4x2); the column j of the result is the row j of a.
    mat42 t = transpose(a);
    EXPECT_EQ(t, mat42(tvec<2, int>(1, 5), tvec<2, int>(2, 6), tvec<2, int>(3, 7), tvec<2, int>(4, 8)));
    EXPECT_EQ(transpose(t), a);
    EXPECT_EQ(transpose(mat24(0)), mat42(0));

    // Fixed point uses the same kernels and stays exact for these values.
    mat2x4<fixed32> f(1_f32, 2_f32, 3_f32, 4_f32, 5_f32, 6_f32, 7_f32, 8_f32);
    EXPECT_EQ(f + 1_f32, mat2x4<fixed32>(2_f32, 3_f32, 4_f32, 5_f32, 6_f32, 7_f32, 8_f32, 9_f32));
    EXPECT_EQ(f * 2_f32, f + f);
    EXPECT_EQ(f * vec2<fixed32>(1_f32, 2_f32), vec4<fixed32>(11_f32, 14_f32, 17_f32, 20_f32));
    EXPECT_EQ(vec4<fixed32>(1_f32, 2_f32, 3_f32, 4_f32) * f, vec2<fixed32>(30_f32, 70_f32));
    EXPECT_EQ(transpose(f), (tmat<4, 2, fixed32>(1_f32, 5_f32, 2_f32, 6_f32, 3_f32, 7_f32, 4_f32, 8_f32)));
}

// ==================== 3x4 (3 columns, 4 rows) ====================
TEST(Mat, ThreeByFour)
{
    using mat34 = tmat<3, 4, int>; // 3 columns, 4 rows
    using mat43 = tmat<4, 3, int>;
    mat34 a(tvec<4, int>(1, 2, 3, 4), tvec<4, int>(5, 6, 7, 8), tvec<4, int>(9, 10, 11, 12));

    static_assert(mat34::cols() == 3);
    static_assert(mat34::rows() == 4);
    static_assert(mat34::size() == 3);
    static_assert(sizeof(mat34) == 12 * sizeof(int));
    static_assert(std::is_same_v<mat34::col_type, tvec<4, int>>);
    static_assert(std::is_same_v<mat34::row_type, tvec<3, int>>);
    static_assert(std::is_same_v<mat34::transpose_type, mat43>);
    static_assert(std::is_same_v<mat3x4<int>, mat34>);
    static_assert(std::is_trivially_copyable_v<mat34>);

    EXPECT_EQ(a(0, 0), 1);
    EXPECT_EQ(a(1, 0), 2);
    EXPECT_EQ(a(2, 0), 3);
    EXPECT_EQ(a(3, 0), 4);
    EXPECT_EQ(a(0, 1), 5);
    EXPECT_EQ(a(1, 1), 6);
    EXPECT_EQ(a(2, 1), 7);
    EXPECT_EQ(a(3, 1), 8);
    EXPECT_EQ(a(0, 2), 9);
    EXPECT_EQ(a(1, 2), 10);
    EXPECT_EQ(a(2, 2), 11);
    EXPECT_EQ(a(3, 2), 12);
    EXPECT_EQ(a[2][3], a(3, 2));
    a(3, 2) = 120;
    EXPECT_EQ(a(3, 2), 120);
    EXPECT_EQ(a[2][3], 120);
    a(3, 2) = 12;
    EXPECT_EQ(a.to_array(), (std::array<int, 12>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}));
    EXPECT_EQ(a.data()[11], 12);
    EXPECT_EQ(a.data() + 4, a[1].data());
    EXPECT_EQ(a.data() + 8, a[2].data());

    EXPECT_EQ(mat34(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12), a);
    EXPECT_EQ(mat34(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0, 12.0), a);
    EXPECT_EQ(
        mat34(tvec<4, float>(1, 2, 3, 4), tvec<4, double>(5, 6, 7, 8), tvec<4, int>(9, 10, 11, 12)),
        a
    );
    mat34 diagonal(2);
    EXPECT_EQ(diagonal(0, 0), 2);
    EXPECT_EQ(diagonal(1, 1), 2);
    EXPECT_EQ(diagonal(2, 2), 2);
    EXPECT_EQ(diagonal(3, 0), 0);
    EXPECT_EQ(diagonal(3, 1), 0);
    EXPECT_EQ(diagonal(3, 2), 0);
    EXPECT_EQ(diagonal(0, 1), 0);
    EXPECT_EQ(diagonal(0, 2), 0);
    mat2<int> m22(1, 2, 3, 4);
    EXPECT_EQ(mat34(m22), mat34(1, 2, 0, 0, 3, 4, 0, 0, 0, 0, 1, 0));
    mat3<int> m33(1, 2, 3, 4, 5, 6, 7, 8, 9);
    EXPECT_EQ(mat34(m33), mat34(1, 2, 3, 0, 4, 5, 6, 0, 7, 8, 9, 0));
    tmat<4, 4, int> m44(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
    EXPECT_EQ(mat34(m44), a);

    EXPECT_TRUE(a == a);
    EXPECT_TRUE(a != mat34(0));
    EXPECT_FALSE(a == mat34(0));
    mat34 c(a);
    c += a;
    EXPECT_EQ(c, a + a);
    c = a;
    c -= a;
    EXPECT_EQ(c, mat34(0));
    c = a;
    c *= 2;
    EXPECT_EQ(c, a + a);
    c = a;
    c /= 2;
    EXPECT_EQ(c, mat34(0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6));
    c = a;
    c += 1;
    EXPECT_EQ(c, a + 1);
    c = a;
    c -= 1;
    EXPECT_EQ(c, a - 1);
    c = a;
    EXPECT_EQ(++c, a + 1);
    c = a;
    EXPECT_EQ(c++, a);
    EXPECT_EQ(c, a + 1);
    c = a;
    EXPECT_EQ(--c, a - 1);
    c = a;
    EXPECT_EQ(c--, a);
    EXPECT_EQ(c, a - 1);
    EXPECT_EQ(a + 1, mat34(2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13));
    EXPECT_EQ(1 + a, a + 1);
    EXPECT_EQ(a - 1, mat34(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11));
    EXPECT_EQ(20 - a, mat34(19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8));
    EXPECT_EQ(a * 2, a + a);
    EXPECT_EQ(2 * a, a + a);
    EXPECT_EQ(a / 2, mat34(0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6));
    EXPECT_EQ(100 / a, mat34(100, 50, 33, 25, 20, 16, 14, 12, 11, 10, 9, 8));
    EXPECT_TRUE(a.nearly_eq(a));
    EXPECT_FALSE(a.nearly_eq(mat34(0)));

    // Products: (3x4) * (3x3) = 3x4 and (3x4) * (4x3) = 4x4.
    mat3<int> b(1, 0, 0, 0, 1, 0, 0, 0, 1);
    EXPECT_EQ(a * b, a);
    mat43 bt(tvec<3, int>(1, 2, 3), tvec<3, int>(4, 5, 6), tvec<3, int>(7, 8, 9), tvec<3, int>(10, 11, 12));
    EXPECT_EQ(a * bt, mat_product_reference(a, bt));
    EXPECT_EQ((a * tvec<3, int>(1, 2, 3)), (tvec<4, int>(38, 44, 50, 56)));
    EXPECT_EQ((tvec<4, int>(1, 2, 3, 4) * a), (tvec<3, int>(30, 70, 110)));

    mat43 t = transpose(a);
    EXPECT_EQ(
        t,
        mat43(
            tvec<3, int>(1, 5, 9), tvec<3, int>(2, 6, 10), tvec<3, int>(3, 7, 11), tvec<3, int>(4, 8, 12)
        )
    );
    EXPECT_EQ(transpose(t), a);
    EXPECT_EQ(transpose(mat34(0)), mat43(0));

    mat3x4<fixed32> f(1_f32, 2_f32, 3_f32, 4_f32, 5_f32, 6_f32, 7_f32, 8_f32, 9_f32, 10_f32, 11_f32, 12_f32);
    EXPECT_EQ(f * 2_f32, f + f);
    EXPECT_EQ(f * vec3<fixed32>(1_f32, 2_f32, 3_f32), vec4<fixed32>(38_f32, 44_f32, 50_f32, 56_f32));
    EXPECT_EQ(vec4<fixed32>(1_f32, 2_f32, 3_f32, 4_f32) * f, vec3<fixed32>(30_f32, 70_f32, 110_f32));
    EXPECT_EQ(transpose(f), (tmat<4, 3, fixed32>(1_f32, 5_f32, 9_f32, 2_f32, 6_f32, 10_f32, 3_f32, 7_f32, 11_f32, 4_f32, 8_f32, 12_f32)));
}

// ==================== 4x2 (4 columns, 2 rows) ====================
TEST(Mat, FourByTwo)
{
    using mat42 = tmat<4, 2, int>; // 4 columns, 2 rows
    using mat24 = tmat<2, 4, int>;
    mat42 a(tvec<2, int>(1, 2), tvec<2, int>(3, 4), tvec<2, int>(5, 6), tvec<2, int>(7, 8));

    static_assert(mat42::cols() == 4);
    static_assert(mat42::rows() == 2);
    static_assert(mat42::size() == 4);
    static_assert(sizeof(mat42) == 8 * sizeof(int));
    static_assert(std::is_same_v<mat42::col_type, tvec<2, int>>);
    static_assert(std::is_same_v<mat42::row_type, tvec<4, int>>);
    static_assert(std::is_same_v<mat42::transpose_type, mat24>);
    static_assert(std::is_same_v<mat4x2<int>, mat42>);
    static_assert(std::is_trivially_copyable_v<mat42>);

    EXPECT_EQ(a(0, 0), 1);
    EXPECT_EQ(a(1, 0), 2);
    EXPECT_EQ(a(0, 1), 3);
    EXPECT_EQ(a(1, 1), 4);
    EXPECT_EQ(a(0, 2), 5);
    EXPECT_EQ(a(1, 2), 6);
    EXPECT_EQ(a(0, 3), 7);
    EXPECT_EQ(a(1, 3), 8);
    EXPECT_EQ(a[3][1], a(1, 3));
    a[3][1] = 80;
    EXPECT_EQ(a(1, 3), 80);
    a(1, 3) = 8;
    EXPECT_EQ(a.to_array(), (std::array<int, 8>{1, 2, 3, 4, 5, 6, 7, 8}));
    EXPECT_EQ(a.data()[7], 8);
    EXPECT_EQ(a.data() + 2, a[1].data());
    EXPECT_EQ(a.data() + 6, a[3].data());

    EXPECT_EQ(mat42(1, 2, 3, 4, 5, 6, 7, 8), a);
    EXPECT_EQ(mat42(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0), a);
    EXPECT_EQ(
        mat42(tvec<2, float>(1, 2), tvec<2, double>(3, 4), tvec<2, int>(5, 6), tvec<2, int>(7, 8)),
        a
    );
    mat42 diagonal(2);
    EXPECT_EQ(diagonal(0, 0), 2);
    EXPECT_EQ(diagonal(1, 1), 2);
    EXPECT_EQ(diagonal(0, 1), 0);
    EXPECT_EQ(diagonal(1, 0), 0);
    EXPECT_EQ(diagonal(0, 2), 0);
    EXPECT_EQ(diagonal(1, 2), 0);
    EXPECT_EQ(diagonal(0, 3), 0);
    EXPECT_EQ(diagonal(1, 3), 0);
    mat2<int> m22(1, 2, 3, 4);
    EXPECT_EQ(mat42(m22), mat42(1, 2, 3, 4, 0, 0, 0, 0));
    mat3<int> m33(1, 2, 3, 4, 5, 6, 7, 8, 9);
    EXPECT_EQ(mat42(m33), mat42(1, 2, 4, 5, 7, 8, 0, 0));
    tmat<4, 4, int> m44(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
    EXPECT_EQ(mat42(m44), mat42(1, 2, 5, 6, 9, 10, 13, 14));

    EXPECT_TRUE(a == a);
    EXPECT_TRUE(a != mat42(0));
    EXPECT_FALSE(a == mat42(0));
    mat42 c(a);
    c += a;
    EXPECT_EQ(c, a + a);
    c = a;
    c -= a;
    EXPECT_EQ(c, mat42(0));
    c = a;
    c *= 2;
    EXPECT_EQ(c, a + a);
    c = a;
    c /= 2;
    EXPECT_EQ(c, mat42(0, 1, 1, 2, 2, 3, 3, 4));
    c = a;
    c += 1;
    EXPECT_EQ(c, a + 1);
    c = a;
    c -= 1;
    EXPECT_EQ(c, a - 1);
    c = a;
    EXPECT_EQ(++c, a + 1);
    c = a;
    EXPECT_EQ(c++, a);
    EXPECT_EQ(c, a + 1);
    c = a;
    EXPECT_EQ(--c, a - 1);
    c = a;
    EXPECT_EQ(c--, a);
    EXPECT_EQ(c, a - 1);
    EXPECT_EQ(a + 1, mat42(2, 3, 4, 5, 6, 7, 8, 9));
    EXPECT_EQ(1 + a, a + 1);
    EXPECT_EQ(a - 1, mat42(0, 1, 2, 3, 4, 5, 6, 7));
    EXPECT_EQ(10 - a, mat42(9, 8, 7, 6, 5, 4, 3, 2));
    EXPECT_EQ(a * 2, a + a);
    EXPECT_EQ(2 * a, a + a);
    EXPECT_EQ(a / 2, mat42(0, 1, 1, 2, 2, 3, 3, 4));
    EXPECT_EQ(100 / a, mat42(100, 50, 33, 25, 20, 16, 14, 12));
    EXPECT_TRUE(a.nearly_eq(a));
    EXPECT_FALSE(a.nearly_eq(mat42(0)));

    // Products: (4x2) * (4x4) = 4x2 and (4x2) * (2x4) = 2x2.
    mat4<int> identity(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1);
    EXPECT_EQ(a * identity, a);
    mat24 b(tvec<4, int>(1, 2, 3, 4), tvec<4, int>(5, 6, 7, 8));
    EXPECT_EQ(a * b, mat_product_reference(a, b));
    mat2<int> b22(1, 2, 3, 4);
    EXPECT_EQ(b22 * a, mat_product_reference(b22, a));
    EXPECT_EQ((a * tvec<4, int>(1, 2, 3, 4)), (tvec<2, int>(50, 60)));
    EXPECT_EQ((tvec<2, int>(1, 2) * a), (tvec<4, int>(5, 11, 17, 23)));

    mat24 t = transpose(a);
    EXPECT_EQ(t, mat24(tvec<4, int>(1, 3, 5, 7), tvec<4, int>(2, 4, 6, 8)));
    EXPECT_EQ(transpose(t), a);
    EXPECT_EQ(transpose(mat42(0)), mat24(0));

    mat4x2<fixed32> f(1_f32, 2_f32, 3_f32, 4_f32, 5_f32, 6_f32, 7_f32, 8_f32);
    EXPECT_EQ(f * vec4<fixed32>(1_f32, 2_f32, 3_f32, 4_f32), vec2<fixed32>(50_f32, 60_f32));
    EXPECT_EQ(vec2<fixed32>(1_f32, 2_f32) * f, vec4<fixed32>(5_f32, 11_f32, 17_f32, 23_f32));
    EXPECT_EQ(transpose(f), (tmat<2, 4, fixed32>(1_f32, 3_f32, 5_f32, 7_f32, 2_f32, 4_f32, 6_f32, 8_f32)));
}

// ==================== 4x3 (4 columns, 3 rows) ====================
TEST(Mat, FourByThree)
{
    using mat43 = tmat<4, 3, int>; // 4 columns, 3 rows
    using mat34 = tmat<3, 4, int>;
    mat43 a(tvec<3, int>(1, 2, 3), tvec<3, int>(4, 5, 6), tvec<3, int>(7, 8, 9), tvec<3, int>(10, 11, 12));

    static_assert(mat43::cols() == 4);
    static_assert(mat43::rows() == 3);
    static_assert(mat43::size() == 4);
    static_assert(sizeof(mat43) == 12 * sizeof(int));
    static_assert(std::is_same_v<mat43::col_type, tvec<3, int>>);
    static_assert(std::is_same_v<mat43::row_type, tvec<4, int>>);
    static_assert(std::is_same_v<mat43::transpose_type, mat34>);
    static_assert(std::is_same_v<mat4x3<int>, mat43>);
    static_assert(std::is_trivially_copyable_v<mat43>);

    EXPECT_EQ(a(0, 0), 1);
    EXPECT_EQ(a(1, 0), 2);
    EXPECT_EQ(a(2, 0), 3);
    EXPECT_EQ(a(0, 1), 4);
    EXPECT_EQ(a(1, 1), 5);
    EXPECT_EQ(a(2, 1), 6);
    EXPECT_EQ(a(0, 2), 7);
    EXPECT_EQ(a(1, 2), 8);
    EXPECT_EQ(a(2, 2), 9);
    EXPECT_EQ(a(0, 3), 10);
    EXPECT_EQ(a(1, 3), 11);
    EXPECT_EQ(a(2, 3), 12);
    EXPECT_EQ(a[3][2], a(2, 3));
    a(2, 3) = 120;
    EXPECT_EQ(a(2, 3), 120);
    EXPECT_EQ(a[3][2], 120);
    a(2, 3) = 12;
    EXPECT_EQ(a.to_array(), (std::array<int, 12>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}));
    EXPECT_EQ(a.data()[11], 12);
    EXPECT_EQ(a.data() + 3, a[1].data());
    EXPECT_EQ(a.data() + 9, a[3].data());

    EXPECT_EQ(mat43(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12), a);
    EXPECT_EQ(mat43(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0, 12.0), a);
    EXPECT_EQ(
        mat43(tvec<3, float>(1, 2, 3), tvec<3, double>(4, 5, 6), tvec<3, int>(7, 8, 9), tvec<3, int>(10, 11, 12)),
        a
    );
    mat43 diagonal(2);
    EXPECT_EQ(diagonal(0, 0), 2);
    EXPECT_EQ(diagonal(1, 1), 2);
    EXPECT_EQ(diagonal(2, 2), 2);
    EXPECT_EQ(diagonal(0, 1), 0);
    EXPECT_EQ(diagonal(1, 0), 0);
    EXPECT_EQ(diagonal(2, 0), 0);
    EXPECT_EQ(diagonal(0, 3), 0);
    EXPECT_EQ(diagonal(1, 3), 0);
    EXPECT_EQ(diagonal(2, 3), 0);
    mat2<int> m22(1, 2, 3, 4);
    EXPECT_EQ(mat43(m22), mat43(1, 2, 0, 3, 4, 0, 0, 0, 1, 0, 0, 0));
    mat3<int> m33(1, 2, 3, 4, 5, 6, 7, 8, 9);
    EXPECT_EQ(mat43(m33), mat43(1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0, 0));
    tmat<4, 4, int> m44(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
    EXPECT_EQ(mat43(m44), mat43(1, 2, 3, 5, 6, 7, 9, 10, 11, 13, 14, 15));

    EXPECT_TRUE(a == a);
    EXPECT_TRUE(a != mat43(0));
    EXPECT_FALSE(a == mat43(0));
    mat43 c(a);
    c += a;
    EXPECT_EQ(c, a + a);
    c = a;
    c -= a;
    EXPECT_EQ(c, mat43(0));
    c = a;
    c *= 2;
    EXPECT_EQ(c, a + a);
    c = a;
    c /= 2;
    EXPECT_EQ(c, mat43(0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6));
    c = a;
    c += 1;
    EXPECT_EQ(c, a + 1);
    c = a;
    c -= 1;
    EXPECT_EQ(c, a - 1);
    c = a;
    EXPECT_EQ(++c, a + 1);
    c = a;
    EXPECT_EQ(c++, a);
    EXPECT_EQ(c, a + 1);
    c = a;
    EXPECT_EQ(--c, a - 1);
    c = a;
    EXPECT_EQ(c--, a);
    EXPECT_EQ(c, a - 1);
    EXPECT_EQ(a + 1, mat43(2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13));
    EXPECT_EQ(1 + a, a + 1);
    EXPECT_EQ(a - 1, mat43(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11));
    EXPECT_EQ(20 - a, mat43(19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8));
    EXPECT_EQ(a * 2, a + a);
    EXPECT_EQ(2 * a, a + a);
    EXPECT_EQ(a / 2, mat43(0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6));
    EXPECT_EQ(100 / a, mat43(100, 50, 33, 25, 20, 16, 14, 12, 11, 10, 9, 8));
    EXPECT_TRUE(a.nearly_eq(a));
    EXPECT_FALSE(a.nearly_eq(mat43(0)));

    // Products: (4x3) * (4x4) = 4x3 and (4x3) * (3x4) = 3x3.
    mat4<int> identity(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1);
    EXPECT_EQ(a * identity, a);
    mat34 b(tvec<4, int>(1, 2, 3, 4), tvec<4, int>(5, 6, 7, 8), tvec<4, int>(9, 10, 11, 12));
    EXPECT_EQ(a * b, mat_product_reference(a, b));
    mat3<int> b33(1, 2, 3, 4, 5, 6, 7, 8, 9);
    EXPECT_EQ(b33 * a, mat_product_reference(b33, a));
    EXPECT_EQ((a * tvec<4, int>(1, 2, 3, 4)), (tvec<3, int>(70, 80, 90)));
    EXPECT_EQ((tvec<3, int>(1, 2, 3) * a), (tvec<4, int>(14, 32, 50, 68)));

    mat34 t = transpose(a);
    EXPECT_EQ(
        t,
        mat34(tvec<4, int>(1, 4, 7, 10), tvec<4, int>(2, 5, 8, 11), tvec<4, int>(3, 6, 9, 12))
    );
    EXPECT_EQ(transpose(t), a);
    EXPECT_EQ(transpose(mat43(0)), mat34(0));

    mat4x3<fixed32> f(1_f32, 2_f32, 3_f32, 4_f32, 5_f32, 6_f32, 7_f32, 8_f32, 9_f32, 10_f32, 11_f32, 12_f32);
    EXPECT_EQ(f * vec4<fixed32>(1_f32, 2_f32, 3_f32, 4_f32), vec3<fixed32>(70_f32, 80_f32, 90_f32));
    EXPECT_EQ(vec3<fixed32>(1_f32, 2_f32, 3_f32) * f, vec4<fixed32>(14_f32, 32_f32, 50_f32, 68_f32));
    EXPECT_EQ(transpose(f), (tmat<3, 4, fixed32>(1_f32, 4_f32, 7_f32, 10_f32, 2_f32, 5_f32, 8_f32, 11_f32, 3_f32, 6_f32, 9_f32, 12_f32)));
}

// ==================== Products Involving the New Shapes ====================
TEST(Mat, NewShapeProducts)
{
    using mat22 = tmat<2, 2, int>;
    using mat33 = tmat<3, 3, int>;
    using mat44 = tmat<4, 4, int>;
    using mat23 = tmat<2, 3, int>;
    using mat32 = tmat<3, 2, int>;
    using mat24 = tmat<2, 4, int>;
    using mat34 = tmat<3, 4, int>;
    using mat42 = tmat<4, 2, int>;
    using mat43 = tmat<4, 3, int>;

    mat22 m22(1, 2, 3, 4);
    mat33 m33(1, 2, 3, 4, 5, 6, 7, 8, 9);
    mat44 m44(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
    mat23 m23(1, 2, 3, 4, 5, 6);
    mat32 m32(1, 2, 3, 4, 5, 6);
    mat24 m24(1, 2, 3, 4, 5, 6, 7, 8);
    mat34 m34(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12);
    mat42 m42(1, 2, 3, 4, 5, 6, 7, 8);
    mat43 m43(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12);

    // New shape on the left hand side: 12 products.
    static_assert(std::is_same_v<decltype(m24 * m22), mat24>); // (2x4) * (2x2) = 2x4
    EXPECT_EQ(m24 * m22, mat_product_reference(m24, m22));
    static_assert(std::is_same_v<decltype(m24 * m32), mat34>); // (2x4) * (3x2) = 3x4
    EXPECT_EQ(m24 * m32, mat_product_reference(m24, m32));
    static_assert(std::is_same_v<decltype(m24 * m42), mat44>); // (2x4) * (4x2) = 4x4
    EXPECT_EQ(m24 * m42, mat_product_reference(m24, m42));

    static_assert(std::is_same_v<decltype(m34 * m33), mat34>); // (3x4) * (3x3) = 3x4
    EXPECT_EQ(m34 * m33, mat_product_reference(m34, m33));
    static_assert(std::is_same_v<decltype(m34 * m23), mat24>); // (3x4) * (2x3) = 2x4
    EXPECT_EQ(m34 * m23, mat_product_reference(m34, m23));
    static_assert(std::is_same_v<decltype(m34 * m43), mat44>); // (3x4) * (4x3) = 4x4
    EXPECT_EQ(m34 * m43, mat_product_reference(m34, m43));

    static_assert(std::is_same_v<decltype(m42 * m44), mat42>); // (4x2) * (4x4) = 4x2
    EXPECT_EQ(m42 * m44, mat_product_reference(m42, m44));
    static_assert(std::is_same_v<decltype(m42 * m24), mat22>); // (4x2) * (2x4) = 2x2
    EXPECT_EQ(m42 * m24, mat_product_reference(m42, m24));
    static_assert(std::is_same_v<decltype(m42 * m34), mat32>); // (4x2) * (3x4) = 3x2
    EXPECT_EQ(m42 * m34, mat_product_reference(m42, m34));

    static_assert(std::is_same_v<decltype(m43 * m44), mat43>); // (4x3) * (4x4) = 4x3
    EXPECT_EQ(m43 * m44, mat_product_reference(m43, m44));
    static_assert(std::is_same_v<decltype(m43 * m24), mat23>); // (4x3) * (2x4) = 2x3
    EXPECT_EQ(m43 * m24, mat_product_reference(m43, m24));
    static_assert(std::is_same_v<decltype(m43 * m34), mat33>); // (4x3) * (3x4) = 3x3
    EXPECT_EQ(m43 * m34, mat_product_reference(m43, m34));

    // Existing shape on the left hand side, new shape on the right: 6 products.
    static_assert(std::is_same_v<decltype(m22 * m42), mat42>); // (2x2) * (4x2) = 4x2
    EXPECT_EQ(m22 * m42, mat_product_reference(m22, m42));
    static_assert(std::is_same_v<decltype(m33 * m43), mat43>); // (3x3) * (4x3) = 4x3
    EXPECT_EQ(m33 * m43, mat_product_reference(m33, m43));
    static_assert(std::is_same_v<decltype(m44 * m24), mat24>); // (4x4) * (2x4) = 2x4
    EXPECT_EQ(m44 * m24, mat_product_reference(m44, m24));
    static_assert(std::is_same_v<decltype(m44 * m34), mat34>); // (4x4) * (3x4) = 3x4
    EXPECT_EQ(m44 * m34, mat_product_reference(m44, m34));
    static_assert(std::is_same_v<decltype(m23 * m42), mat43>); // (2x3) * (4x2) = 4x3
    EXPECT_EQ(m23 * m42, mat_product_reference(m23, m42));
    static_assert(std::is_same_v<decltype(m32 * m43), mat42>); // (3x2) * (4x3) = 4x2
    EXPECT_EQ(m32 * m43, mat_product_reference(m32, m43));

    // An identity matrix on either side leaves the matching rows/columns alone.
    const mat22 id2(1, 0, 0, 1);
    const mat33 id3(1, 0, 0, 0, 1, 0, 0, 0, 1);
    const mat44 id4(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1);
    EXPECT_EQ(m24 * id2, m24);
    EXPECT_EQ(m34 * id3, m34);
    EXPECT_EQ(m42 * id4, m42);
    EXPECT_EQ(m43 * id4, m43);
    EXPECT_EQ(id2 * m42, m42);
    EXPECT_EQ(id3 * m43, m43);
    EXPECT_EQ(id4 * m24, m24);
    EXPECT_EQ(id4 * m34, m34);

    // Fixed point and floating point use the same product kernels.
    mat2x4<fixed32> f24(1_f32, 2_f32, 3_f32, 4_f32, 5_f32, 6_f32, 7_f32, 8_f32);
    mat2<fixed32> f22(1_f32, 2_f32, 3_f32, 4_f32);
    EXPECT_EQ(f24 * f22, mat_product_reference(f24, f22));
    EXPECT_EQ(f24 * f22, (mat2x4<fixed32>(11_f32, 14_f32, 17_f32, 20_f32, 23_f32, 30_f32, 37_f32, 44_f32)));
    mat4x2<fixed32> f42(1_f32, 2_f32, 3_f32, 4_f32, 5_f32, 6_f32, 7_f32, 8_f32);
    EXPECT_EQ(f22 * f42, mat_product_reference(f22, f42));

    mat3x4<float> g34(1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 9.f, 10.f, 11.f, 12.f);
    mat2x3<float> g23(1.f, 2.f, 3.f, 4.f, 5.f, 6.f);
    EXPECT_TRUE(mat_nearly_eq(g34 * g23, mat_product_reference(g34, g23)));
}

// ==================== Contiguous Element View ====================
TEST(Mat, DataView)
{
    // Column major: the elements of a column are contiguous (asserted for the
    // vectors) and the columns are an array, so the whole matrix is contiguous.
    static_assert(sizeof(mat2<int>) == 4 * sizeof(int));
    static_assert(sizeof(mat3<int>) == 9 * sizeof(int));
    static_assert(sizeof(mat4<int>) == 16 * sizeof(int));
    static_assert(sizeof(mat4<float>) == 64);
    static_assert(sizeof(mat2x4<int>) == 8 * sizeof(int));
    static_assert(sizeof(mat3x4<int>) == 12 * sizeof(int));
    static_assert(sizeof(mat4x2<int>) == 8 * sizeof(int));
    static_assert(sizeof(mat4x3<int>) == 12 * sizeof(int));
    static_assert(std::is_same_v<decltype(std::declval<mat4<int>&>().data()), int*>);
    static_assert(std::is_same_v<decltype(std::declval<const mat4<int>&>().data()), const int*>);

    mat4<int> m(tvec<4, int>(4, 7, 2, 6), tvec<4, int>(0, 1, 4, 3), tvec<4, int>(5, 6, 0, 1), tvec<4, int>(2, 1, 3, 8));

    // The view starts at the first column and advances column by column.
    EXPECT_EQ(m.data(), m[0].data());
    EXPECT_EQ(m.data() + 4, m[1].data());
    EXPECT_EQ(m.data() + 8, m[2].data());
    EXPECT_EQ(m.data() + 12, m[3].data());
    EXPECT_EQ(m.data()[0], 4);
    EXPECT_EQ(m.data()[1], 7);
    EXPECT_EQ(m.data()[4], 0); // row 0 of the second column
    EXPECT_EQ(m.data()[5], 1);

    // Writing through the view writes into the matrix.
    m.data()[1] = 70;
    EXPECT_EQ(m(1, 0), 70);
    m(1, 1) = 10;
    EXPECT_EQ(m.data()[5], 10);

    const mat4<int> cm(m);
    EXPECT_EQ(cm.data()[1], 70);
    EXPECT_EQ(cm.data()[5], 10);

    // The strictly conforming copy is column major for every shape.
    EXPECT_EQ(mat2<int>(1, 2, 3, 4).to_array(), (std::array<int, 4>{1, 2, 3, 4}));
    EXPECT_EQ(mat3<int>(1, 2, 3, 0, 1, 4, 5, 6, 0).to_array(), (std::array<int, 9>{1, 2, 3, 0, 1, 4, 5, 6, 0}));
    EXPECT_EQ(mat2x4i(1, 2, 3, 4, 5, 6, 7, 8).to_array(), (std::array<int, 8>{1, 2, 3, 4, 5, 6, 7, 8}));
    EXPECT_EQ(
        mat3x4i(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12).to_array(),
        (std::array<int, 12>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12})
    );
    EXPECT_EQ(mat4x2i(1, 2, 3, 4, 5, 6, 7, 8).to_array(), (std::array<int, 8>{1, 2, 3, 4, 5, 6, 7, 8}));
    EXPECT_EQ(
        mat4x3i(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12).to_array(),
        (std::array<int, 12>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12})
    );
    auto a = m.to_array();
    EXPECT_EQ(a[0], 4);
    EXPECT_EQ(a[1], 70);
    EXPECT_EQ(a[4], 0);
    EXPECT_EQ(a[15], 8);
    EXPECT_EQ((tmat<2, 2, fixed32>(4_f32, 7_f32, 2_f32, 6_f32).to_array()[3]), 6_f32);

    // Constant expressions: the first element through the view, or any element
    // through the copy.
    constexpr mat3<int> kMat(1, 2, 3, 0, 1, 4, 5, 6, 0);
    static_assert(kMat.data()[0] == 1);
    static_assert(kMat.to_array()[2] == 3);
    static_assert(kMat.to_array()[3] == 0);
    static_assert(kMat.to_array()[8] == 0);
}

// ==================== Compile Time Constraints ====================
TEST(Mat, CompileConstraints)
{
    mat2<int> m(1, 2, 3, 4);
    mat2<int> n(5, 6, 7, 8);
    tvec<2, int> v(1, 2);

    // Matrix/scalar compound assignment is accepted, matrix/vector is not.
    EXPECT_TRUE((EIRIN_TESTING_COMPILE_ADD_ASSIGN(m, n)));
    EXPECT_TRUE((EIRIN_TESTING_COMPILE_ADD_ASSIGN(m, 1)));
    EXPECT_FALSE((EIRIN_TESTING_COMPILE_ADD_ASSIGN(m, v)));
    EXPECT_TRUE((EIRIN_TESTING_COMPILE_SUB_ASSIGN(m, n)));
    EXPECT_FALSE((EIRIN_TESTING_COMPILE_SUB_ASSIGN(m, v)));
    EXPECT_TRUE((EIRIN_TESTING_COMPILE_MUL_ASSIGN(m, n)));
    EXPECT_TRUE((EIRIN_TESTING_COMPILE_MUL_ASSIGN(m, 2)));
    EXPECT_FALSE((EIRIN_TESTING_COMPILE_MUL_ASSIGN(m, 2.5)));
    EXPECT_FALSE((EIRIN_TESTING_COMPILE_MUL_ASSIGN(m, v)));
    EXPECT_TRUE((EIRIN_TESTING_COMPILE_DIV_ASSIGN(m, 2)));
    EXPECT_FALSE((EIRIN_TESTING_COMPILE_DIV_ASSIGN(m, v)));

    // Products require the same element type, += / -= accept a converted one.
    EXPECT_FALSE((EIRIN_TESTING_COMPILE_MUL_ASSIGN(m, mat2<double>(1, 2, 3, 4))));
    EXPECT_TRUE((EIRIN_TESTING_COMPILE_ADD_ASSIGN(m, mat2<double>(1, 2, 3, 4))));

    // inverse() is only available for shapes and scalar types that support it.
    EXPECT_TRUE(eirin::testing::can_inverse_v<mat2<float>>);
    EXPECT_TRUE(eirin::testing::can_inverse_v<mat2<fixed32>>);
    EXPECT_FALSE(eirin::testing::can_inverse_v<mat2<int>>);
    EXPECT_FALSE((EIRIN_TESTING_COMPILE_DIV_ASSIGN(m, n)));
    EXPECT_TRUE(eirin::testing::can_transpose_v<mat2<int>>);
    EXPECT_TRUE(eirin::testing::can_determinant_v<mat2<int>>);

    // Product shape rules: the inner dimensions have to match, the result is
    // (columns of the right hand side) x (rows of the left hand side).
    EXPECT_TRUE((eirin::testing::can_mul_v<mat2<int>, mat2<int>>));
    EXPECT_TRUE((eirin::testing::can_mul_v<mat3<int>, mat3<int>>));
    EXPECT_TRUE((eirin::testing::can_mul_v<mat4<int>, mat4<int>>));
    EXPECT_TRUE((eirin::testing::can_mul_v<mat2x3i, mat2<int>>));    // (2x3) * (2x2) = 2x3
    EXPECT_TRUE((eirin::testing::can_mul_v<mat2x3i, mat3x2i>));      // (2x3) * (3x2) = 3x3
    EXPECT_TRUE((eirin::testing::can_mul_v<mat3x2i, mat3<int>>));    // (3x2) * (3x3) = 3x2
    EXPECT_TRUE((eirin::testing::can_mul_v<mat3x2i, mat2x3i>));      // (3x2) * (2x3) = 2x2
    EXPECT_TRUE((eirin::testing::can_mul_v<mat2<int>, mat3x2i>));    // (2x2) * (3x2) = 3x2
    EXPECT_TRUE((eirin::testing::can_mul_v<mat3<int>, mat2x3i>));    // (3x3) * (2x3) = 2x3

    EXPECT_FALSE((eirin::testing::can_mul_v<mat2<int>, mat2x3i>));   // 2 != 3
    EXPECT_FALSE((eirin::testing::can_mul_v<mat3x2i, mat2<int>>));   // 3 != 2
    EXPECT_FALSE((eirin::testing::can_mul_v<mat2x3i, mat2x3i>));     // 2 != 3
    EXPECT_FALSE((eirin::testing::can_mul_v<mat3x2i, mat3x2i>));     // 3 != 2
    EXPECT_FALSE((eirin::testing::can_mul_v<mat2x3i, mat3<int>>));   // 2 != 3

    // The new shapes follow the same rule: all 18 valid products involving at
    // least one of mat2x4/mat3x4/mat4x2/mat4x3.
    EXPECT_TRUE((eirin::testing::can_mul_v<mat2x4i, mat2<int>>));    // (2x4) * (2x2) = 2x4
    EXPECT_TRUE((eirin::testing::can_mul_v<mat2x4i, mat3x2i>));      // (2x4) * (3x2) = 3x4
    EXPECT_TRUE((eirin::testing::can_mul_v<mat2x4i, mat4x2i>));      // (2x4) * (4x2) = 4x4
    EXPECT_TRUE((eirin::testing::can_mul_v<mat3x4i, mat3<int>>));    // (3x4) * (3x3) = 3x4
    EXPECT_TRUE((eirin::testing::can_mul_v<mat3x4i, mat2x3i>));      // (3x4) * (2x3) = 2x4
    EXPECT_TRUE((eirin::testing::can_mul_v<mat3x4i, mat4x3i>));      // (3x4) * (4x3) = 4x4
    EXPECT_TRUE((eirin::testing::can_mul_v<mat4x2i, mat4<int>>));    // (4x2) * (4x4) = 4x2
    EXPECT_TRUE((eirin::testing::can_mul_v<mat4x2i, mat2x4i>));      // (4x2) * (2x4) = 2x2
    EXPECT_TRUE((eirin::testing::can_mul_v<mat4x2i, mat3x4i>));      // (4x2) * (3x4) = 3x2
    EXPECT_TRUE((eirin::testing::can_mul_v<mat4x3i, mat4<int>>));    // (4x3) * (4x4) = 4x3
    EXPECT_TRUE((eirin::testing::can_mul_v<mat4x3i, mat2x4i>));      // (4x3) * (2x4) = 2x3
    EXPECT_TRUE((eirin::testing::can_mul_v<mat4x3i, mat3x4i>));      // (4x3) * (3x4) = 3x3
    EXPECT_TRUE((eirin::testing::can_mul_v<mat2<int>, mat4x2i>));    // (2x2) * (4x2) = 4x2
    EXPECT_TRUE((eirin::testing::can_mul_v<mat3<int>, mat4x3i>));    // (3x3) * (4x3) = 4x3
    EXPECT_TRUE((eirin::testing::can_mul_v<mat4<int>, mat2x4i>));    // (4x4) * (2x4) = 2x4
    EXPECT_TRUE((eirin::testing::can_mul_v<mat4<int>, mat3x4i>));    // (4x4) * (3x4) = 3x4
    EXPECT_TRUE((eirin::testing::can_mul_v<mat2x3i, mat4x2i>));      // (2x3) * (4x2) = 4x3
    EXPECT_TRUE((eirin::testing::can_mul_v<mat3x2i, mat4x3i>));      // (3x2) * (4x3) = 4x2

    // Mismatched inner dimensions involving the new shapes do not compile.
    EXPECT_FALSE((eirin::testing::can_mul_v<mat2x4i, mat2x4i>));      // 2 != 4
    EXPECT_FALSE((eirin::testing::can_mul_v<mat3x4i, mat3x4i>));      // 3 != 4
    EXPECT_FALSE((eirin::testing::can_mul_v<mat4x2i, mat4x2i>));      // 4 != 2
    EXPECT_FALSE((eirin::testing::can_mul_v<mat4x3i, mat4x3i>));      // 4 != 3
    EXPECT_FALSE((eirin::testing::can_mul_v<mat2x4i, mat3x4i>));      // 2 != 4
    EXPECT_FALSE((eirin::testing::can_mul_v<mat3x4i, mat4x2i>));      // 3 != 2
    EXPECT_FALSE((eirin::testing::can_mul_v<mat4x2i, mat4x3i>));      // 4 != 3
    EXPECT_FALSE((eirin::testing::can_mul_v<mat4x3i, mat4x2i>));      // 4 != 2
    EXPECT_FALSE((eirin::testing::can_mul_v<mat2x3i, mat2x4i>));      // 2 != 4
    EXPECT_FALSE((eirin::testing::can_mul_v<mat3x2i, mat3x4i>));      // 3 != 4
    EXPECT_FALSE((eirin::testing::can_mul_v<mat2x4i, mat3<int>>));    // 2 != 3
    EXPECT_FALSE((eirin::testing::can_mul_v<mat3x4i, mat2<int>>));    // 3 != 2
    EXPECT_FALSE((eirin::testing::can_mul_v<mat4x2i, mat3<int>>));    // 4 != 3
    EXPECT_FALSE((eirin::testing::can_mul_v<mat4x3i, mat2<int>>));    // 4 != 2
    EXPECT_FALSE((eirin::testing::can_mul_v<mat2<int>, mat2x4i>));    // 2 != 4
    EXPECT_FALSE((eirin::testing::can_mul_v<mat3<int>, mat3x4i>));    // 3 != 4
    EXPECT_FALSE((eirin::testing::can_mul_v<mat4<int>, mat4x2i>));    // 4 != 2
    EXPECT_FALSE((eirin::testing::can_mul_v<mat4<int>, mat4x3i>));    // 4 != 3

    // Matrix/vector products require the matching vector length, and the
    // products the other way round give the other length.
    using vec2i_t = tvec<2, int>;
    using vec3i_t = tvec<3, int>;
    EXPECT_TRUE((eirin::testing::can_mul_v<mat2x3i, tvec<2, int>>));
    EXPECT_TRUE((eirin::testing::can_mul_v<vec3i_t, mat2x3i>));
    // Note: a longer vector is silently accepted, because the tvec constructors
    // from a longer vector are not marked `explicit` (they are documented as
    // explicit conversions), so a mat2x3 * vec3 drops the last component
    // instead of failing to compile.  These two lines record the current
    // behaviour until that is decided.
    EXPECT_TRUE((eirin::testing::can_mul_v<mat2x3i, tvec<3, int>>));
    EXPECT_FALSE((eirin::testing::can_mul_v<vec2i_t, mat2x3i>));
    EXPECT_TRUE((eirin::testing::can_mul_v<mat3x2i, tvec<3, int>>));
    EXPECT_TRUE((eirin::testing::can_mul_v<vec2i_t, mat3x2i>));
    EXPECT_FALSE((eirin::testing::can_mul_v<mat3x2i, tvec<2, int>>));
    EXPECT_TRUE((eirin::testing::can_mul_v<vec3i_t, mat3x2i>));

    // Same vector rules for the new shapes: a (C x R) matrix takes C
    // components on the right and gives R; on the left it takes R and gives C.
    EXPECT_TRUE((eirin::testing::can_mul_v<mat2x4i, tvec<2, int>>));
    EXPECT_TRUE((eirin::testing::can_mul_v<tvec<4, int>, mat2x4i>));
    EXPECT_TRUE((eirin::testing::can_mul_v<mat3x4i, tvec<3, int>>));
    EXPECT_TRUE((eirin::testing::can_mul_v<tvec<4, int>, mat3x4i>));
    EXPECT_TRUE((eirin::testing::can_mul_v<mat4x2i, tvec<4, int>>));
    EXPECT_TRUE((eirin::testing::can_mul_v<tvec<2, int>, mat4x2i>));
    EXPECT_TRUE((eirin::testing::can_mul_v<mat4x3i, tvec<4, int>>));
    EXPECT_TRUE((eirin::testing::can_mul_v<tvec<3, int>, mat4x3i>));
    EXPECT_FALSE((eirin::testing::can_mul_v<mat4x2i, tvec<2, int>>));
    EXPECT_FALSE((eirin::testing::can_mul_v<tvec<2, int>, mat2x4i>));
    EXPECT_FALSE((eirin::testing::can_mul_v<mat3x4i, tvec<2, int>>));
    EXPECT_FALSE((eirin::testing::can_mul_v<tvec<2, int>, mat4x3i>));

    // Non square shapes have no determinant/inverse.
    EXPECT_FALSE(eirin::testing::can_determinant_v<mat2x3i>);
    EXPECT_FALSE(eirin::testing::can_determinant_v<mat3x2i>);
    EXPECT_FALSE(eirin::testing::can_inverse_v<mat2x3i>);
    EXPECT_FALSE(eirin::testing::can_inverse_v<mat3x2i>);
    EXPECT_TRUE(eirin::testing::can_transpose_v<mat2x3i>);
    EXPECT_TRUE(eirin::testing::can_transpose_v<mat3x2i>);

    // The new non-square shapes support transpose, but neither determinant nor
    // inverse, even with a fractional value type.
    EXPECT_TRUE(eirin::testing::can_transpose_v<mat2x4i>);
    EXPECT_TRUE(eirin::testing::can_transpose_v<mat3x4i>);
    EXPECT_TRUE(eirin::testing::can_transpose_v<mat4x2i>);
    EXPECT_TRUE(eirin::testing::can_transpose_v<mat4x3i>);
    EXPECT_FALSE(eirin::testing::can_determinant_v<mat2x4i>);
    EXPECT_FALSE(eirin::testing::can_determinant_v<mat3x4i>);
    EXPECT_FALSE(eirin::testing::can_determinant_v<mat4x2i>);
    EXPECT_FALSE(eirin::testing::can_determinant_v<mat4x3i>);
    EXPECT_FALSE(eirin::testing::can_determinant_v<mat2x4f>);
    EXPECT_FALSE(eirin::testing::can_inverse_v<mat2x4i>);
    EXPECT_FALSE(eirin::testing::can_inverse_v<mat3x4i>);
    EXPECT_FALSE(eirin::testing::can_inverse_v<mat4x2i>);
    EXPECT_FALSE(eirin::testing::can_inverse_v<mat4x3i>);
    EXPECT_FALSE(eirin::testing::can_inverse_v<mat2x4f>);
    EXPECT_FALSE(eirin::testing::can_inverse_v<mat4x3f>);

    // The expression wrappers from compile_check.hpp are the general form of the
    // same checks (the type level probes above are used where only the types
    // matter, for example for the product shape rules).
    mat2x3i m23(0);
    mat3x2i m32(0);
    mat2<float> fm(1.f);
    mat2<int> m2(1);
    mat3<int> m3(1);
    mat4<int> m4(1);
    mat2x4i m24(0);
    mat3x4i m34(0);
    mat4x2i m42(0);
    mat4x3i m43(0);
    mat2x4f fm24(1.f);
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_MUL(m, n));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_MUL(m23, m32));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_MUL(m23, m23));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_TRANSPOSE(m23));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_INVERSE(fm));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_INVERSE(m));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_DETERMINANT(m));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_DETERMINANT(m23));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_EQUAL(m, n));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_ADD(m, v));

    // The same constraints through the expression wrappers for the new shapes.
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_MUL(m24, m2));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_MUL(m24, m42));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_MUL(m34, m43));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_MUL(m42, m24));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_MUL(m43, m34));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_MUL(m2, m42));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_MUL(m3, m43));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_MUL(m4, m24));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_MUL(m4, m34));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_MUL(m23, m42));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_MUL(m32, m43));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_MUL(m24, m24));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_MUL(m34, m42));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_MUL(m42, m43));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_MUL(m43, m42));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_MUL(m23, m24));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_MUL(m32, m34));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_MUL(m24, m3));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_MUL(m42, m2));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_TRANSPOSE(m24));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_TRANSPOSE(m34));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_TRANSPOSE(m42));
    EXPECT_TRUE(EIRIN_TESTING_COMPILE_TRANSPOSE(m43));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_DETERMINANT(m24));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_DETERMINANT(m34));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_DETERMINANT(m42));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_DETERMINANT(m43));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_INVERSE(m24));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_INVERSE(m34));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_INVERSE(m42));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_INVERSE(m43));
    EXPECT_FALSE(EIRIN_TESTING_COMPILE_INVERSE(fm24));
}

// ==================== Constant Expressions ====================
TEST(Mat, ConstexprApi)
{
    constexpr mat2<int> a(1, 3, 2, 4); // [[1, 2], [3, 4]]
    constexpr mat2<int> b(5, 7, 6, 8); // [[5, 6], [7, 8]]

    static_assert(a * b == mat2<int>(19, 43, 22, 50));
    static_assert(a * tvec<2, int>(1, 2) == tvec<2, int>(5, 11));
    static_assert(tvec<2, int>(1, 2) * a == tvec<2, int>(7, 10));
    static_assert(transpose(a) == mat2<int>(1, 2, 3, 4));
    static_assert(determinant(a) == -2);
    static_assert(+a == a);
    static_assert(-a == mat2<int>(-1, -3, -2, -4));
    static_assert(a.at(0)[1] == 3);
    static_assert(a.at(1, 0) == 3);
    static_assert(a.element(-1)[0] == 2);
    static_assert(a.element(2, 2) == 1);
    // fixed MSVC C2131: `a.nearly_eq(a)` is deliberately not asserted here. It evaluates
    // `static_cast<const tvec&>(*this)` on a vector that is a subobject of this matrix,
    // which MSVC's constant evaluator rejects.
    EXPECT_TRUE(a.nearly_eq(a));

    constexpr mat2<float> f(4.f, 7.f, 2.f, 6.f);
    constexpr mat2<float> fInv = inverse(f);
    static_assert(fInv(0, 0) > 0.59f && fInv(0, 0) < 0.61f);
    static_assert(fInv(1, 1) > 0.39f && fInv(1, 1) < 0.41f);

    // 3x3 and 4x4 use the same kernels and are constant expressions as well.
    constexpr mat3<int> c(1, 2, 3, 0, 1, 4, 5, 6, 0); // det = 1
    static_assert(determinant(c) == 1);
    static_assert(transpose(c) == mat3<int>(1, 0, 5, 2, 1, 6, 3, 4, 0));
    static_assert(c * mat3<int>(1, 0, 0, 0, 1, 0, 0, 0, 1) == c);
    static_assert(c.to_array()[2] == 3);

    constexpr tmat<4, 4, int> d(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
    static_assert(d(0, 0) == 1 && d(3, 3) == 16);
    static_assert(transpose(d)(0, 3) == d(3, 0));
    static_assert(d.to_array()[15] == 16);
    static_assert(determinant(tmat<4, 4, int>(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)) == 1);

    // The non square shapes are constant expressions for the operations they
    // support (products, transpose, the element views).
    constexpr mat2x3i e(tvec<3, int>(1, 2, 3), tvec<3, int>(4, 5, 6));
    constexpr mat3x2i g(tvec<2, int>(1, 2), tvec<2, int>(3, 4), tvec<2, int>(5, 6));
    static_assert(transpose(e)(1, 2) == e(2, 1));
    static_assert(transpose(g)(2, 1) == g(1, 2));
    static_assert((e * g)(0, 0) == 9);   // (2x3) * (3x2) = 3x3
    static_assert((g * e)(0, 0) == 22);  // (3x2) * (2x3) = 2x2
    static_assert(e.to_array()[5] == 6 && g.to_array()[5] == 6);

    // The new non-square shapes are constant expressions as well: transpose,
    // to_array and representative products on both sides of the shape table.
    constexpr mat2x4i k24(tvec<4, int>(1, 2, 3, 4), tvec<4, int>(5, 6, 7, 8));
    constexpr mat3x4i k34(tvec<4, int>(1, 2, 3, 4), tvec<4, int>(5, 6, 7, 8), tvec<4, int>(9, 10, 11, 12));
    constexpr mat4x2i k42(tvec<2, int>(1, 2), tvec<2, int>(3, 4), tvec<2, int>(5, 6), tvec<2, int>(7, 8));
    constexpr mat4x3i k43(
        tvec<3, int>(1, 2, 3), tvec<3, int>(4, 5, 6), tvec<3, int>(7, 8, 9), tvec<3, int>(10, 11, 12)
    );
    constexpr mat2i kId2(1, 0, 0, 1);
    constexpr mat3i kId3(1, 0, 0, 0, 1, 0, 0, 0, 1);
    constexpr mat4i kId4(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1);

    static_assert(
        transpose(k24)
        == mat4x2i(tvec<2, int>(1, 5), tvec<2, int>(2, 6), tvec<2, int>(3, 7), tvec<2, int>(4, 8))
    );
    static_assert(
        transpose(k34)
        == mat4x3i(
            tvec<3, int>(1, 5, 9), tvec<3, int>(2, 6, 10), tvec<3, int>(3, 7, 11), tvec<3, int>(4, 8, 12)
        )
    );
    static_assert(transpose(k42) == mat2x4i(tvec<4, int>(1, 3, 5, 7), tvec<4, int>(2, 4, 6, 8)));
    static_assert(
        transpose(k43)
        == mat3x4i(
            tvec<4, int>(1, 4, 7, 10), tvec<4, int>(2, 5, 8, 11), tvec<4, int>(3, 6, 9, 12)
        )
    );
    static_assert(transpose(transpose(k24)) == k24);
    static_assert(transpose(transpose(k43)) == k43);

    static_assert(k24.to_array()[0] == 1 && k24.to_array()[4] == 5 && k24.to_array()[7] == 8);
    static_assert(k34.to_array()[8] == 9 && k34.to_array()[11] == 12);
    static_assert(k42.to_array()[4] == 5 && k42.to_array()[7] == 8);
    static_assert(k43.to_array()[8] == 9 && k43.to_array()[11] == 12);

    // Identity on either side keeps the matching rows/columns intact.
    static_assert((k24 * kId2) == k24); // (2x4) * (2x2) = 2x4
    static_assert((k34 * kId3) == k34); // (3x4) * (3x3) = 3x4
    static_assert((k42 * kId4) == k42); // (4x2) * (4x4) = 4x2
    static_assert((k43 * kId4) == k43); // (4x3) * (4x4) = 4x3
    static_assert((kId2 * k42) == k42); // (2x2) * (4x2) = 4x2
    static_assert((kId3 * k43) == k43); // (3x3) * (4x3) = 4x3
    static_assert((kId4 * k24) == k24); // (4x4) * (2x4) = 2x4
    static_assert((kId4 * k34) == k34); // (4x4) * (3x4) = 3x4

    // Non-identity products with known values.
    static_assert(
        (k24 * mat2i(1, 2, 3, 4)) == mat2x4i(11, 14, 17, 20, 23, 30, 37, 44)
    ); // (2x4) * (2x2) = 2x4
    static_assert(
        (mat2x3i(1, 2, 3, 4, 5, 6) * k42) == mat4x3i(9, 12, 15, 19, 26, 33, 29, 40, 51, 39, 54, 69)
    ); // (2x3) * (4x2) = 4x3
}

// ==================== Common Usage ====================
TEST(Mat, CommonUsage)
{
    // A typical 2D rotation applied to a column vector:
    // column 0 = (cos, sin), column 1 = (-sin, cos), i.e. R(theta).
    const float c = std::cos(0.5f);
    const float s = std::sin(0.5f);
    mat2<float> rot(c, s, -s, c);

    vec2<float> v(1.f, 0.f);
    vec2<float> r = rot * v; // (c, s)
    EXPECT_NEAR(r.x, c, 1e-5f);
    EXPECT_NEAR(r.y, s, 1e-5f);
    EXPECT_TRUE(rot.nearly_eq(inverse(transpose(rot))));
    EXPECT_FLOAT_EQ(determinant(rot), 1.f);
}
