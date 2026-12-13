#include <gtest/gtest.h>
#include <string_view>

#include "scan.hpp"

template <typename... Ts>
concept ScanAvailable = requires(std::string_view input, std::string_view format) { stdx::scan<Ts...>(input, format); };

TEST(ScanTest, AllSubstr) {
    auto result = stdx::scan<std::string>("number", "{}");
    EXPECT_TRUE(result.has_value());
    EXPECT_EQ(std::get<0>(result->values()), "number");
}

TEST(ScanTest, AllSupportedTypes) {
    auto res = stdx::scan<int, unsigned int, double, std::string, std::string_view>(
        "id=-15; count=42; ratio=3.1415; name=Alice; role=admin",
        "id={%d}; count={%u}; ratio={%f}; name={%s}; role={%s}");

    ASSERT_TRUE(res.has_value());
    const auto &[id, count, ratio, name, role] = res->values();
    EXPECT_EQ(id, -15);
    EXPECT_EQ(count, 42u);
    EXPECT_NEAR(ratio, 3.1415, 1e-6);
    EXPECT_EQ(name, "Alice");
    EXPECT_EQ(role, "admin");
}

TEST(ScanTest, EmptySpecifiers) {
    auto res = stdx::scan<int, std::string>("12345 - Hello", "{} - {}");
    ASSERT_TRUE(res.has_value());
    const auto &[i, s] = res->values();
    EXPECT_EQ(i, 12345);
    EXPECT_EQ(s, "Hello");
}

TEST(ScanTest, DuplicateTypes) {
    auto res = stdx::scan<int, int, int>("1-2-3", "{%d}-{%d}-{%d}");
    ASSERT_TRUE(res.has_value());
    const auto &[h, m, s] = res->values();
    EXPECT_EQ(h, 1);
    EXPECT_EQ(m, 2);
    EXPECT_EQ(s, 3);
}

TEST(ScanTest, CVQualified) {
    auto res = stdx::scan<const std::string, const int>("name=Sally, age=33", "name={%s}, age={%d}");
    ASSERT_TRUE(res.has_value());
    const auto &[n, a] = res->values();
    EXPECT_EQ(n, "Sally");
    EXPECT_EQ(a, 33);
}

TEST(ScanTest, ZeroTemplateArgumentsWithSameText) {
    auto res_ok = stdx::scan<>("same text", "same text");
    ASSERT_TRUE(res_ok.has_value());
    EXPECT_EQ(res_ok->values(), std::tuple<>{});
}

TEST(ScanTest, ZeroTemplateArgumentsWithDiffText) {
    auto res_fail = stdx::scan<>("same text", "other text");
    EXPECT_FALSE(res_fail.has_value());
}

// ERROR CASES
TEST(ScanErrorTest, NegativeValueForUnsignedInteger) {
    auto res = stdx::scan<unsigned int>("count=-1", "count={%u}");
    ASSERT_FALSE(res.has_value());
    EXPECT_FALSE(res.error().message.empty());
}

TEST(ScanErrorTest, MismatchedSpecifiers) {
    auto res_float_int = stdx::scan<int>("val=10", "val={%f}");
    EXPECT_FALSE(res_float_int.has_value());

    auto res_int_str = stdx::scan<std::string>("val=123", "val={%d}");
    EXPECT_FALSE(res_int_str.has_value());
}

TEST(ScanErrorTest, InvalidSpecifier) {
    auto res1 = stdx::scan<int>("val=10", "val={%x}");
    EXPECT_FALSE(res1.has_value());

    auto res2 = stdx::scan<int>("val=10", "val={abc}");
    EXPECT_FALSE(res2.has_value());
}

TEST(ScanErrorTest, WrongNumberFormat) {
    auto res = stdx::scan<int>("id=42abc;", "id={%d};");
    ASSERT_FALSE(res.has_value());
}

TEST(ScanErrorTest, EmptyPlaceholder) {
    auto res = stdx::scan<std::string>("name=;", "name={%s};");
    ASSERT_FALSE(res.has_value());
}

TEST(ScanErrorTest, UnformattedTextMismatch) {
    auto res = stdx::scan<int>("User: 10", "Admin: {%d}");
    ASSERT_FALSE(res.has_value());
}

TEST(ScanErrorTest, WrongTemplateTypesCount) {
    auto res_less = stdx::scan<int>("1, 2", "{}, {}");
    EXPECT_FALSE(res_less.has_value());
}

TEST(ScanErrorTest, WrongTemplateTypesCount2) {
    auto res_more = stdx::scan<int, int>("1", "{}");
    EXPECT_FALSE(res_more.has_value());
}

TEST(ScanErrorTest, WrongTemplateTypesCount3) {
    auto res_zero = stdx::scan<>("1", "{}");
    EXPECT_FALSE(res_zero.has_value());
}

TEST(ScanErrorTest, UnsupportedTypeBool) {
    auto res_bool = stdx::scan<bool>("flag=1", "flag={}");
    EXPECT_FALSE(res_bool.has_value());
}

TEST(ScanErrorTest, SupportedTypes) {
    // Allowed
    static_assert(ScanAvailable<>);
    static_assert(ScanAvailable<int>);
    static_assert(ScanAvailable<const int>);
    static_assert(ScanAvailable<volatile double>);
    static_assert(ScanAvailable<std::string>);
    static_assert(ScanAvailable<const std::string_view>);
    static_assert(ScanAvailable<int, std::string, double>);

    // Disallowed
    static_assert(!ScanAvailable<int &>);
    static_assert(!ScanAvailable<const int &>);
    static_assert(!ScanAvailable<volatile int &>);
    static_assert(!ScanAvailable<std::string &>);
    static_assert(!ScanAvailable<int &&>);
    static_assert(!ScanAvailable<const std::string &>);
    static_assert(!ScanAvailable<std::string_view &>);
    static_assert(!ScanAvailable<int, std::string &>);
    static_assert(!ScanAvailable<const int &, double>);

    SUCCEED();
}