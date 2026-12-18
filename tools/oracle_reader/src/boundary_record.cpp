#include "block_ids.h"
#include "block_table.h"
#include "case_input_records.h"
#include "diagnostic_records.h"
#include "outcome_records.h"
#include "outline_records.h"
#include "record_reader.h"
#include "record_runs.h"
#include "record_values.h"
#include "result_records.h"

#include <skeleton_solver/canonical_polygon.h>
#include <skeleton_solver/canonicalise_for_solve.h>
#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/normalisation.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <numeric>
#include <optional>
#include <skeleton_solver_oracle/boundary_record.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/outline_predicate.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/text_record.h>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_oracle
{
namespace detail
{
[[nodiscard]] boundary_result read_prepared(record_reader& reader, case_input const& input);
[[nodiscard]] bool is_single_loop(case_input const& input);
[[nodiscard]] std::size_t count_input_vertices(case_input const& input);
[[nodiscard]] int count_table_vertices(std::vector<skeleton_solver::loop> const& loops);
[[nodiscard]] std::vector<outline_predicate> read_outline(record_reader& reader, case_input const& input);
[[nodiscard]] skeleton_solver::diagnostic_kind read_diagnostic_kind(record_reader& reader);
[[nodiscard]] std::optional<skeleton_solver::canonicalise_outcome> read_for_solve(record_reader& reader,
                                                                                  case_input const& input);
[[nodiscard]] skeleton_solver::canonical_polygon read_canonical_polygon(record_reader& reader, case_input const& input);
[[nodiscard]] std::vector<std::optional<skeleton_solver::canonical_vertex_index>>
read_index_remap(record_reader& reader, int solved_count);
[[nodiscard]] skeleton_solver::canonical_vertex_index read_survivor(record_reader& reader, id_range survivors);
}

read_result<boundary_record> read_boundary_case(std::string_view text)
{
    detail::record_reader reader{read_records(text, file_format{"skeleton_boundary 1"})};
    case_input input = detail::read_case_input(reader);
    decltype(boundary_record::outcome) outcome = detail::read_unless_refused(
        reader, input, {.record = detail::outcome_kind{"outcome"}, .succeeded = detail::success_word{"prepared"}},
        detail::read_prepared);
    std::optional<skeleton_solver::canonicalise_outcome> for_solve = detail::read_for_solve(reader, input);
    return detail::finish_read(
        reader,
        boundary_record{.input = std::move(input), .outcome = std::move(outcome), .for_solve = std::move(for_solve)});
}

namespace detail
{
boundary_result read_prepared(record_reader& reader, case_input const& input)
{
    skeleton_solver::normalisation const normalisation = read_normalisation(reader);
    std::vector<skeleton_solver::loop> loops = read_loop_table(reader, static_cast<int>(count_input_vertices(input)));
    if (loops.size() != input.loops.size())
    {
        reader.fail(read_fault::inconsistent_count);
    }
    std::vector<located_loop_map> const loop_maps = read_loop_maps(reader, input);
    int const vertex_count = count_table_vertices(loops);
    check_loop_maps(reader, loop_maps, vertex_count);
    std::vector<skeleton_solver::vector2> unit_vertices =
        read_numbered(reader, "unit_vertex", vertex_count, read_point);
    std::vector<double> weights = read_exterior_weights(reader, vertex_count);
    std::vector<skeleton_solver::diagnostic_kind> diagnostics = read_diagnostic_run(reader, read_diagnostic_kind);
    std::vector<outline_predicate> outline = read_outline(reader, input);
    return boundary_result{.normalisation = normalisation,
                           .loops = std::move(loops),
                           .loop_maps = compose_loop_maps(loop_maps),
                           .unit_vertices = std::move(unit_vertices),
                           .weights = std::move(weights),
                           .diagnostics = std::move(diagnostics),
                           .outline = std::move(outline)};
}

bool is_single_loop(case_input const& input)
{
    return input.loops.size() == 1;
}

std::size_t count_input_vertices(case_input const& input)
{
    return std::accumulate(input.loops.begin(), input.loops.end(), std::size_t{0},
                           [](std::size_t sum, case_loop const& given) { return sum + given.vertices.size(); });
}

int count_table_vertices(std::vector<skeleton_solver::loop> const& loops)
{
    return std::accumulate(loops.begin(), loops.end(), 0,
                           [](int sum, skeleton_solver::loop const& span) { return sum + span.count; });
}

std::vector<outline_predicate> read_outline(record_reader& reader, case_input const& input)
{
    if (!is_single_loop(input))
    {
        return {};
    }
    reader.take("outline");
    return read_outline_predicates(reader);
}

skeleton_solver::diagnostic_kind read_diagnostic_kind(record_reader& reader)
{
    return read_named(reader, diagnostic_names);
}

std::optional<skeleton_solver::canonicalise_outcome> read_for_solve(record_reader& reader, case_input const& input)
{
    if (!is_single_loop(input))
    {
        return std::nullopt;
    }
    return read_unless_refused(reader, input,
                               {.record = outcome_kind{"for_solve"}, .succeeded = success_word{"solved"}},
                               read_canonical_polygon);
}

skeleton_solver::canonical_polygon read_canonical_polygon(record_reader& reader, case_input const& input)
{
    int const vertex_count = read_count(reader);
    skeleton_solver::removed_vertex_count const removed{read_count(reader)};
    double const max_deviation = read_number(reader);
    skeleton_solver::pinned_vertex_count const pinned{read_count(reader)};
    skeleton_solver::pinned_under_floor_count const pinned_under_floor{read_count(reader)};
    std::vector<skeleton_solver::vector2> vertices =
        read_numbered(reader, "for_solve_vertex", vertex_count, read_point);
    std::vector<std::optional<skeleton_solver::canonical_vertex_index>> index_remap =
        read_index_remap(reader, vertex_count);
    std::ptrdiff_t const dashes =
        std::ranges::count_if(index_remap, [](auto const& survivor) { return !survivor.has_value(); });
    bool const meets_counts = index_remap.size() == count_input_vertices(input) && std::cmp_equal(dashes, removed.value)
                              && std::cmp_equal(std::ssize(index_remap) - dashes, vertex_count);
    if (!meets_counts)
    {
        reader.fail(read_fault::inconsistent_count);
    }
    return skeleton_solver::canonical_polygon{.vertices = std::move(vertices),
                                              .removed = removed,
                                              .max_deviation = max_deviation,
                                              .index_remap = std::move(index_remap),
                                              .pinned = pinned,
                                              .pinned_under_floor = pinned_under_floor};
}

std::vector<std::optional<skeleton_solver::canonical_vertex_index>> read_index_remap(record_reader& reader,
                                                                                     int solved_count)
{
    reader.take("for_solve_remap");
    id_range const survivors = make_ids_below(solved_count);
    return read_list(reader, [survivors](record_reader& from) {
        return read_optional(from, [survivors](record_reader& values) { return read_survivor(values, survivors); });
    });
}

skeleton_solver::canonical_vertex_index read_survivor(record_reader& reader, id_range survivors)
{
    int const index = read_count(reader);
    require_id(reader, index, survivors, reader.get_line());
    return skeleton_solver::canonical_vertex_index{index};
}
}
}
