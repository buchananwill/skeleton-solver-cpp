#include "expect_read.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/stepped_solve_result.h>

#include <gtest/gtest.h>

#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <ios>
#include <optional>
#include <set>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/number_vector.h>
#include <skeleton_solver_oracle/parse_token.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/read_text.h>
#include <skeleton_solver_oracle/trace.h>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
std::optional<std::string> read_oracle_file(std::string_view relative);
void add_number_rows();
void add_corpus_rows();
void check_number(skeleton_solver_oracle::number_vector const& vector);
void check_committed_index();
void check_corpus_case(skeleton_solver_oracle::index_entry const& entry);
void check_refused_has_no_trace(skeleton_solver_oracle::index_entry const& entry);
void check_trace_against(skeleton_solver_oracle::index_entry const& entry,
                         skeleton_solver::stepped_solve_result const& stepped);
std::vector<skeleton_solver_oracle::index_entry> read_committed_index();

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
    std::string path{SKELETON_SOLVER_ORACLE_DIRECTORY};
    path.append("/").append(relative);
    return expect_read(skeleton_solver_oracle::read_text(path));
}

// A file that cannot be read registers no row, and the manifest's rows are then missing.
void add_number_rows()
{
    std::optional<std::string> const text = read_oracle_file("numbers.txt");
    if (!text)
    {
        return;
    }
    auto const vectors = expect_read(skeleton_solver_oracle::read_numbers(*text));
    if (!vectors)
    {
        return;
    }
    for (auto const& vector : *vectors)
    {
        std::ostringstream name;
        name << "skeleton.oracle_reader.numbers.bits_" << std::hex << std::setw(16) << std::setfill('0') << vector.bits;
        add_test(name.str(), [vector] { check_number(vector); });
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
    ASSERT_TRUE(read.has_value()) << vector.token;
    double const expected = std::bit_cast<double>(vector.bits);
    if (std::isnan(expected))
    {
        EXPECT_TRUE(std::isnan(read.value_or(0))) << vector.token;
        return;
    }
    EXPECT_EQ(std::bit_cast<std::uint64_t>(read.value_or(0)), vector.bits) << vector.token;
}

void check_committed_index()
{
    std::set<std::string> ids;
    for (auto const& entry : read_committed_index())
    {
        ids.insert(skeleton_solver_oracle::make_case_id(entry));
    }
    EXPECT_EQ(ids.size(), committed_case_count);
}

void check_corpus_case(skeleton_solver_oracle::index_entry const& entry)
{
    std::optional<std::string> const text = read_oracle_file(skeleton_solver_oracle::make_case_path(entry));
    if (!text)
    {
        return;
    }
    auto const record = expect_read(skeleton_solver_oracle::read_case(*text));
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
    std::string path{SKELETON_SOLVER_ORACLE_DIRECTORY};
    path.append("/").append(skeleton_solver_oracle::make_trace_path(entry));
    auto const trace_text = skeleton_solver_oracle::read_text(path);
    EXPECT_TRUE(std::holds_alternative<skeleton_solver_oracle::read_failure>(trace_text)) << path;
}

void check_trace_against(skeleton_solver_oracle::index_entry const& entry,
                         skeleton_solver::stepped_solve_result const& stepped)
{
    std::optional<std::string> const text = read_oracle_file(skeleton_solver_oracle::make_trace_path(entry));
    if (!text)
    {
        return;
    }
    auto const trace = expect_read(skeleton_solver_oracle::read_trace(*text));
    if (!trace)
    {
        return;
    }
    EXPECT_EQ(trace->boundaries.size(), stepped.snapshots.size());
    EXPECT_EQ(trace->num_exterior_edges, stepped.result.graph.num_exterior_nodes);
}

std::vector<skeleton_solver_oracle::index_entry> read_committed_index()
{
    std::optional<std::string> const text = read_oracle_file("index.txt");
    if (!text)
    {
        return {};
    }
    auto entries = expect_read(skeleton_solver_oracle::read_index(*text));
    return std::move(entries).value_or(std::vector<skeleton_solver_oracle::index_entry>{});
}
}
}
