#include "difference_log.h"
#include "graph_comparison.h"
#include "record_values.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <array>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_oracle
{
namespace detail
{
void compare_results(std::vector<std::string>& differences, skeleton_solver::stepped_solve_result const& actual,
                     skeleton_solver::stepped_solve_result const& expected);
void compare_normalisations(std::vector<std::string>& differences, skeleton_solver::normalisation const& actual,
                            skeleton_solver::normalisation const& expected);
void compare_loop_map(std::vector<std::string>& differences, std::string const& place,
                      skeleton_solver::loop_map const& actual, skeleton_solver::loop_map const& expected);
void compare_diagnostic(std::vector<std::string>& differences, std::string const& place,
                        skeleton_solver::diagnostic const& actual, skeleton_solver::diagnostic const& expected);
void compare_causalities(std::vector<std::string>& differences, std::string const& place,
                         skeleton_solver::causality_detail const& actual,
                         skeleton_solver::causality_detail const& expected);
void compare_refusals(std::vector<std::string>& differences, skeleton_solver::input_refusal const& actual,
                      skeleton_solver::input_refusal const& expected);
[[nodiscard]] std::string_view name_outcome(skeleton_solver::stepped_solve_outcome const& outcome);

// The names of the alternatives of an id that is one of several kinds, in the order of the alternatives.
template <typename Id>
struct id_alternatives;

template <>
struct id_alternatives<std::variant<skeleton_solver::edge_id, skeleton_solver::node_id>>
{
    static constexpr std::array<std::string_view, 2> names{"edge", "node"};
};

template <>
struct id_alternatives<std::variant<skeleton_solver::input_vertex_index, skeleton_solver::input_edge_index>>
{
    static constexpr std::array<std::string_view, 2> names{"vertex", "edge"};
};

template <typename Id>
[[nodiscard]] std::string name_alternative(std::optional<Id> const& id)
{
    return id ? std::string{id_alternatives<Id>::names[id->index()]} : std::string{"-"};
}

template <typename Id>
[[nodiscard]] std::optional<int> find_id_value(std::optional<Id> const& id)
{
    return id ? std::optional<int>{get_value(*id)} : std::nullopt;
}

// An id that is either of several kinds: the kind by the name of its alternative, and then its value.
template <typename Id>
void compare_id(std::vector<std::string>& differences, std::string const& place, std::optional<Id> const& actual,
                std::optional<Id> const& expected)
{
    std::string const actual_kind = name_alternative(actual);
    std::string const expected_kind = name_alternative(expected);
    if (actual_kind != expected_kind)
    {
        record_difference(differences, name_field(place, "kind"), actual_kind, expected_kind);
    }
    compare_value(differences, place, find_id_value(actual), find_id_value(expected));
}
}

std::vector<std::string> find_outcome_differences(skeleton_solver::stepped_solve_outcome const& actual,
                                                  case_record const& expected)
{
    std::vector<std::string> differences;
    bool const is_actual_solved = std::holds_alternative<skeleton_solver::stepped_solve_result>(actual);
    bool const is_expected_solved = std::holds_alternative<skeleton_solver::stepped_solve_result>(expected.outcome);
    if (is_actual_solved && is_expected_solved)
    {
        detail::compare_results(differences, std::get<skeleton_solver::stepped_solve_result>(actual),
                                std::get<skeleton_solver::stepped_solve_result>(expected.outcome));
    }
    else if (!is_actual_solved && !is_expected_solved)
    {
        detail::compare_refusals(differences, std::get<skeleton_solver::input_refusal>(actual),
                                 std::get<skeleton_solver::input_refusal>(expected.outcome));
    }
    else
    {
        detail::record_difference(differences, "outcome", std::string{detail::name_outcome(actual)},
                                  std::string{detail::name_outcome(expected.outcome)});
    }
    return differences;
}

namespace detail
{
void compare_results(std::vector<std::string>& differences, skeleton_solver::stepped_solve_result const& actual,
                     skeleton_solver::stepped_solve_result const& expected)
{
    compare_value(differences, "complete", actual.result.complete, expected.result.complete);
    compare_normalisations(differences, actual.result.normalisation, expected.result.normalisation);
    compare_each<compare_loop_map>(differences, "loop map", actual.result.loop_maps, expected.result.loop_maps);
    compare_each<compare_diagnostic>(differences, "diagnostic", actual.result.diagnostics, expected.result.diagnostics);
    compare_value(differences, "first failed snapshot", actual.first_failed_snapshot, expected.first_failed_snapshot);
    compare_each<compare_graphs>(differences, "snapshot", actual.snapshots, expected.snapshots);
    compare_graphs(differences, "result graph", actual.result.graph, expected.result.graph);
}

void compare_normalisations(std::vector<std::string>& differences, skeleton_solver::normalisation const& actual,
                            skeleton_solver::normalisation const& expected)
{
    compare_points(differences, "normalisation centre", actual.centre, expected.centre);
    compare_value(differences, "normalisation to_unit_scale", actual.to_unit_scale, expected.to_unit_scale);
    compare_value(differences, "normalisation from_unit_scale", actual.from_unit_scale, expected.from_unit_scale);
    compare_value(differences, "normalisation degenerate_extent", actual.degenerate_extent, expected.degenerate_extent);
}

void compare_loop_map(std::vector<std::string>& differences, std::string const& place,
                      skeleton_solver::loop_map const& actual, skeleton_solver::loop_map const& expected)
{
    compare_values(differences, name_field(place, "vertex_to_node"), actual.vertex_to_node, expected.vertex_to_node);
    compare_values(differences, name_field(place, "edge_to_edge"), actual.edge_to_edge, expected.edge_to_edge);
    compare_value(differences, name_field(place, "reversed"), actual.reversed, expected.reversed);
}

void compare_diagnostic(std::vector<std::string>& differences, std::string const& place,
                        skeleton_solver::diagnostic const& actual, skeleton_solver::diagnostic const& expected)
{
    compare_value(differences, name_field(place, "kind"), actual.kind, expected.kind);
    bool const is_shared = actual.causality.has_value() == expected.causality.has_value();
    if (!is_shared)
    {
        record_difference(differences, name_field(place, "causality"), actual.causality ? "present" : "-",
                          expected.causality ? "present" : "-");
    }
    else if (actual.causality)
    {
        compare_causalities(differences, place, *actual.causality, *expected.causality);
    }
}

void compare_causalities(std::vector<std::string>& differences, std::string const& place,
                         skeleton_solver::causality_detail const& actual,
                         skeleton_solver::causality_detail const& expected)
{
    compare_value(differences, name_field(place, "oracle"), actual.oracle, expected.oracle);
    compare_id(differences, name_field(place, "element"), std::optional{actual.element_id},
               std::optional{expected.element_id});
    compare_value(differences, name_field(place, "magnitude"), actual.magnitude, expected.magnitude);
}

void compare_refusals(std::vector<std::string>& differences, skeleton_solver::input_refusal const& actual,
                      skeleton_solver::input_refusal const& expected)
{
    compare_value(differences, "refusal kind", actual.kind, expected.kind);
    compare_value(differences, "refusal loop", actual.loop, expected.loop);
    compare_id(differences, "refusal index", actual.index, expected.index);
}

std::string_view name_outcome(skeleton_solver::stepped_solve_outcome const& outcome)
{
    return std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome) ? "solved" : "refused";
}
}
}
