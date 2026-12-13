#pragma once

#include <string>
#include <tuple>

namespace stdx::details {

struct scan_error {
    std::string message;
};

template <typename... Ts>
struct scan_result {
    std::tuple<Ts...> result;
    scan_error error;

    // lvalue
    constexpr std::tuple<Ts...> &values() & noexcept { return result; }
    // const lvalue
    constexpr const std::tuple<Ts...> &values() const & noexcept { return result; }
    // rvalue
    constexpr std::tuple<Ts...> &&values() && noexcept { return std::move(result); }
};

}  // namespace stdx::details
