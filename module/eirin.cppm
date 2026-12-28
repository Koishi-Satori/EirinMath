// C++20 module interface for EirinMath.
//
// The public headers are included in the global module fragment and every
// public name (outside of the detail namespaces) is re-exported with a
// using-declaration.  Declarations keep living in the global module so that
// the header-only API and the module interface expose exactly the same types.
module;

#include <eirin/eirin.hpp>
#include <eirin/io/format.hpp>
#include <eirin/ext/builtin_ints.hpp>
#include <eirin/ext/cordic.hpp>
#include <eirin/ext/simd_math.hpp>

export module eirin;

export namespace eirin
{
using ::eirin::abs;
using ::eirin::acos;
using ::eirin::asin;
using ::eirin::atan;
using ::eirin::cbrt;
using ::eirin::ceil;
using ::eirin::cordic_sine;
using ::eirin::cos;
using ::eirin::cross;
using ::eirin::degrees;
using ::eirin::determinant;
using ::eirin::divide_by_zero;
using ::eirin::dot;
using ::eirin::exp;
using ::eirin::exp_modwarp;
using ::eirin::exp_sat;
using ::eirin::f32_from_cstring;
using ::eirin::f32_max;
using ::eirin::f32_min;
using ::eirin::fixed32;
using ::eirin::fixed_distribution_adapter;
using ::eirin::fixed_format_check_scale;
using ::eirin::fixed_from_cstring;
using ::eirin::fixed_hash;
using ::eirin::fixed_int_distribution_adapter;
using ::eirin::fixed_num;
using ::eirin::fixed_num_check;
using ::eirin::fixed_num_fraction;
using ::eirin::fixed_num_signness;
using ::eirin::fixed_num_size;
using ::eirin::fixed_point;
using ::eirin::fixed_random_engine_adapter;
using ::eirin::floor;
using ::eirin::fmod;
using ::eirin::fractional_scalar;
using ::eirin::frexp;
using ::eirin::frexp_t;
using ::eirin::get_version;
using ::eirin::hypot;
using ::eirin::inverse;
using ::eirin::is_fixed_point_v;
using ::eirin::log;
using ::eirin::log10;
using ::eirin::log2;
using ::eirin::mat2;
using ::eirin::mat2d;
using ::eirin::mat2f;
using ::eirin::mat2fixed;
using ::eirin::mat2fixed32;
using ::eirin::mat2i;
using ::eirin::mat2i16;
using ::eirin::mat2i32;
using ::eirin::mat2i64;
using ::eirin::mat2i8;
using ::eirin::mat2u;
using ::eirin::mat2u16;
using ::eirin::mat2u32;
using ::eirin::mat2u64;
using ::eirin::mat2u8;
using ::eirin::mat2x2;
using ::eirin::mat2x2d;
using ::eirin::mat2x2f;
using ::eirin::mat2x2fixed;
using ::eirin::mat2x2fixed32;
using ::eirin::mat2x2i;
using ::eirin::mat2x2i16;
using ::eirin::mat2x2i32;
using ::eirin::mat2x2i64;
using ::eirin::mat2x2i8;
using ::eirin::mat2x2u;
using ::eirin::mat2x2u16;
using ::eirin::mat2x2u32;
using ::eirin::mat2x2u64;
using ::eirin::mat2x2u8;
using ::eirin::mat2x3;
using ::eirin::mat2x3d;
using ::eirin::mat2x3f;
using ::eirin::mat2x3fixed;
using ::eirin::mat2x3fixed32;
using ::eirin::mat2x3i;
using ::eirin::mat2x3i16;
using ::eirin::mat2x3i32;
using ::eirin::mat2x3i64;
using ::eirin::mat2x3i8;
using ::eirin::mat2x3u;
using ::eirin::mat2x3u16;
using ::eirin::mat2x3u32;
using ::eirin::mat2x3u64;
using ::eirin::mat2x3u8;
using ::eirin::mat3;
using ::eirin::mat3d;
using ::eirin::mat3f;
using ::eirin::mat3fixed;
using ::eirin::mat3fixed32;
using ::eirin::mat3i;
using ::eirin::mat3i16;
using ::eirin::mat3i32;
using ::eirin::mat3i64;
using ::eirin::mat3i8;
using ::eirin::mat3u;
using ::eirin::mat3u16;
using ::eirin::mat3u32;
using ::eirin::mat3u64;
using ::eirin::mat3u8;
using ::eirin::mat3x2;
using ::eirin::mat3x2d;
using ::eirin::mat3x2f;
using ::eirin::mat3x2fixed;
using ::eirin::mat3x2fixed32;
using ::eirin::mat3x2i;
using ::eirin::mat3x2i16;
using ::eirin::mat3x2i32;
using ::eirin::mat3x2i64;
using ::eirin::mat3x2i8;
using ::eirin::mat3x2u;
using ::eirin::mat3x2u16;
using ::eirin::mat3x2u32;
using ::eirin::mat3x2u64;
using ::eirin::mat3x2u8;
using ::eirin::mat3x3;
using ::eirin::mat3x3d;
using ::eirin::mat3x3f;
using ::eirin::mat3x3fixed;
using ::eirin::mat3x3fixed32;
using ::eirin::mat3x3i;
using ::eirin::mat3x3i16;
using ::eirin::mat3x3i32;
using ::eirin::mat3x3i64;
using ::eirin::mat3x3i8;
using ::eirin::mat3x3u;
using ::eirin::mat3x3u16;
using ::eirin::mat3x3u32;
using ::eirin::mat3x3u64;
using ::eirin::mat3x3u8;
using ::eirin::mat4;
using ::eirin::mat4d;
using ::eirin::mat4f;
using ::eirin::mat4fixed;
using ::eirin::mat4fixed32;
using ::eirin::mat4i;
using ::eirin::mat4i16;
using ::eirin::mat4i32;
using ::eirin::mat4i64;
using ::eirin::mat4i8;
using ::eirin::mat4u;
using ::eirin::mat4u16;
using ::eirin::mat4u32;
using ::eirin::mat4u64;
using ::eirin::mat4u8;
using ::eirin::mat4x4;
using ::eirin::mat4x4d;
using ::eirin::mat4x4f;
using ::eirin::mat4x4fixed;
using ::eirin::mat4x4fixed32;
using ::eirin::mat4x4i;
using ::eirin::mat4x4i16;
using ::eirin::mat4x4i32;
using ::eirin::mat4x4i64;
using ::eirin::mat4x4i8;
using ::eirin::mat4x4u;
using ::eirin::mat4x4u16;
using ::eirin::mat4x4u32;
using ::eirin::mat4x4u64;
using ::eirin::mat4x4u8;
using ::eirin::matrix_type;
using ::eirin::max;
using ::eirin::max_value;
using ::eirin::min;
using ::eirin::min_value;
using ::eirin::minstd_rand;
using ::eirin::minstd_rand0;
using ::eirin::modf;
using ::eirin::modwarp_add;
using ::eirin::modwarp_div;
using ::eirin::modwarp_mul;
using ::eirin::modwarp_sub;
using ::eirin::mt19937;
using ::eirin::mt19937_64;
using ::eirin::operator!=;
using ::eirin::operator%;
using ::eirin::operator&;
using ::eirin::operator*;
using ::eirin::operator+;
using ::eirin::operator-;
using ::eirin::operator/;
using ::eirin::operator<<;
using ::eirin::operator==;
using ::eirin::operator>>;
using ::eirin::operator^;
using ::eirin::operator|;
using ::eirin::pcg2014;
using ::eirin::pcg2014_64;
using ::eirin::permuted_congruential_engine;
using ::eirin::pow;
using ::eirin::pow_fast;
using ::eirin::radians;
using ::eirin::random_device;
using ::eirin::ranlux24_base;
using ::eirin::ranlux48_base;
using ::eirin::round;
using ::eirin::saturating_add;
using ::eirin::saturating_cast;
using ::eirin::saturating_div;
using ::eirin::saturating_mul;
using ::eirin::saturating_sub;
using ::eirin::scalar_type;
using ::eirin::sin;
using ::eirin::splat;
using ::eirin::sqrt;
using ::eirin::square_matrix;
using ::eirin::swizzle_proxy;
using ::eirin::swizzle_proxy_base;
using ::eirin::tan;
using ::eirin::tmat;
using ::eirin::transpose;
using ::eirin::trunc;
using ::eirin::tvec;
using ::eirin::tvec_base;
using ::eirin::vec2;
using ::eirin::vec2d;
using ::eirin::vec2f;
using ::eirin::vec2fixed;
using ::eirin::vec2fixed32;
using ::eirin::vec2i;
using ::eirin::vec2i16;
using ::eirin::vec2i32;
using ::eirin::vec2i64;
using ::eirin::vec2i8;
using ::eirin::vec2u;
using ::eirin::vec2u16;
using ::eirin::vec2u32;
using ::eirin::vec2u64;
using ::eirin::vec2u8;
using ::eirin::vec3;
using ::eirin::vec3d;
using ::eirin::vec3f;
using ::eirin::vec3fixed;
using ::eirin::vec3fixed32;
using ::eirin::vec3i;
using ::eirin::vec3i16;
using ::eirin::vec3i32;
using ::eirin::vec3i64;
using ::eirin::vec3i8;
using ::eirin::vec3u;
using ::eirin::vec3u16;
using ::eirin::vec3u32;
using ::eirin::vec3u64;
using ::eirin::vec3u8;
using ::eirin::vec4;
using ::eirin::vec4d;
using ::eirin::vec4f;
using ::eirin::vec4fixed;
using ::eirin::vec4fixed32;
using ::eirin::vec4i;
using ::eirin::vec4i16;
using ::eirin::vec4i32;
using ::eirin::vec4i64;
using ::eirin::vec4i8;
using ::eirin::vec4u;
using ::eirin::vec4u16;
using ::eirin::vec4u32;
using ::eirin::vec4u64;
using ::eirin::vec4u8;
using ::eirin::vector_type;

#ifdef __STDCPP_FLOAT16_T__
using ::eirin::vec2f16;
using ::eirin::vec3f16;
using ::eirin::vec4f16;
using ::eirin::mat2f16;
using ::eirin::mat2x2f16;
using ::eirin::mat3f16;
using ::eirin::mat3x3f16;
using ::eirin::mat4f16;
using ::eirin::mat4x4f16;
using ::eirin::mat2x3f16;
using ::eirin::mat3x2f16;
#endif

#ifdef __STDCPP_FLOAT32_T__
using ::eirin::vec2f32;
using ::eirin::vec3f32;
using ::eirin::vec4f32;
using ::eirin::mat2f32;
using ::eirin::mat2x2f32;
using ::eirin::mat3f32;
using ::eirin::mat3x3f32;
using ::eirin::mat4f32;
using ::eirin::mat4x4f32;
using ::eirin::mat2x3f32;
using ::eirin::mat3x2f32;
#endif

#ifdef __STDCPP_FLOAT64_T__
using ::eirin::vec2f64;
using ::eirin::vec3f64;
using ::eirin::vec4f64;
using ::eirin::mat2f64;
using ::eirin::mat2x2f64;
using ::eirin::mat3f64;
using ::eirin::mat3x3f64;
using ::eirin::mat4f64;
using ::eirin::mat4x4f64;
using ::eirin::mat2x3f64;
using ::eirin::mat3x2f64;
#endif

#ifdef __STDCPP_FLOAT128_T__
using ::eirin::vec2f128;
using ::eirin::vec3f128;
using ::eirin::vec4f128;
using ::eirin::mat2f128;
using ::eirin::mat2x2f128;
using ::eirin::mat3f128;
using ::eirin::mat3x3f128;
using ::eirin::mat4f128;
using ::eirin::mat4x4f128;
using ::eirin::mat2x3f128;
using ::eirin::mat3x2f128;
#endif

#ifdef __STDCPP_BFLOAT16_T__
using ::eirin::vec2bf16;
using ::eirin::vec3bf16;
using ::eirin::vec4bf16;
using ::eirin::mat2bf16;
using ::eirin::mat2x2bf16;
using ::eirin::mat3bf16;
using ::eirin::mat3x3bf16;
using ::eirin::mat4bf16;
using ::eirin::mat4x4bf16;
using ::eirin::mat2x3bf16;
using ::eirin::mat3x2bf16;
#endif

#ifdef EIRIN_MATH_HAS_INT128
using ::eirin::f64_max;
using ::eirin::f64_min;
using ::eirin::fixed64;
using ::eirin::mat2fixed64;
using ::eirin::mat2i128;
using ::eirin::mat2u128;
using ::eirin::mat2x2fixed64;
using ::eirin::mat2x2i128;
using ::eirin::mat2x2u128;
using ::eirin::mat2x3fixed64;
using ::eirin::mat2x3i128;
using ::eirin::mat2x3u128;
using ::eirin::mat3fixed64;
using ::eirin::mat3i128;
using ::eirin::mat3u128;
using ::eirin::mat3x2fixed64;
using ::eirin::mat3x2i128;
using ::eirin::mat3x2u128;
using ::eirin::mat3x3fixed64;
using ::eirin::mat3x3i128;
using ::eirin::mat3x3u128;
using ::eirin::mat4fixed64;
using ::eirin::mat4i128;
using ::eirin::mat4u128;
using ::eirin::mat4x4fixed64;
using ::eirin::mat4x4i128;
using ::eirin::mat4x4u128;
using ::eirin::vec2fixed64;
using ::eirin::vec2i128;
using ::eirin::vec2u128;
using ::eirin::vec3fixed64;
using ::eirin::vec3i128;
using ::eirin::vec3u128;
using ::eirin::vec4fixed64;
using ::eirin::vec4i128;
using ::eirin::vec4u128;
#endif

inline namespace literals
{
using ::eirin::literals::operator""_f32;
using ::eirin::literals::operator""_f64;
} // namespace literals
} // namespace eirin

export namespace eirin::traits
{
using ::eirin::traits::element_compute_epsilon;
using ::eirin::traits::int_sequence_generator;
using ::eirin::traits::is_fractional_scalar;
using ::eirin::traits::is_fractional_scalar_v;
using ::eirin::traits::is_integral;
using ::eirin::traits::is_integral_v;
using ::eirin::traits::is_signed;
using ::eirin::traits::is_signed_v;
using ::eirin::traits::is_unsigned;
using ::eirin::traits::is_unsigned_v;
using ::eirin::traits::make_signed;
using ::eirin::traits::make_signed_t;
using ::eirin::traits::make_unsigned;
using ::eirin::traits::make_unsigned_t;
using ::eirin::traits::nearly_compare_epsilon;
using ::eirin::traits::std_make_unsigned;
} // namespace eirin::traits

export namespace eirin::numbers
{
using ::eirin::numbers::e;
using ::eirin::numbers::e_v;
using ::eirin::numbers::egamma;
using ::eirin::numbers::egamma_v;
using ::eirin::numbers::enable_if_fixed;
using ::eirin::numbers::inv_pi;
using ::eirin::numbers::inv_pi_v;
using ::eirin::numbers::inv_sqrt3;
using ::eirin::numbers::inv_sqrt3_v;
using ::eirin::numbers::inv_sqrtpi;
using ::eirin::numbers::inv_sqrtpi_v;
using ::eirin::numbers::ln10;
using ::eirin::numbers::ln10_v;
using ::eirin::numbers::ln2;
using ::eirin::numbers::ln2_v;
using ::eirin::numbers::log10e;
using ::eirin::numbers::log10e_v;
using ::eirin::numbers::log2e;
using ::eirin::numbers::log2e_v;
using ::eirin::numbers::phi;
using ::eirin::numbers::phi_v;
using ::eirin::numbers::pi;
using ::eirin::numbers::pi_v;
using ::eirin::numbers::sqrt2;
using ::eirin::numbers::sqrt2_v;
using ::eirin::numbers::sqrt3;
using ::eirin::numbers::sqrt3_v;

#ifdef EIRIN_MATH_HAS_INT128
using ::eirin::numbers::e_f64;
using ::eirin::numbers::egamma_f64;
using ::eirin::numbers::inv_pi_f64;
using ::eirin::numbers::inv_sqrt3_f64;
using ::eirin::numbers::inv_sqrtpi_f64;
using ::eirin::numbers::ln10_f64;
using ::eirin::numbers::ln2_f64;
using ::eirin::numbers::log10e_f64;
using ::eirin::numbers::log2e_f64;
using ::eirin::numbers::phi_f64;
using ::eirin::numbers::pi_f64;
using ::eirin::numbers::sqrt2_f64;
using ::eirin::numbers::sqrt3_f64;
#endif
} // namespace eirin::numbers

export namespace eirin::io
{
using ::eirin::io::fixed_num_formatter;
using ::eirin::io::parse;
} // namespace eirin::io

export namespace eirin::ext
{
using ::eirin::ext::int128;
using ::eirin::ext::uint128;
} // namespace eirin::ext

export namespace eirin::simd
{
using ::eirin::simd::platform_support;
} // namespace eirin::simd

#ifdef EIRIN_HAS_LIB_FORMAT
export namespace std
{
using ::std::formatter;
} // namespace std
#endif
