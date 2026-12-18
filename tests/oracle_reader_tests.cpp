#include "corpus_path.h"
#include "expect_read.h"
#include "hex_digits.h"
#include "same_bits.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/graph.h>
#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <optional>
#include <set>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/number_vector.h>
#include <skeleton_solver_oracle/parse_token.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/read_text.h>
#include <skeleton_solver_oracle/trace.h>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
[[nodiscard]] std::optional<std::string> read_oracle_file(std::string_view relative);
// What `parse` makes of the oracle's file, or nothing and a test failure.
template <typename Parse>
[[nodiscard]] auto read_parsed(std::string_view relative, Parse parse) -> decltype(expect_read(parse(relative)));
void add_number_rows();
void add_corpus_rows();
void check_number(skeleton_solver_oracle::number_vector const& vector);
void check_committed_index();
void check_corpus_case(skeleton_solver_oracle::index_entry const& entry);
void check_refused_has_no_trace(skeleton_solver_oracle::index_entry const& entry);
void check_trace_against(skeleton_solver_oracle::index_entry const& entry,
                         skeleton_solver::stepped_solve_result const& stepped);
[[nodiscard]] std::vector<skeleton_solver_oracle::index_entry> read_committed_index();

inline constexpr std::size_t committed_case_count = 1071;
}

void add_oracle_reader_tests()
{
    detail::add_number_rows();
    add_test("skeleton.oracle_reader.index.committed", detail::check_committed_index);
    detail::add_corpus_rows();
}

namespace detail
{
std::optional<std::string> read_oracle_file(std::string_view relative)
{
    return expect_read(skeleton_solver_oracle::read_text(make_corpus_path(relative)));
}

template <typename Parse>
auto read_parsed(std::string_view relative, Parse parse) -> decltype(expect_read(parse(relative)))
{
    std::optional<std::string> const text = read_oracle_file(relative);
    if (!text)
    {
        return std::nullopt;
    }
    return expect_read(parse(*text));
}

// A file that cannot be read registers no row, and the manifest's rows are then missing.
void add_number_rows()
{
    std::optional<std::vector<skeleton_solver_oracle::number_vector>> const vectors =
        read_parsed("numbers.txt", skeleton_solver_oracle::read_numbers);
    if (!vectors)
    {
        return;
    }
    for (auto const& vector : *vectors)
    {
        std::string name{"skeleton.oracle_reader.numbers.bits_"};
        name.append(make_hex_digits(vector.bits));
        add_test(name, [vector] { check_number(vector); });
    }
}

void add_corpus_rows()
{
    for (auto const& entry : read_committed_index())
    {
        add_test("skeleton.oracle_reader.corpus." + skeleton_solver_oracle::make_case_id(entry),
                 [entry] { check_corpus_case(entry); });
    }
}

void check_number(skeleton_solver_oracle::number_vector const& vector)
{
    std::optional<double> const read = skeleton_solver_oracle::parse_number(vector.token);
    if (!read)
    {
        ADD_FAILURE() << vector.token << " was not read";
        return;
    }
    auto const expected = std::bit_cast<double>(vector.bits);
    if (std::isnan(expected))
    {
        EXPECT_TRUE(std::isnan(*read)) << vector.token;
        return;
    }
    EXPECT_TRUE(have_same_bits("read", "expected", *read, expected)) << vector.token;
}

void check_committed_index()
{
    std::set<std::string> ids;
    std::ranges::transform(read_committed_index(), std::inserter(ids, ids.end()), skeleton_solver_oracle::make_case_id);
    EXPECT_EQ(ids.size(), committed_case_count);
}

void check_corpus_case(skeleton_solver_oracle::index_entry const& entry)
{
    std::optional<skeleton_solver_oracle::case_record> const record =
        read_parsed(skeleton_solver_oracle::make_case_path(entry), skeleton_solver_oracle::read_case);
    if (!record)
    {
        return;
    }
    if (!std::holds_alternative<skeleton_solver::stepped_solve_result>(record->outcome))
    {
        check_refused_has_no_trace(entry);
        return;
    }
    check_trace_against(entry, std::get<skeleton_solver::stepped_solve_result>(record->outcome));
}

void check_refused_has_no_trace(skeleton_solver_oracle::index_entry const& entry)
{
    std::string const path = make_corpus_path(skeleton_solver_oracle::make_trace_path(entry));
    skeleton_solver_oracle::read_result<std::string> const trace_text = skeleton_solver_oracle::read_text(path);
    EXPECT_TRUE(std::holds_alternative<skeleton_solver_oracle::read_failure>(trace_text)) << path;
}

void check_trace_against(skeleton_solver_oracle::index_entry const& entry,
                         skeleton_solver::stepped_solve_result const& stepped)
{
    std::optional<skeleton_solver_oracle::trace> const trace =
        read_parsed(skeleton_solver_oracle::make_trace_path(entry), skeleton_solver_oracle::read_trace);
    if (!trace)
    {
        return;
    }
    EXPECT_EQ(trace->num_exterior_edges, stepped.result.graph.num_exterior_nodes);
    ASSERT_EQ(trace->boundaries.size(), stepped.snapshots.size());
    for (std::size_t at = 0; at < stepped.snapshots.size(); ++at)
    {
        skeleton_solver_oracle::boundary const& step = trace->boundaries[at];
        skeleton_solver::graph const& snapshot = stepped.snapshots[at];
        std::size_t const edge_count = static_cast<std::size_t>(trace->num_exterior_edges) + step.max_offsets.size();
        EXPECT_EQ(step.positions.size(), snapshot.nodes.size()) << "boundary " << at;
        EXPECT_EQ(edge_count, snapshot.edges.size()) << "boundary " << at;
    }
}

std::vector<skeleton_solver_oracle::index_entry> read_committed_index()
{
    std::optional<std::vector<skeleton_solver_oracle::index_entry>> entries =
        read_parsed("index.txt", skeleton_solver_oracle::read_index);
    return std::move(entries).value_or(std::vector<skeleton_solver_oracle::index_entry>{});
}
}
}
