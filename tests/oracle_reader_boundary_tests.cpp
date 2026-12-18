#include "read_parsed.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <set>
#include <skeleton_solver_oracle/boundary_index.h>
#include <skeleton_solver_oracle/boundary_record.h>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
void add_boundary_corpus_rows();
void check_committed_boundary_index();
void check_boundary_corpus_case(skeleton_solver_oracle::boundary_case_entry const& entry);
[[nodiscard]] std::vector<skeleton_solver_oracle::boundary_case_entry> read_committed_boundary_cases();

inline constexpr std::size_t committed_boundary_count = 354;
}

void add_oracle_reader_boundary_tests()
{
    add_test("skeleton.oracle_reader.boundary.committed", detail::check_committed_boundary_index);
    detail::add_boundary_corpus_rows();
}

namespace detail
{
void add_boundary_corpus_rows()
{
    for (auto const& entry : read_committed_boundary_cases())
    {
        add_test("skeleton.oracle_reader.boundary_corpus." + entry.family.value + "_" + entry.name.value,
                 [entry] { check_boundary_corpus_case(entry); });
    }
}

void check_committed_boundary_index()
{
    std::set<std::string> paths;
    std::ranges::transform(read_committed_boundary_cases(), std::inserter(paths, paths.end()),
                           skeleton_solver_oracle::make_boundary_case_path);
    EXPECT_EQ(paths.size(), committed_boundary_count);
}

void check_boundary_corpus_case(skeleton_solver_oracle::boundary_case_entry const& entry)
{
    // The row's assertion is that the file is read: read_parsed fails the test with the fault and its line.
    static_cast<void>(read_parsed(skeleton_solver_oracle::make_boundary_case_path(entry),
                                  skeleton_solver_oracle::read_boundary_case));
}

std::vector<skeleton_solver_oracle::boundary_case_entry> read_committed_boundary_cases()
{
    std::optional<skeleton_solver_oracle::boundary_index> index =
        read_parsed("boundary/index.txt", skeleton_solver_oracle::read_boundary_index);
    if (!index)
    {
        return {};
    }
    return std::move(index->cases);
}
}
}
