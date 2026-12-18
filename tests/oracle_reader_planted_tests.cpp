#include "corpus_path.h"
#include "oracle_reader_samples.h"
#include "planted_text.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <array>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/number_vector.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/read_text.h>
#include <skeleton_solver_oracle/trace.h>
#include <string>
#include <string_view>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver_oracle::read_fault;

enum class planted_file { solved_case, refused_case, index, trace, numbers };

struct planted_fault
{
    std::string_view name;
    planted_file file{};
    replaced_lines from;
    replacing_text to;
    read_fault fault{};
    int line{};
};

[[nodiscard]] std::string_view select_sample(planted_file file);
[[nodiscard]] std::optional<skeleton_solver_oracle::read_failure> find_failure(planted_file file,
                                                                               std::string_view text);
void add_fault_rows();
void check_fault(planted_fault row);
void check_unreadable_files();

inline constexpr std::array<planted_fault, 45> planted_faults{{
    {.name = "format_number",
     .file = planted_file::solved_case,
     .from = replaced_lines{"skeleton_case 1"},
     .to = replacing_text{"skeleton_case 2"},
     .fault = read_fault::wrong_format,
     .line = 1},
    {.name = "record_out_of_place",
     .file = planted_file::solved_case,
     .from = replaced_lines{"complete 1"},
     .to = replacing_text{"reversed 0 0"},
     .fault = read_fault::unexpected_record,
     .line = 12},
    {.name = "id_repeated",
     .file = planted_file::solved_case,
     .from = replaced_lines{"node 1 2 4"},
     .to = replacing_text{"node 0 2 4"},
     .fault = read_fault::unexpected_record,
     .line = 26},
    {.name = "record_left_over",
     .file = planted_file::solved_case,
     .from = replaced_lines{"end"},
     .to = replacing_text{"node 0 0 0\nend"},
     .fault = read_fault::unexpected_record,
     .line = 62},
    {.name = "value_surplus",
     .file = planted_file::solved_case,
     .from = replaced_lines{"complete 1"},
     .to = replacing_text{"complete 1 1"},
     .fault = read_fault::wrong_value_count,
     .line = 12},
    {.name = "value_missing",
     .file = planted_file::solved_case,
     .from = replaced_lines{"complete 1"},
     .to = replacing_text{"complete"},
     .fault = read_fault::wrong_value_count,
     .line = 12},
    {.name = "end_with_value",
     .file = planted_file::solved_case,
     .from = replaced_lines{"end"},
     .to = replacing_text{"end 1"},
     .fault = read_fault::wrong_value_count,
     .line = 62},
    {.name = "number_malformed",
     .file = planted_file::solved_case,
     .from = replaced_lines{"node 1 2 4"},
     .to = replacing_text{"node 1 2 four"},
     .fault = read_fault::invalid_value,
     .line = 26},
    {.name = "flag_malformed",
     .file = planted_file::solved_case,
     .from = replaced_lines{"reversed 0 0"},
     .to = replacing_text{"reversed 0 2"},
     .fault = read_fault::invalid_value,
     .line = 16},
    {.name = "id_beyond_count",
     .file = planted_file::solved_case,
     .from = replaced_lines{"node 2 4 0"},
     .to = replacing_text{"node 7 4 0"},
     .fault = read_fault::out_of_range,
     .line = 27},
    {.name = "target_beyond_nodes",
     .file = planted_file::solved_case,
     .from = replaced_lines{"target 0 1"},
     .to = replacing_text{"target 0 9"},
     .fault = read_fault::out_of_range,
     .line = 40},
    {.name = "parent_not_exterior",
     .file = planted_file::solved_case,
     .from = replaced_lines{"interior 3 0 2 inf"},
     .to = replacing_text{"interior 3 0 3 inf"},
     .fault = read_fault::out_of_range,
     .line = 46},
    {.name = "count_of_vertices",
     .file = planted_file::solved_case,
     .from = replaced_lines{"loop 0 3"},
     .to = replacing_text{"loop 0 4"},
     .fault = read_fault::inconsistent_count,
     .line = 7},
    {.name = "count_of_diagnostics",
     .file = planted_file::solved_case,
     .from = replaced_lines{"diagnostics 1"},
     .to = replacing_text{"diagnostics 2"},
     .fault = read_fault::inconsistent_count,
     .line = 19},
    {.name = "count_of_weights",
     .file = planted_file::solved_case,
     .from = replaced_lines{"exterior_weights 3 1 1 1"},
     .to = replacing_text{"exterior_weights 2 1 1"},
     .fault = read_fault::inconsistent_count,
     .line = 20},
    {.name = "new_id_without_record",
     .file = planted_file::solved_case,
     .from = replaced_lines{"node 3 2 1.25"},
     .to = replacing_text{""},
     .fault = read_fault::inconsistent_count,
     .line = 55},
    {.name = "no_loop",
     .file = planted_file::solved_case,
     .from = replaced_lines{"loops 1"},
     .to = replacing_text{"loops 0"},
     .fault = read_fault::inconsistent_count,
     .line = 2},
    {.name = "no_snapshot",
     .file = planted_file::solved_case,
     .from = replaced_lines{"snapshots 2 1"},
     .to = replacing_text{"snapshots 0 -"},
     .fault = read_fault::inconsistent_count,
     .line = 23},
    {.name = "failed_snapshot_beyond",
     .file = planted_file::solved_case,
     .from = replaced_lines{"snapshots 2 1"},
     .to = replacing_text{"snapshots 2 2"},
     .fault = read_fault::out_of_range,
     .line = 23},
    {.name = "span_beyond_exterior",
     .file = planted_file::solved_case,
     .from = replaced_lines{"loop_span 0 0 3"},
     .to = replacing_text{"loop_span 0 1 3"},
     .fault = read_fault::out_of_range,
     .line = 22},
    {.name = "mapped_vertex_beyond",
     .file = planted_file::solved_case,
     .from = replaced_lines{"vertex_to_node 0 3 0 - 2"},
     .to = replacing_text{"vertex_to_node 0 3 0 - 3"},
     .fault = read_fault::out_of_range,
     .line = 14},
    {.name = "mapped_edge_beyond",
     .file = planted_file::solved_case,
     .from = replaced_lines{"edge_to_edge 0 3 0 1 2"},
     .to = replacing_text{"edge_to_edge 0 3 0 1 3"},
     .fault = read_fault::out_of_range,
     .line = 15},
    {.name = "diagnostic_edge_beyond",
     .file = planted_file::solved_case,
     .from = replaced_lines{"diagnostic 0 causality_violation offset edge 3 0.5"},
     .to = replacing_text{"diagnostic 0 causality_violation offset edge 6 0.5"},
     .fault = read_fault::out_of_range,
     .line = 18},
    {.name = "end_missing",
     .file = planted_file::solved_case,
     .from = replaced_lines{"end"},
     .to = replacing_text{""},
     .fault = read_fault::missing_end,
     .line = 0},
    {.name = "text_after_end",
     .file = planted_file::solved_case,
     .from = replaced_lines{"end"},
     .to = replacing_text{"end\nend"},
     .fault = read_fault::text_after_end,
     .line = 63},
    {.name = "refusal_index_kind",
     .file = planted_file::refused_case,
     .from = replaced_lines{"outcome refused weight_not_finite_positive 0 edge 1"},
     .to = replacing_text{"outcome refused weight_not_finite_positive 0 vertex 1"},
     .fault = read_fault::invalid_value,
     .line = 11},
    {.name = "refusal_index_beyond",
     .file = planted_file::refused_case,
     .from = replaced_lines{"outcome refused weight_not_finite_positive 0 edge 1"},
     .to = replacing_text{"outcome refused weight_not_finite_positive 0 edge 3"},
     .fault = read_fault::out_of_range,
     .line = 11},
    {.name = "refusal_loop_beyond",
     .file = planted_file::refused_case,
     .from = replaced_lines{"outcome refused weight_not_finite_positive 0 edge 1"},
     .to = replacing_text{"outcome refused weight_not_finite_positive 1 edge 1"},
     .fault = read_fault::out_of_range,
     .line = 11},
    {.name = "index_suite",
     .file = planted_file::index,
     .from = replaced_lines{"case single triangle upstream clean Triangle"},
     .to = replacing_text{"case Single triangle upstream clean Triangle"},
     .fault = read_fault::invalid_value,
     .line = 6},
    {.name = "index_name_path",
     .file = planted_file::index,
     .from = replaced_lines{"case single triangle upstream clean Triangle"},
     .to = replacing_text{"case single ../x upstream clean Triangle"},
     .fault = read_fault::invalid_value,
     .line = 6},
    {.name = "index_roster",
     .file = planted_file::index,
     .from = replaced_lines{"case single triangle upstream clean Triangle"},
     .to = replacing_text{"case single triangle upstream maybe Triangle"},
     .fault = read_fault::invalid_value,
     .line = 6},
    {.name = "index_count",
     .file = planted_file::index,
     .from = replaced_lines{"cases 2"},
     .to = replacing_text{"cases 3"},
     .fault = read_fault::inconsistent_count,
     .line = 5},
    {.name = "trace_input_beyond",
     .file = planted_file::trace,
     .from = replaced_lines{"input 0 3 3 4 5"},
     .to = replacing_text{"input 0 3 3 4 9"},
     .fault = read_fault::out_of_range,
     .line = 6},
    {.name = "trace_link_beyond",
     .file = planted_file::trace,
     .from = replaced_lines{"link 3 4 5"},
     .to = replacing_text{"link 3 4 9"},
     .fault = read_fault::out_of_range,
     .line = 19},
    {.name = "trace_new_id_without_record",
     .file = planted_file::trace,
     .from = replaced_lines{"position 3 0 -0.25"},
     .to = replacing_text{""},
     .fault = read_fault::inconsistent_count,
     .line = 23},
    {.name = "trace_exterior_beyond",
     .file = planted_file::trace,
     .from = replaced_lines{"exterior 3"},
     .to = replacing_text{"exterior 7"},
     .fault = read_fault::inconsistent_count,
     .line = 4},
    {.name = "in_edge_beyond",
     .file = planted_file::solved_case,
     .from = replaced_lines{"in 0 1 2"},
     .to = replacing_text{"in 0 1 9"},
     .fault = read_fault::out_of_range,
     .line = 28},
    {.name = "out_edge_beyond",
     .file = planted_file::solved_case,
     .from = replaced_lines{"out 0 2 0 3"},
     .to = replacing_text{"out 0 2 0 9"},
     .fault = read_fault::out_of_range,
     .line = 31},
    {.name = "edge_source_beyond",
     .file = planted_file::solved_case,
     .from = replaced_lines{"edge 0 0 1 0"},
     .to = replacing_text{"edge 0 9 1 0"},
     .fault = read_fault::out_of_range,
     .line = 34},
    {.name = "diagnostic_node_beyond",
     .file = planted_file::solved_case,
     .from = replaced_lines{"diagnostic 0 causality_violation offset edge 3 0.5"},
     .to = replacing_text{"diagnostic 0 causality_violation clearance node 4 0.5"},
     .fault = read_fault::out_of_range,
     .line = 18},
    {.name = "snapshot_nodes_below_exterior",
     .file = planted_file::solved_case,
     .from = replaced_lines{"snapshot 0 3 6"},
     .to = replacing_text{"snapshot 0 2 6"},
     .fault = read_fault::inconsistent_count,
     .line = 24},
    {.name = "snapshot_edges_below_exterior",
     .file = planted_file::solved_case,
     .from = replaced_lines{"snapshot 0 3 6"},
     .to = replacing_text{"snapshot 0 3 2"},
     .fault = read_fault::inconsistent_count,
     .line = 24},
    {.name = "span_empty_beyond",
     .file = planted_file::solved_case,
     .from = replaced_lines{"loop_span 0 0 3"},
     .to = replacing_text{"loop_span 0 3 0"},
     .fault = read_fault::out_of_range,
     .line = 22},
    {.name = "trace_clockwise_beyond",
     .file = planted_file::trace,
     .from = replaced_lines{"link 3 4 5"},
     .to = replacing_text{"link 3 9 5"},
     .fault = read_fault::out_of_range,
     .line = 19},
    {.name = "number_token_malformed",
     .file = planted_file::numbers,
     .from = replaced_lines{"number 1 3ff0000000000000"},
     .to = replacing_text{"number one 3ff0000000000000"},
     .fault = read_fault::invalid_value,
     .line = 2},
}};
}

void add_oracle_reader_planted_tests()
{
    detail::add_fault_rows();
    add_test("skeleton.oracle_reader.faults.unreadable_file", detail::check_unreadable_files);
}

namespace detail
{
std::string_view select_sample(planted_file file)
{
    switch (file)
    {
    case planted_file::solved_case:
        return sample_solved_case;
    case planted_file::refused_case:
        return sample_refused_case;
    case planted_file::index:
        return sample_index;
    case planted_file::trace:
        return sample_trace;
    case planted_file::numbers:
        return sample_numbers;
    }
    return {};
}

std::optional<skeleton_solver_oracle::read_failure> find_failure(planted_file file, std::string_view text)
{
    switch (file)
    {
    case planted_file::solved_case:
    case planted_file::refused_case:
        return get_failure(skeleton_solver_oracle::read_case(text));
    case planted_file::index:
        return get_failure(skeleton_solver_oracle::read_index(text));
    case planted_file::trace:
        return get_failure(skeleton_solver_oracle::read_trace(text));
    case planted_file::numbers:
        return get_failure(skeleton_solver_oracle::read_numbers(text));
    }
    return std::nullopt;
}

void add_fault_rows()
{
    for (auto const& row : planted_faults)
    {
        std::string name{"skeleton.oracle_reader.faults."};
        name.append(row.name);
        add_test(name, [row] { check_fault(row); });
    }
}

void check_fault(planted_fault row)
{
    std::optional<std::string> const text = replace_lines(select_sample(row.file), row.from, row.to);
    if (!text)
    {
        ADD_FAILURE() << "the sample holds no single line " << row.from.value;
        return;
    }
    EXPECT_TRUE(has_fault(find_failure(row.file, *text), row.fault, row.line));
}

void check_unreadable_files()
{
    for (std::string const& path : {make_corpus_path(""), make_corpus_path("no_such_file")})
    {
        EXPECT_TRUE(has_fault(get_failure(skeleton_solver_oracle::read_text(path)), read_fault::unreadable_file, 0))
            << path;
    }
}
}
}
