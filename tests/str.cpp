#include <asp/str.hpp>
#include <gtest/gtest.h>
#include <limits>

using namespace asp::str;

TEST(StrTest, Trim) {
    EXPECT_EQ(trim("  \t hi there\n"), "hi there");
    EXPECT_EQ(trimStart("  x "), "x ");
    EXPECT_EQ(trimEnd("  x "), "  x");
    EXPECT_EQ(trim("   "), "");
}

TEST(StrTest, Strip) {
    EXPECT_EQ(stripPrefix("foobar", "foo"), "bar");
    EXPECT_EQ(stripPrefix("foobar", "bar"), "");
    EXPECT_EQ(stripSuffix("foobar", "bar"), "foo");
    EXPECT_EQ(stripSuffix("foobar", "foo"), "");
}

TEST(StrTest, SplitOnce) {
    auto r = splitOnce("k=v=w", "=");
    ASSERT_TRUE(r);
    EXPECT_EQ(r->first, "k");
    EXPECT_EQ(r->second, "v=w");
    EXPECT_FALSE(splitOnce("kv", "="));
}

TEST(StrTest, RSplitOnce) {
    auto r = rsplitOnce("a/b/c", "/");
    ASSERT_TRUE(r);
    EXPECT_EQ(r->first, "a/b");
    EXPECT_EQ(r->second, "c");
    EXPECT_FALSE(rsplitOnce("abc", "/"));
}

TEST(StrTest, TrimAny) {
    EXPECT_EQ(trimAny("--a-b--", "-"), "a-b");
    EXPECT_EQ(trimStartAny("xyhixy", "xy"), "hixy");
    EXPECT_EQ(trimEndAny("xyhixy", "xy"), "xyhi");
    EXPECT_EQ(trimAny("xyxy", "xy"), "");
    EXPECT_EQ(trimAny("abc", ""), "abc");
}

TEST(StrTest, Replace) {
    EXPECT_EQ(replaceAll("aaa", "aa", "b"), "ba");
    EXPECT_EQ(replaceAll("abc", "", "x"), "abc");
}

TEST(StrTest, Case) {
    EXPECT_EQ(toLower("HeLLo"), "hello");
    EXPECT_EQ(toUpper("HeLLo"), "HELLO");
    EXPECT_TRUE(equalsIgnoreCase("Hello", "hELLO"));
    EXPECT_FALSE(equalsIgnoreCase("Hello", "Hell"));
}

TEST(StrTest, CatFindSlice) {
    EXPECT_EQ(strCat("a", std::string("b"), std::string_view("c")), "abc");
    EXPECT_EQ(strCat("n=", 5, ' ', 1.5), "n=5 1.5");
    EXPECT_TRUE(contains("hello", "ell"));
    EXPECT_FALSE(contains("hello", "ell", 3));
    EXPECT_TRUE(contains("abc", ""));
    EXPECT_EQ(find("abcabc", "c", 3), 5);
    EXPECT_FALSE(find("abc", "z"));
    EXPECT_EQ(findAnyOf("hello", "lo"), 2);
    EXPECT_EQ(findNotAnyOf("  x", " "), 2);
    EXPECT_EQ(slice("hello", 1, -1), "ell");
    EXPECT_EQ(slice("hello", -3), "llo");
    EXPECT_EQ(slice("hello", 4, 2), "");
    EXPECT_EQ(slice("hello", 0, 100), "hello");
    EXPECT_EQ(slice("hello", std::numeric_limits<ptrdiff_t>::min()), "hello");
    EXPECT_EQ(slice("hello", 0, std::numeric_limits<ptrdiff_t>::min()), "");
}

TEST(StrTest, LocaleFree) {
    EXPECT_FALSE(isAlpha(char(0xE9)));
    EXPECT_TRUE(isDigit('7') && !isDigit('a'));
    EXPECT_TRUE(isHexDigit('F') && !isHexDigit('g'));
    EXPECT_TRUE(isPunct('!') && !isPunct(' ') && !isPunct('a'));
    EXPECT_EQ(toUpper('z'), 'Z');
    EXPECT_EQ(toLower(char(0xC9)), char(0xC9));
    EXPECT_TRUE(isAscii("abc") && !isAscii("h\xC3\xA9"));
}

TEST(StrTest, WideChars) {
    EXPECT_TRUE(isDigit(L'7') && isDigit(u8'7') && isDigit(u'7') && isDigit(U'7'));
    EXPECT_FALSE(isDigit(U'٧'));
    EXPECT_FALSE(isAlpha(U'Ł'));
    EXPECT_EQ(toLower(U'Z'), U'z');
    EXPECT_EQ(toUpper(u'é'), u'é');
    EXPECT_TRUE(isAscii(U'a') && !isAscii(U'Ł') && !isAscii(char(-1)));
}

TEST(StrTest, Count) {
    EXPECT_EQ(count("ababab", "ab"), 3);
    EXPECT_EQ(count("aaaa", "aa"), 2); // non-overlapping
    EXPECT_EQ(count("aaa", "aa"), 1);
    EXPECT_EQ(count("abc", ""), 0);
    EXPECT_EQ(count("abc", "abcd"), 0);
}

TEST(StrTest, IsBlank) {
    EXPECT_TRUE(isBlank("  \t\n\v\f\r "));
    EXPECT_TRUE(isBlank(""));
    EXPECT_FALSE(isBlank(" x "));
    EXPECT_FALSE(isBlank(std::string_view("\0x", 1)));
}

TEST(StrTest, ReplaceFirstAndN) {
    EXPECT_EQ(replaceFirst("a-b-c", "-", "+"), "a+b-c");
    EXPECT_EQ(replaceFirst("abcabc", "abc", "X"), "Xabc");
    EXPECT_EQ(replaceFirst("abc", "x", "y"), "abc");
    EXPECT_EQ(replaceN("aaaa", "a", "b", 2), "bbaa");
    EXPECT_EQ(replaceN("abc", "", "x", 5), "abc");
}

TEST(StrTest, CaseConversion) {
    EXPECT_EQ(toSnakeCase("HTTPServer"), "http_server");
    EXPECT_EQ(toSnakeCase("hello world"), "hello_world");
    EXPECT_EQ(toSnakeCase("fooBar"), "foo_bar");
    EXPECT_EQ(toSnakeCase("HTTP"), "http");
    EXPECT_EQ(toSnakeCase(""), "");
    EXPECT_EQ(toSnakeCase("  hello   world  "), "hello_world");
    EXPECT_EQ(toKebabCase("HTTPServer"), "http-server");
    EXPECT_EQ(toPascalCase("http_server"), "HttpServer");
    EXPECT_EQ(toPascalCase("HTTPServer"), "HttpServer");
    EXPECT_EQ(toCamelCase("http_server"), "httpServer");
    EXPECT_EQ(toCamelCase("HTTPServer"), "httpServer");
    EXPECT_EQ(toCamelCase(""), "");
    EXPECT_EQ(toSnakeCase("XMLHTTPRequest"), "xmlhttp_request");
    EXPECT_EQ(toSnakeCase("myURLValue"), "my_url_value");
    EXPECT_EQ(toSnakeCase("foo2Bar"), "foo2_bar");
    EXPECT_EQ(toSnakeCase("foo-bar.baz"), "foo_bar_baz");
    EXPECT_EQ(toPascalCase("myURLValue"), "MyUrlValue");
    EXPECT_EQ(toCamelCase("myURLValue"), "myUrlValue");
}

TEST(StrTest, Shorten) {
    EXPECT_EQ(shorten("hello", 10), "hello");
    EXPECT_EQ(shorten("hello", 5), "hello");
    EXPECT_EQ(shorten("hello world", 8), "hello...");
    EXPECT_EQ(shorten("hello", 2), "..");
    EXPECT_EQ(shorten("hello", 0), "");
    EXPECT_EQ(shorten("hello world", 8, ""), "hello wo");
}

TEST(StrTest, EscapeDefault) {
    EXPECT_EQ(escapeDefault("a\nb\tc\\d\"e'f"), "a\\nb\\tc\\\\d\\\"e\\'f");
    EXPECT_EQ(escapeDefault(std::string_view("\x01\x7f\x80\xff", 4)), "\\x01\\x7f\\x80\\xff");
}

TEST(StrTest, RFind) {
    EXPECT_EQ(rfind("abab", "ab"), 2);
    EXPECT_EQ(rfind("abab", "ab", 1), 0);
    EXPECT_FALSE(rfind("abc", "z"));
}

TEST(StrTest, StrCatEmptyView) {
    EXPECT_EQ(strCat(std::string_view{}), "");
    EXPECT_EQ(strCat("a", std::string_view{}, "b"), "ab");
}

struct StringLike {
    std::string_view sv;
    operator std::string_view() const { return sv; }
};
struct FormattedLike {
    std::string_view sv;
    operator std::string_view() const { return sv; }
};

template <> struct fmt::formatter<FormattedLike> {
    constexpr auto parse(format_parse_context& ctx) { return ctx.begin(); }
    auto format(const FormattedLike& v, format_context& ctx) const {
        return fmt::format_to(ctx.out(), "[{}]", v.sv);
    }
};

TEST(StrTest, StrCatFormatters) {
    EXPECT_EQ(strCat(StringLike{"hi"}), "hi");
    EXPECT_EQ(strCat(FormattedLike{"hi"}), "[hi]");
}
