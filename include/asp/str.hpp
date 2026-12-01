#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <type_traits>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <fmt/format.h>

// String utilities, all locale-independent and ASCII-only. For splitting, lines and joining, see `asp::iter`.
namespace asp::str {

template <class C>
concept CharType = std::same_as<C, char> || std::same_as<C, wchar_t> || std::same_as<C, char8_t> ||
                   std::same_as<C, char16_t> || std::same_as<C, char32_t>;

// Replacements for the `<cctype>` functions, safe to use with a negative `char`.

template <CharType C> constexpr bool isSpace(C c) noexcept {
    return c == C(' ') || (c >= C('\t') && c <= C('\r'));
}
template <CharType C> constexpr bool isDigit(C c) noexcept {
    return c >= C('0') && c <= C('9');
}
template <CharType C> constexpr bool isUpper(C c) noexcept {
    return c >= C('A') && c <= C('Z');
}
template <CharType C> constexpr bool isLower(C c) noexcept {
    return c >= C('a') && c <= C('z');
}

template <CharType C> constexpr bool isAlpha(C c) noexcept {
    return isUpper(c) || isLower(c);
}
template <CharType C> constexpr bool isAlnum(C c) noexcept {
    return isAlpha(c) || isDigit(c);
}

template <CharType C> constexpr bool isHexDigit(C c) noexcept {
    return isDigit(c) || (c >= C('a') && c <= C('f')) || (c >= C('A') && c <= C('F'));
}

template <CharType C> constexpr bool isPunct(C c) noexcept {
    return c > C(' ') && c < C(0x7f) && !isAlnum(c);
}

template <CharType C> constexpr C toLower(C c) noexcept {
    return isUpper(c) ? C(c + (C('a') - C('A'))) : c;
}
template <CharType C> constexpr C toUpper(C c) noexcept {
    return isLower(c) ? C(c - (C('a') - C('A'))) : c;
}

template <CharType C> constexpr bool isAscii(C c) noexcept {
    return std::make_unsigned_t<C>(c) < 0x80;
}

/// Checks whether every byte is ASCII. Returns `true` for empty strings.
constexpr bool isAscii(std::string_view s) noexcept {
    return std::ranges::all_of(s, [](char c) { return isAscii(c); });
}

namespace detail {
    template <typename T>
    void append(std::string& out, const T& p) {
        if constexpr (fmt::is_formattable<T>::value) {
            fmt::format_to(std::back_inserter(out), "{}", p);
        } else if constexpr (std::is_convertible_v<const T&, std::string_view>) {
            std::string_view sv(p);
            if (!sv.empty()) {
                out.append(sv.data(), sv.size());
            }
        } else {
            static_assert(!std::is_same_v<T, T>, "strCat: type is neither formattable with fmt nor convertible to string_view");
        }
    }

    template <typename T>
    size_t appendSize(const T& p) {
        if constexpr (std::is_convertible_v<const T&, std::string_view>) {
            return std::string_view(p).size();
        } else {
            return 0;
        }
    }
}

constexpr std::string_view trimStart(std::string_view s) noexcept {
    while (!s.empty() && isSpace(s.front())) {
        s.remove_prefix(1);
    }
    return s;
}

constexpr std::string_view trimEnd(std::string_view s) noexcept {
    while (!s.empty() && isSpace(s.back())) {
        s.remove_suffix(1);
    }
    return s;
}

constexpr std::string_view trim(std::string_view s) noexcept {
    return trimStart(trimEnd(s));
}

constexpr bool isBlank(std::string_view s) noexcept {
    return trim(s).empty();
}

/// Removes leading bytes found in `chars`.
constexpr std::string_view trimStartAny(std::string_view s, std::string_view chars) noexcept {
    size_t pos = s.find_first_not_of(chars);
    return pos == std::string_view::npos ? std::string_view{} : s.substr(pos);
}

constexpr std::string_view trimEndAny(std::string_view s, std::string_view chars) noexcept {
    size_t pos = s.find_last_not_of(chars);
    return pos == std::string_view::npos ? std::string_view{} : s.substr(0, pos + 1);
}

constexpr std::string_view trimAny(std::string_view s, std::string_view chars) noexcept {
    return trimStartAny(trimEndAny(s, chars), chars);
}

/// Returns the part after `prefix`, or an empty view if it doesn't match. Empty `prefix` matches.
constexpr std::string_view stripPrefix(std::string_view s, std::string_view prefix) noexcept {
    if (!s.starts_with(prefix)) {
        return {};
    }
    return s.substr(prefix.size());
}

/// Returns the part before `suffix`, or an empty view if it doesn't match.
constexpr std::string_view stripSuffix(std::string_view s, std::string_view suffix) noexcept {
    if (!s.ends_with(suffix)) {
        return {};
    }
    return s.substr(0, s.size() - suffix.size());
}

/// Splits at the first `delim` and drops it. Returns `std::nullopt` if there is none.
constexpr std::optional<std::pair<std::string_view, std::string_view>> splitOnce(std::string_view s, std::string_view delim) noexcept {
    size_t pos = s.find(delim);
    if (pos == std::string_view::npos) {
        return std::nullopt;
    }
    return std::pair{s.substr(0, pos), s.substr(pos + delim.size())};
}

constexpr std::optional<std::pair<std::string_view, std::string_view>> rsplitOnce(std::string_view s, std::string_view delim) noexcept {
    size_t pos = s.rfind(delim);
    if (pos == std::string_view::npos) {
        return std::nullopt;
    }
    return std::pair{s.substr(0, pos), s.substr(pos + delim.size())};
}

/// Replaces every occurrence of `from` with `to`.
inline std::string replaceAll(std::string_view s, std::string_view from, std::string_view to) {
    if (from.empty()) {
        return std::string(s);
    }
    std::string out;
    size_t pos;

    while ((pos = s.find(from)) != std::string_view::npos) {
        out += s.substr(0, pos);
        out += to;
        s.remove_prefix(pos + from.size());
    }

    out += s;
    return out;
}

/// Replaces at most `count` occurrences of `from` with `to`.
inline std::string replaceN(std::string_view s, std::string_view from, std::string_view to, size_t count) {
    if (from.empty() || count == 0) {
        return std::string(s);
    }
    std::string out;
    size_t pos;

    while (count > 0 && (pos = s.find(from)) != std::string_view::npos) {
        out += s.substr(0, pos);
        out += to;
        s.remove_prefix(pos + from.size());
        --count;
    }

    out += s;
    return out;
}

inline std::string replaceFirst(std::string_view s, std::string_view from, std::string_view to) {
    return replaceN(s, from, to, 1);
}

inline std::string toLower(std::string_view s) {
    std::string out(s);
    std::ranges::transform(out, out.begin(), [](char c) { return toLower(c); });
    return out;
}

inline std::string toUpper(std::string_view s) {
    std::string out(s);
    std::ranges::transform(out, out.begin(), [](char c) { return toUpper(c); });
    return out;
}

namespace detail {
inline std::string caseConvert(std::string_view s, std::string_view separator, bool upperFirst) {
    std::string out;
    out.reserve(s.size() + (separator.size() * (s.size() / 2)));

    bool firstWord = true;
    size_t i = 0;
    while (i < s.size()) {
        if (!isAlnum(s[i])) {
            ++i;
            continue;
        }

        if (!firstWord) {
            out.append(separator);
        }
        firstWord = false;

        bool prevLower = false;
        bool firstChar = true;
        while (i < s.size() && isAlnum(s[i])) {
            if (!firstChar && isUpper(s[i]) &&
                (prevLower || (i + 1 < s.size() && isLower(s[i + 1])))) {
                break;
            }
            char c = s[i];
            out.push_back((firstChar && upperFirst) ? toUpper(c) : toLower(c));
            firstChar = false;
            prevLower = isLower(c);
            ++i;
        }
    }

    return out;
}
}

inline std::string toSnakeCase(std::string_view s) {
    return detail::caseConvert(s, "_", false);
}

inline std::string toKebabCase(std::string_view s) {
    return detail::caseConvert(s, "-", false);
}

inline std::string toPascalCase(std::string_view s) {
    return detail::caseConvert(s, "", true);
}

inline std::string toCamelCase(std::string_view s) {
    auto out = detail::caseConvert(s, "", true);
    if (!out.empty()) {
        out[0] = toLower(out[0]);
    }
    return out;
}

constexpr bool equalsIgnoreCase(std::string_view a, std::string_view b) noexcept {
    return std::ranges::equal(a, b, [](char x, char y) { return toLower(x) == toLower(y); });
}

/// Escapes non-printable bytes into readable text.
inline std::string escapeDefault(std::string_view s) {
    std::string out;
    out.reserve(s.size() * 4);

    for (unsigned char c : s) {
        switch (c) {
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            case '\\': out += "\\\\"; break;
            case '"': out += "\\\""; break;
            case '\'': out += "\\'"; break;
            default:
                if (c >= 0x20 && c < 0x7f) {
                    out += char(c);
                } else {
                    fmt::format_to(std::back_inserter(out), "\\x{:02x}", c);
                }
        }
    }

    return out;
}

/// Numbers and other non-strings go through `fmt`.
template <typename... Ts>
std::string strCat(const Ts&... parts) {
    std::string out;
    out.reserve((detail::appendSize(parts) + ... + 0));
    (detail::append(out, parts), ...);
    return out;
}

constexpr bool contains(std::string_view s, std::string_view needle, size_t from = 0) noexcept {
    return s.find(needle, from) != std::string_view::npos;
}

/// Counts non-overlapping occurrences of `needle`. Empty `needle` yields 0.
constexpr size_t count(std::string_view s, std::string_view needle) noexcept {
    if (needle.empty()) {
        return 0;
    }
    size_t n = 0;
    size_t pos = 0;
    while ((pos = s.find(needle, pos)) != std::string_view::npos) {
        ++n;
        pos += needle.size();
    }
    return n;
}

/// Like `std::string_view::find`, but returns `std::nullopt` instead of `npos`.
constexpr std::optional<size_t> find(std::string_view s, std::string_view needle, size_t from = 0) noexcept {
    size_t p = s.find(needle, from);
    return p == std::string_view::npos ? std::nullopt : std::optional{p};
}

/// Like `std::string_view::rfind`, but returns `std::nullopt` instead of `npos`.
constexpr std::optional<size_t> rfind(std::string_view s, std::string_view needle, size_t from = std::string_view::npos) noexcept {
    size_t p = s.rfind(needle, from);
    return p == std::string_view::npos ? std::nullopt : std::optional{p};
}

constexpr std::optional<size_t> findAnyOf(std::string_view s, std::string_view chars, size_t from = 0) noexcept {
    size_t p = s.find_first_of(chars, from);
    return p == std::string_view::npos ? std::nullopt : std::optional{p};
}

/// Like `findAnyOf`, but for bytes not in `chars`. Empty `chars` matches index 0.
constexpr std::optional<size_t> findNotAnyOf(std::string_view s, std::string_view chars, size_t from = 0) noexcept {
    size_t p = s.find_first_not_of(chars, from);
    return p == std::string_view::npos ? std::nullopt : std::optional{p};
}

/// Returns the part of the string in `[start, end)`. Out of range indices are clamped, and negative ones count from the end like in Python.
constexpr std::string_view slice(std::string_view s, ptrdiff_t start, ptrdiff_t end = std::numeric_limits<ptrdiff_t>::max()) noexcept {
    auto n = ptrdiff_t(s.size());
    auto fix = [n](ptrdiff_t i) { return i < 0 ? (i < -n ? ptrdiff_t(0) : std::clamp(i + n, ptrdiff_t(0), n)) : std::clamp(i, ptrdiff_t(0), n); };

    start = fix(start);
    end = fix(end);

    return start >= end ? std::string_view{} : s.substr(start, end - start);
}

/// Shortens `s` to at most `maxLength` bytes, appending `ellipsis` when shortened.
inline std::string shorten(std::string_view s, size_t maxLength, std::string_view ellipsis = "...") {
    if (s.size() <= maxLength) {
        return std::string(s);
    }
    if (maxLength <= ellipsis.size()) {
        return std::string(ellipsis.substr(0, maxLength));
    }
    std::string out;
    out.reserve(maxLength);
    out.append(s.substr(0, maxLength - ellipsis.size()));
    out.append(ellipsis);
    return out;
}

}
