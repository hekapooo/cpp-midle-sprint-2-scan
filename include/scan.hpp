#pragma once

#include "parse.hpp"
#include "types.hpp"
#include <cstddef>
#include <expected>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace stdx {
namespace details {

// Base recursion case
template <std::size_t S = 0>
std::expected<std::tuple<>, details::scan_error> scan_one(const std::vector<std::string_view> &parts,
                                                          const std::vector<std::string_view> &formats) {
    return std::tuple<>{};
}

template <std::size_t S = 0, typename First, typename... Rest>
std::expected<std::tuple<First, Rest...>, details::scan_error> scan_one(const std::vector<std::string_view> &parts,
                                                                        const std::vector<std::string_view> &formats) {
    auto head = details::parse_value_with_format<First>(parts[S], formats[S]);
    if (!head) {
        return std::unexpected(std::move(head.error()));
    }

    auto tail = scan_one<S + 1, Rest...>(parts, formats);
    if (!tail) {
        return std::unexpected(std::move(tail.error()));
    }

    return std::tuple_cat(std::make_tuple(std::move(*head)), std::move(*tail));
}
}  // namespace details

template <typename... Ts>
    requires(!std::is_reference_v<Ts> && ...)
std::expected<details::scan_result<Ts...>, details::scan_error> scan(std::string_view input, std::string_view format) {

    auto parsed = details::parse_sources<Ts...>(input, format);
    if (!parsed) {
        return std::unexpected(std::move(parsed.error()));
    }

    const auto &[f_parts, i_parts] = *parsed;

    if constexpr (sizeof...(Ts) == 0) {
        if (!f_parts.empty()) {
            return std::unexpected(details::scan_error{"Placeholder count does not match template arguments count!"});
        }
        if (input != format) {
            return std::unexpected(details::scan_error{"Unformatted text in input and format string are different"});
        }
        return details::scan_result<>{};
    } else {
        if (sizeof...(Ts) != f_parts.size() || sizeof...(Ts) != i_parts.size()) {
            return std::unexpected(details::scan_error{"Placeholder count does not match template arguments count!"});
        }

        // Recursion parsing one by one
        auto parsed_tuple = details::scan_one<0, Ts...>(i_parts, f_parts);
        if (!parsed_tuple) {
            return std::unexpected(std::move(parsed_tuple.error()));
        }

        return details::scan_result<Ts...>{std::move(*parsed_tuple)};
    }
}

}  // namespace stdx
