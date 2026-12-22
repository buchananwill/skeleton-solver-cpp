#pragma once

#include <cstddef>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>

namespace skeleton_solver_tests
{
template <typename To>
void accept(To);

template <typename To, typename From>
concept list_initialises = requires(From& from) { accept<To>({from}); } || requires(From const& from) {
    accept<To>({from});
} || requires { accept<To>({std::declval<From>()}); };

template <typename From, typename To>
inline constexpr bool is_exempt = false;

namespace detail
{
template <typename Type>
struct field_types;

template <typename Fields, std::size_t From, std::size_t To>
constexpr bool is_pair_clear()
{
    using from_type = std::remove_cvref_t<std::tuple_element_t<From, Fields>>;
    using to_type = std::remove_cvref_t<std::tuple_element_t<To, Fields>>;
    bool const is_other_field = From != To;
    return !is_other_field || is_exempt<from_type, to_type> || !list_initialises<to_type, from_type>;
}

template <typename Fields, std::size_t Count, std::size_t... Pairs>
constexpr bool are_pairs_clear(std::index_sequence<Pairs...>)
{
    return (is_pair_clear<Fields, Pairs / Count, Pairs % Count>() && ...);
}

template <typename Result, typename... Parameters>
std::tuple<Parameters...> parameter_tuple(std::type_identity<Result(Parameters...)>);

template <typename Result, typename... Parameters>
std::tuple<Parameters...> parameter_tuple(std::type_identity<Result(Parameters...) noexcept>);

template <typename Result, typename Class, typename... Parameters>
std::tuple<Parameters...> parameter_tuple(std::type_identity<Result (Class::*)(Parameters...)>);
}

template <typename Signature>
using parameters_of = decltype(detail::parameter_tuple(std::type_identity<Signature>{}));

template <typename Fields>
constexpr bool are_all_pairs_clear()
{
    constexpr std::size_t count = std::tuple_size_v<Fields>;
    return detail::are_pairs_clear<Fields, count>(std::make_index_sequence<count * count>{});
}
}

#define SKELETON_SOLVER_CHECK_FIELDS(Type, ...)                                                                        \
    template <>                                                                                                        \
    struct skeleton_solver_tests::detail::field_types<Type>                                                            \
    {                                                                                                                  \
        static auto tie_fields(Type& object)                                                                           \
        {                                                                                                              \
            auto& [__VA_ARGS__] = object;                                                                              \
            return std::tie(__VA_ARGS__);                                                                              \
        }                                                                                                              \
    };                                                                                                                 \
    static_assert(                                                                                                     \
        skeleton_solver_tests::are_all_pairs_clear<                                                                    \
            decltype(skeleton_solver_tests::detail::field_types<Type>::tie_fields(std::declval<Type&>()))>(),          \
        "accidental type pun")

#define SKELETON_SOLVER_CHECK_PARAMETERS(...)                                                                          \
    static_assert(skeleton_solver_tests::are_all_pairs_clear<skeleton_solver_tests::parameters_of<__VA_ARGS__>>(),     \
                  "accidental type pun")

using pun_check_own_fields = std::pair<std::string, int>;

SKELETON_SOLVER_CHECK_FIELDS(pun_check_own_fields, first, second);
SKELETON_SOLVER_CHECK_PARAMETERS(void(std::string, int));
