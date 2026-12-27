#include <gtest/gtest.h>
#include <eirin/eirin.hpp>
#include <eirin/io/format.hpp>


#ifdef EIRIN_HAS_LIB_FORMAT

TEST(Fixed32, StdFormat)
{
    using namespace eirin;

    EXPECT_EQ(std::format("{:?}", 0_f32), "0");
    EXPECT_EQ(std::format("{:#?}", -1_f32), "-0x10000");

    EXPECT_EQ(std::format("{:d}", 0_f32), "0");
    EXPECT_EQ(std::format("{:d}", -1_f32), "-1");

    EXPECT_EQ(std::format("{}", 0_f32), "0");
    EXPECT_EQ(std::format("{}", 1_f32), "1");

    EXPECT_EQ(std::format("{:#04x}", 15_f32), "0x0f");
    EXPECT_EQ(std::format("{:#04X}", 15_f32), "0X0F");

    {
        auto val = 1_f32 / 2;
        EXPECT_EQ(std::format("{}", val), "0.5");
        EXPECT_EQ(std::format("{:g}", val), "0.5");
        EXPECT_EQ(std::format("{:f}", val), "0.500000");
        EXPECT_EQ(std::format("{:.2f}", val), "0.50");
    }

    EXPECT_EQ(std::format("{:d}", fixed32::pi()), "3");
    EXPECT_EQ(std::format("{:.2g}", fixed32::pi()), "3.14");
    EXPECT_EQ(std::format("{:.2f}", fixed32::pi()), "3.14");
    EXPECT_EQ(std::format("{:.4f}", fixed32::pi()), "3.1415");
}

TEST(Vec, StdFormat)
{
    using namespace eirin;

    {
        vec2i v(0, 1);
        EXPECT_EQ(std::format("{}", v), "(0, 1)");
        EXPECT_EQ(std::format("{:n}", v), "0, 1");
        EXPECT_EQ(std::format(L"{}", v), L"(0, 1)");
        EXPECT_EQ(std::format(L"{:n}", v), L"0, 1");
    }

    {
        vec3i v(0, 1, 2);
        EXPECT_EQ(std::format("{}", v), "(0, 1, 2)");
        EXPECT_EQ(std::format("{:n}", v), "0, 1, 2");
    }
}

TEST(Matrix, StdFormat)
{
    using namespace eirin;

    {
        mat2<int> m(vec2i(0, 1), vec2i(2, 3));
        EXPECT_EQ(std::format("{}", m), "((0, 1), (2, 3))");
        EXPECT_EQ(std::format("{:c}", m), "((0, 1), (2, 3))");
        EXPECT_EQ(std::format("{:r}", m), "((0, 2), (1, 3))");
        EXPECT_EQ(std::format("{:n}", m), "0, 1, 2, 3");
        EXPECT_EQ(std::format("{:cn}", m), "0, 1, 2, 3");
        EXPECT_EQ(std::format("{:rn}", m), "0, 2, 1, 3");
    }

    {
        mat2x3i m(vec3i(1, 2, 3), vec3i(4, 5, 6));
        EXPECT_EQ(std::format("{}", m), "((1, 2, 3), (4, 5, 6))");
        EXPECT_EQ(std::format("{:c}", m), "((1, 2, 3), (4, 5, 6))");
        EXPECT_EQ(std::format("{:r}", m), "((1, 4), (2, 5), (3, 6))");
        EXPECT_EQ(std::format("{:n}", m), "1, 2, 3, 4, 5, 6");
        EXPECT_EQ(std::format("{:cn}", m), "1, 2, 3, 4, 5, 6");
        EXPECT_EQ(std::format("{:rn}", m), "1, 4, 2, 5, 3, 6");
    }

    {
        mat2<int> m(vec2i(0, 1), vec2i(2, 3));
        EXPECT_EQ(std::format(L"{}", m), L"((0, 1), (2, 3))");
        EXPECT_EQ(std::format(L"{:c}", m), L"((0, 1), (2, 3))");
        EXPECT_EQ(std::format(L"{:r}", m), L"((0, 2), (1, 3))");
        EXPECT_EQ(std::format(L"{:n}", m), L"0, 1, 2, 3");
        EXPECT_EQ(std::format(L"{:cn}", m), L"0, 1, 2, 3");
        EXPECT_EQ(std::format(L"{:rn}", m), L"0, 2, 1, 3");
    }
}

#endif

TEST(Fixed32, OStream)
{
    using namespace eirin;

    auto ss_str = [](fixed32 val) -> std::string
    {
        std::ostringstream ss;
        ss << val;
        return std::move(ss).str();
    };

    EXPECT_EQ(ss_str(0_f32), "0");
}
