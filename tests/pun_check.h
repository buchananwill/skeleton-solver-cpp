#pragma once

#include <skeleton_solver/strong_value.h>

#include <cstddef>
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

template <typename Owner, std::size_t From, std::size_t To>
inline constexpr bool is_exempt = false;

namespace detail
{
template <typename Owner, typename Fields, std::size_t From, std::size_t To>
constexpr bool is_pair_clear()
{
    using from_type = std::remove_cvref_t<std::tuple_element_t<From, Fields>>;
    using to_type = std::remove_cvref_t<std::tuple_element_t<To, Fields>>;
    bool const is_other_field = From != To;
    return !is_other_field || is_exempt<Owner, From, To> || !list_initialises<to_type, from_type>;
}

template <typename Owner, typename Fields, std::size_t Count, std::size_t... Pairs>
constexpr bool are_pairs_clear(std::index_sequence<Pairs...>)
{
    return (is_pair_clear<Owner, Fields, Pairs / Count, Pairs % Count>() && ...);
}

template <typename Result, typename... Parameters>
std::tuple<Parameters...> parameter_tuple(std::type_identity<Result(Parameters...)>);

template <typename Result, typename... Parameters>
std::tuple<Parameters...> parameter_tuple(std::type_identity<Result(Parameters...) noexcept>);
}

template <typename Owner, typename Fields>
constexpr bool check_all_pairs()
{
    constexpr std::size_t count = std::tuple_size_v<Fields>;
    return detail::are_pairs_clear<Owner, Fields, count>(std::make_index_sequence<count * count>{});
}
}

#define SKELETON_SOLVER_CHECK_FIELDS(Type, ...)                                                                        \
    static_assert(skeleton_solver_tests::check_all_pairs<Type, decltype([](Type& skeleton_solver_pun_object) {         \
                                                             auto& [__VA_ARGS__] = skeleton_solver_pun_object;         \
                                                             return std::tie(__VA_ARGS__);                             \
                                                         }(std::declval<Type&>()))>(),                                 \
                  "accidental type pun")

#define SKELETON_SOLVER_CHECK_PARAMETERS(Function)                                                                     \
    static_assert(skeleton_solver_tests::check_all_pairs<decltype(Function),                                           \
                                                         decltype(skeleton_solver_tests::detail::parameter_tuple(      \
                                                             std::type_identity<decltype(Function)>{}))>(),            \
                  "accidental type pun")

namespace skeleton_solver_tests
{
using pun_check_own_count = skeleton_solver::strong_value<struct pun_check_own_count_tag, int>;
using pun_check_own_index = skeleton_solver::strong_value<struct pun_check_own_index_tag, int>;

struct pun_check_own_type
{
    pun_check_own_count count;
    pun_check_own_index index;
};

void pun_check_own_function(pun_check_own_count count, pun_check_own_index index);

SKELETON_SOLVER_CHECK_FIELDS(pun_check_own_type, count, index);
SKELETON_SOLVER_CHECK_PARAMETERS(pun_check_own_function);
}
