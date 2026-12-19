#include "difference_log.h"
#include "graph_comparison.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outcome_comparison.h>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_oracle
{
namespace detail
{
void compare_results(difference_log& log, skeleton_solver::stepped_solve_result const& actual,
                     skeleton_solver::stepped_solve_result const& expected);
void compare_normalisations(difference_log& log, skeleton_solver::normalisation const& actual,
                            skeleton_solver::normalisation const& expected);
void compare_loop_maps(difference_log& log, std::vector<skeleton_solver::loop_map> const& actual,
                       std::vector<skeleton_solver::loop_map> const& expected);
void compare_diagnostics(difference_log& log, std::vector<skeleton_solver::diagnostic> const& actual,
                         std::vector<skeleton_solver::diagnostic> const& expected);
void compare_causalities(difference_log& log, std::string const& place, skeleton_solver::causality_detail const& actual,
                         skeleton_solver::causality_detail const& expected);
void compare_snapshots(difference_log& log, skeleton_solver::stepped_solve_result const& actual,
                       skeleton_solver::stepped_solve_result const& expected);
void compare_refusals(difference_log& log, skeleton_solver::input_refusal const& actual,
                      skeleton_solver::input_refusal const& expected);
[[nodiscard]] std::optional<int> get_index_kind(skeleton_solver::input_refusal const& refusal);
[[nodiscard]] std::optional<int> get_index_value(skeleton_solver::input_refusal const& refusal);
[[nodiscard]] std::string_view name_outcome(skeleton_solver::stepped_solve_outcome const& outcome);
}

std::vector<std::string> find_outcome_differences(skeleton_solver::stepped_solve_outcome const& actual,
                                                  case_record const& expected)
{
    detail::difference_log log;
    bool const is_actual_solved = std::holds_alternative<skeleton_solver::stepped_solve_result>(actual);
    bool const is_expected_solved = std::holds_alternative<skeleton_solver::stepped_solve_result>(expected.outcome);
    if (is_actual_solved && is_expected_solved)
    {
        detail::compare_results(log, std::get<skeleton_solver::stepped_solve_result>(actual),
                                std::get<skeleton_solver::stepped_solve_result>(expected.outcome));
    }
    else if (!is_actual_solved && !is_expected_solved)
    {
        detail::compare_refusals(log, std::get<skeleton_solver::input_refusal>(actual),
                                 std::get<skeleton_solver::input_refusal>(expected.outcome));
    }
    else
    {
        detail::record_difference(log, "outcome", std::string{detail::name_outcome(actual)},
                                  std::string{detail::name_outcome(expected.outcome)});
    }
    return std::move(log.lines);
}

namespace detail
{
void compare_results(difference_log& log, skeleton_solver::stepped_solve_result const& actual,
                     skeleton_solver::stepped_solve_result const& expected)
{
    compare_value(log, "complete", actual.result.complete, expected.result.complete);
    compare_normalisations(log, actual.result.normalisation, expected.result.normalisation);
    compare_loop_maps(log, actual.result.loop_maps, expected.result.loop_maps);
    compare_diagnostics(log, actual.result.diagnostics, expected.result.diagnostics);
    compare_value(log, "first failed snapshot", actual.first_failed_snapshot, expected.first_failed_snapshot);
    compare_snapshots(log, actual, expected);
    compare_graphs(log, "result graph", actual.result.graph, expected.result.graph);
}

void compare_normalisations(difference_log& log, skeleton_solver::normalisation const& actual,
                            skeleton_solver::normalisation const& expected)
{
    compare_value(log, "normalisation centre x", actual.centre.x, expected.centre.x);
    compare_value(log, "normalisation centre y", actual.centre.y, expected.centre.y);
    compare_value(log, "normalisation to_unit_scale", actual.to_unit_scale, expected.to_unit_scale);
    compare_value(log, "normalisation from_unit_scale", actual.from_unit_scale, expected.from_unit_scale);
    compare_value(log, "normalisation degenerate_extent", actual.degenerate_extent, expected.degenerate_extent);
}

void compare_loop_maps(difference_log& log, std::vector<skeleton_solver::loop_map> const& actual,
                       std::vector<skeleton_solver::loop_map> const& expected)
{
    compare_value(log, "loop map count", actual.size(), expected.size());
    for (std::size_t at = 0; at < actual.size() && at < expected.size(); ++at)
    {
        std::string const place = name_element("", "loop map", at);
        compare_values(log, name_field(place, "vertex_to_node"), actual[at].vertex_to_node,
                       expected[at].vertex_to_node);
        compare_values(log, name_field(place, "edge_to_edge"), actual[at].edge_to_edge, expected[at].edge_to_edge);
        compare_value(log, name_field(place, "reversed"), actual[at].reversed, expected[at].reversed);
    }
}

void compare_diagnostics(difference_log& log, std::vector<skeleton_solver::diagnostic> const& actual,
                         std::vector<skeleton_solver::diagnostic> const& expected)
{
    compare_value(log, "diagnostic count", actual.size(), expected.size());
    for (std::size_t at = 0; at < actual.size() && at < expected.size(); ++at)
    {
        std::string const place = name_element("", "diagnostic", at);
        compare_value(log, name_field(place, "kind"), static_cast<int>(actual[at].kind),
                      static_cast<int>(expected[at].kind));
        bool const is_shared = actual[at].causality.has_value() == expected[at].causality.has_value();
        if (!is_shared)
        {
            record_difference(log, name_field(place, "causality"), actual[at].causality ? "present" : "-",
                              expected[at].causality ? "present" : "-");
        }
        else if (actual[at].causality)
        {
            compare_causalities(log, place, *actual[at].causality, *expected[at].causality);
        }
    }
}

void compare_causalities(difference_log& log, std::string const& place, skeleton_solver::causality_detail const& actual,
                         skeleton_solver::causality_detail const& expected)
{
    compare_value(log, name_field(place, "oracle"), static_cast<int>(actual.oracle), static_cast<int>(expected.oracle));
    // An edge is alternative 0 and a node alternative 1.
    compare_value(log, name_field(place, "element kind"), static_cast<int>(actual.element_id.index()),
                  static_cast<int>(expected.element_id.index()));
    int const actual_id = std::visit([](auto const& id) { return id.value; }, actual.element_id);
    int const expected_id = std::visit([](auto const& id) { return id.value; }, expected.element_id);
    compare_value(log, name_field(place, "element"), actual_id, expected_id);
    compare_value(log, name_field(place, "magnitude"), actual.magnitude, expected.magnitude);
}

void compare_snapshots(difference_log& log, skeleton_solver::stepped_solve_result const& actual,
                       skeleton_solver::stepped_solve_result const& expected)
{
    compare_value(log, "snapshot count", actual.snapshots.size(), expected.snapshots.size());
    for (std::size_t at = 0; at < actual.snapshots.size() && at < expected.snapshots.size(); ++at)
    {
        compare_graphs(log, name_element("", "snapshot", at), actual.snapshots[at], expected.snapshots[at]);
    }
}

void compare_refusals(difference_log& log, skeleton_solver::input_refusal const& actual,
                      skeleton_solver::input_refusal const& expected)
{
    compare_value(log, "refusal kind", static_cast<int>(actual.kind), static_cast<int>(expected.kind));
    compare_value(log, "refusal loop", actual.loop, expected.loop);
    compare_value(log, "refusal index kind", get_index_kind(actual), get_index_kind(expected));
    compare_value(log, "refusal index", get_index_value(actual), get_index_value(expected));
}

// A vertex is alternative 0 and an edge alternative 1.
std::optional<int> get_index_kind(skeleton_solver::input_refusal const& refusal)
{
    if (!refusal.index)
    {
        return std::nullopt;
    }
    return static_cast<int>(refusal.index->index());
}

std::optional<int> get_index_value(skeleton_solver::input_refusal const& refusal)
{
    if (!refusal.index)
    {
        return std::nullopt;
    }
    return std::visit([](auto const& index) { return index.value; }, *refusal.index);
}

std::string_view name_outcome(skeleton_solver::stepped_solve_outcome const& outcome)
{
    return std::holds_alternative<skeleton_solver::stepped_solve_result>(outcome) ? "solved" : "refused";
}
}
}
