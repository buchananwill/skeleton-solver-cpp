#include "graph_comparison.h"
#include "record_values.h"
#include "recorded_reading.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <skeleton_solver_oracle/value_comparison.h>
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
void compare_normalisations(std::vector<std::string>& differences, skeleton_solver::normalisation actual,
                            skeleton_solver::normalisation expected);
void compare_loop_map(std::vector<std::string>& differences, difference_place const& place,
                      skeleton_solver::loop_map const& actual, skeleton_solver::loop_map const& expected);
void compare_diagnostic(std::vector<std::string>& differences, difference_place const& place,
                        skeleton_solver::diagnostic const& actual, skeleton_solver::diagnostic const& expected);
void compare_causalities(std::vector<std::string>& differences, difference_place const& place,
                         skeleton_solver::causality_detail actual, skeleton_solver::causality_detail expected);
void compare_refusals(std::vector<std::string>& differences, skeleton_solver::input_refusal const& actual,
                      skeleton_solver::input_refusal const& expected);
[[nodiscard]] std::string_view name_outcome(skeleton_solver::stepped_solve_outcome const& outcome);

// The word for what each of an id's kinds is of.
[[nodiscard]] std::string_view name_id(skeleton_solver::edge_id id);
[[nodiscard]] std::string_view name_id(skeleton_solver::node_id id);
[[nodiscard]] std::string_view name_id(skeleton_solver::input_vertex_index id);
[[nodiscard]] std::string_view name_id(skeleton_solver::input_edge_index id);
template <typename Id>
[[nodiscard]] std::string name_alternative(std::optional<Id> id);
template <typename Id>
[[nodiscard]] std::optional<int> find_id_value(std::optional<Id> id);
template <typename Id>
void compare_id(std::vector<std::string>& differences, difference_place const& place, std::optional<Id> actual,
                std::optional<Id> expected);
}

std::vector<std::string> find_outcome_differences(skeleton_solver::stepped_solve_outcome const& actual,
                                                  case_record const& expected)
{
    std::vector<std::string> differences;
    bool const is_actual_solved = std::holds_alternative<skeleton_solver::stepped_solve_result>(actual);
    bool const is_expected_solved = std::holds_alternative<skeleton_solver::stepped_solve_result>(expected.outcome);
    if (is_actual_solved && is_expected_solved)
    {
        detail::compare_results(
            differences, std::get<skeleton_solver::stepped_solve_result>(actual),
            detail::read_recorded_result(std::get<skeleton_solver::stepped_solve_result>(expected.outcome)));
    }
    else if (!is_actual_solved && !is_expected_solved)
    {
        detail::compare_refusals(differences, std::get<skeleton_solver::input_refusal>(actual),
                                 std::get<skeleton_solver::input_refusal>(expected.outcome));
    }
    else
    {
        detail::record_difference(differences, detail::difference_place{"outcome"},
                                  std::string{detail::name_outcome(actual)},
                                  std::string{detail::name_outcome(expected.outcome)});
    }
    return differences;
}

namespace detail
{
void compare_results(std::vector<std::string>& differences, skeleton_solver::stepped_solve_result const& actual,
                     skeleton_solver::stepped_solve_result const& expected)
{
    compare_value(differences, difference_place{"complete"}, actual.result.complete, expected.result.complete);
    compare_normalisations(differences, actual.result.normalisation, expected.result.normalisation);
    compare_each<compare_loop_map>(differences, difference_place{"loop map"}, actual.result.loop_maps,
                                   expected.result.loop_maps);
    compare_each<compare_diagnostic>(differences, difference_place{"diagnostic"}, actual.result.diagnostics,
                                     expected.result.diagnostics);
    compare_value(differences, difference_place{"first failed snapshot"}, actual.first_failed_snapshot,
                  expected.first_failed_snapshot);
    compare_each<compare_graphs>(differences, difference_place{"snapshot"}, actual.snapshots, expected.snapshots);
    compare_graphs(differences, difference_place{"result graph"}, actual.result.graph, expected.result.graph);
}

void compare_normalisations(std::vector<std::string>& differences, skeleton_solver::normalisation actual,
                            skeleton_solver::normalisation expected)
{
    compare_points(differences, difference_place{"normalisation centre"}, actual.centre, expected.centre);
    compare_value(differences, difference_place{"normalisation to_unit_scale"}, actual.to_unit_scale,
                  expected.to_unit_scale);
    compare_value(differences, difference_place{"normalisation from_unit_scale"}, actual.from_unit_scale,
                  expected.from_unit_scale);
    compare_value(differences, difference_place{"normalisation degenerate_extent"}, actual.degenerate_extent,
                  expected.degenerate_extent);
}

void compare_loop_map(std::vector<std::string>& differences, difference_place const& place,
                      skeleton_solver::loop_map const& actual, skeleton_solver::loop_map const& expected)
{
    compare_values(differences, name_field(place, "vertex_to_node"), actual.vertex_to_node, expected.vertex_to_node);
    compare_values(differences, name_field(place, "edge_to_edge"), actual.edge_to_edge, expected.edge_to_edge);
    compare_value(differences, name_field(place, "reversed"), actual.reversed, expected.reversed);
}

void compare_diagnostic(std::vector<std::string>& differences, difference_place const& place,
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

void compare_causalities(std::vector<std::string>& differences, difference_place const& place,
                         skeleton_solver::causality_detail actual, skeleton_solver::causality_detail expected)
{
    compare_value(differences, name_field(place, "oracle"), actual.oracle, expected.oracle);
    compare_id(differences, name_field(place, "element"), std::optional{actual.element_id},
               std::optional{expected.element_id});
    compare_value(differences, name_field(place, "magnitude"), actual.magnitude, expected.magnitude);
}

void compare_refusals(std::vector<std::string>& differences, skeleton_solver::input_refusal const& actual,
                      skeleton_solver::input_refusal const& expected)
{
    compare_value(differences, difference_place{"refusal kind"}, actual.kind, expected.kind);
    compare_value(differences, difference_place{"refusal loop"}, actual.loop, expected.loop);
    compare_id(differences, difference_place{"refusal index"}, actual.index, expected.index);
}

std::string_view name_outcome(skeleton_solver::stepped_solve_outcome const& outcome)
{
    return std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome) ? "solved" : "refused";
}

std::string_view name_id(skeleton_solver::edge_id /*id*/)
{
    return "edge";
}

std::string_view name_id(skeleton_solver::node_id /*id*/)
{
    return "node";
}

std::string_view name_id(skeleton_solver::input_vertex_index /*id*/)
{
    return "vertex";
}

std::string_view name_id(skeleton_solver::input_edge_index /*id*/)
{
    return "edge";
}

template <typename Id>
std::string name_alternative(std::optional<Id> id)
{
    if (!id)
    {
        return "-";
    }
    return std::visit([](auto held) { return std::string{name_id(held)}; }, *id);
}

template <typename Id>
std::optional<int> find_id_value(std::optional<Id> id)
{
    return id ? std::optional<int>{get_value(*id)} : std::nullopt;
}

// An id that is either of several kinds: the kind by the word for its alternative, and then its value.
template <typename Id>
void compare_id(std::vector<std::string>& differences, difference_place const& place, std::optional<Id> actual,
                std::optional<Id> expected)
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
}
