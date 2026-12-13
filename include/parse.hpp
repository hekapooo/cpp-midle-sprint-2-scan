#pragma once

#include <charconv>
#include <concepts>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

#include "types.hpp"

namespace stdx::details {

template <typename T>
concept SignedIntType =
    !std::is_reference_v<T> &&
    (std::same_as<std::remove_cv_t<T>, std::int8_t> || std::same_as<std::remove_cv_t<T>, std::int16_t> ||
     std::same_as<std::remove_cv_t<T>, std::int32_t> || std::same_as<std::remove_cv_t<T>, std::int64_t>);

template <typename T>
concept UnsignedIntType =
    !std::is_reference_v<T> &&
    (std::same_as<std::remove_cv_t<T>, std::uint8_t> || std::same_as<std::remove_cv_t<T>, std::uint16_t> ||
     std::same_as<std::remove_cv_t<T>, std::uint32_t> || std::same_as<std::remove_cv_t<T>, std::uint64_t>);

template <typename T>
concept FloatType =
    !std::is_reference_v<T> && (std::same_as<std::remove_cv_t<T>, float> || std::same_as<std::remove_cv_t<T>, double>);

template <typename T>
concept StringType = !std::is_reference_v<T> && (std::same_as<std::remove_cv_t<T>, std::string> ||
                                                 std::same_as<std::remove_cv_t<T>, std::string_view>);

// Digitals
template <typename T>
    requires(SignedIntType<T> || UnsignedIntType<T> || FloatType<T>)
std::expected<T, scan_error> parse_value(std::string_view input) {
    std::remove_cv_t<T> value{};
    auto [ptr, ec] = std::from_chars(input.data(), input.data() + input.size(), value);
    if (ec != std::errc{} || ptr != input.data() + input.size()) {
        return std::unexpected(scan_error{"Failed to parse numeric value"});
    }

    return value;
}

// String
template <typename T>
    requires(StringType<T>)
std::expected<T, scan_error> parse_value(std::string_view input) {
    return std::remove_cv_t<T>{input};
}

template <typename T>
std::expected<T, scan_error> parse_value_with_format(std::string_view input, std::string_view fmt) {
    if (input.empty()) {
        return std::unexpected(scan_error{"Input placeholder is empty!"});
    }

    if constexpr (SignedIntType<T>) {
        if (!fmt.empty() && fmt != "%d") {
            return std::unexpected(scan_error{"Invalid format specifier for signed integer!"});
        }
        return parse_value<T>(input);
    } else if constexpr (UnsignedIntType<T>) {
        if (!fmt.empty() && fmt != "%u") {
            return std::unexpected(scan_error{"Invalid format specifier for unsigned integer!"});
        }
        return parse_value<T>(input);
    } else if constexpr (FloatType<T>) {
        if (!fmt.empty() && fmt != "%f") {
            return std::unexpected(scan_error{"Invalid format specifier for floating point!"});
        }
        return parse_value<T>(input);
    } else if constexpr (StringType<T>) {
        if (!fmt.empty() && fmt != "%s") {
            return std::unexpected(scan_error{"Invalid format specifier for string"});
        }
        return parse_value<T>(input);
    } else {
        return std::unexpected(scan_error{"Unsupported type!"});
    }
}

// Функция для проверки корректности входных данных и выделения из обеих строк интересующих данных для парсинга
template <typename... Ts>
std::expected<std::pair<std::vector<std::string_view>, std::vector<std::string_view>>, scan_error>
parse_sources(std::string_view input, std::string_view format) {
    std::vector<std::string_view> format_parts;  // Части формата между {}
    std::vector<std::string_view> input_parts;
    size_t start = 0;
    while (true) {
        size_t open = format.find('{', start);
        if (open == std::string_view::npos) {
            break;
        }
        size_t close = format.find('}', open);
        if (close == std::string_view::npos) {
            break;
        }

        // Если между предыдущей } и текущей { есть текст,
        // проверяем его наличие во входной строке
        if (open > start) {
            std::string_view between = format.substr(start, open - start);
            auto pos = input.find(between);
            if (input.size() < between.size() || pos == std::string_view::npos) {
                return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
            }
            if (start != 0) {
                input_parts.emplace_back(input.substr(0, pos));
            }

            input = input.substr(pos + between.size());
        }

        // Сохраняем спецификатор формата (то, что между {})
        format_parts.push_back(format.substr(open + 1, close - open - 1));
        start = close + 1;
    }

    // Проверяем оставшийся текст после последней }
    if (start < format.size()) {
        std::string_view remaining_format = format.substr(start);
        auto pos = input.find(remaining_format);
        if (input.size() < remaining_format.size() || pos == std::string_view::npos) {
            return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
        }
        input_parts.emplace_back(input.substr(0, pos));
        input = input.substr(pos + remaining_format.size());
    } else {
        input_parts.emplace_back(input);
    }
    return std::pair{format_parts, input_parts};
}

}  // namespace stdx::details