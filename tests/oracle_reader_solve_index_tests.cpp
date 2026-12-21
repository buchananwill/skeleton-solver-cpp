#include "corpus_read.h"
#include "planted_text.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <optional>
#include <set>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/solve_index.h>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver_oracle::read_fault;

struct solve_index_fault
{
    std::string_view name;
    replaced_lines from;
    replacing_text to;
    read_fault fault{};
    int line{};
};

inline constexpr std::string_view sample_solve_index = R"(skeleton_solve_index 1
upstream 206b78d9c5604c3f42eea67ad9ea30da7d26be00
runtime node 24.6.0 v8 13.6 win32 x64
compiler typescript 5.9.3 3ae902c9
cases 2
case exhibits seed_795 -
case sort regular_27 diff_67
end
)";

inline constexpr std::array<solve_index_fault, 9> solve_index_faults{{
    {.name = "format_of_the_corpus_index",
     .from = replaced_lines{"skeleton_solve_index 1"},
     .to = replacing_text{"skeleton_index 1"},
     .fault = read_fault::wrong_format,
     .line = 1},
    {.name = "count_unmet",
     .from = replaced_lines{"cases 2"},
     .to = replacing_text{"cases 3"},
     .fault = read_fault::inconsistent_count,
     .line = 5},
    {.name = "deviation_not_a_register_name",
     .from = replaced_lines{"case sort regular_27 diff_67"},
     .to = replacing_text{"case sort regular_27 deviation_67"},
     .fault = read_fault::invalid_value,
     .line = 7},
    {.name = "deviation_without_digits",
     .from = replaced_lines{"case sort regular_27 diff_67"},
     .to = replacing_text{"case sort regular_27 diff_"},
     .fault = read_fault::invalid_value,
     .line = 7},
    {.name = "deviation_with_one_digit",
     .from = replaced_lines{"case sort regular_27 diff_67"},
     .to = replacing_text{"case sort regular_27 diff_7"},
     .fault = read_fault::invalid_value,
     .line = 7},
    {.name = "deviation_with_a_letter",
     .from = replaced_lines{"case sort regular_27 diff_67"},
     .to = replacing_text{"case sort regular_27 diff_6x"},
     .fault = read_fault::invalid_value,
     .line = 7},
    {.name = "deviation_column_missing",
     .from = replaced_lines{"case exhibits seed_795 -"},
     .to = replacing_text{"case exhibits seed_795"},
     .fault = read_fault::wrong_value_count,
     .line = 6},
    {.name = "family_leaves_directory",
     .from = replaced_lines{"case exhibits seed_795 -"},
     .to = replacing_text{"case ../exhibits seed_795 -"},
     .fault = read_fault::invalid_value,
     .line = 6},
    {.name = "record_after_the_cases",
     .from = replaced_lines{"end"},
     .to = replacing_text{"case sort regular_23 -\nend"},
     .fault = read_fault::inconsistent_count,
     .line = 5},
}};

inline constexpr std::size_t committed_solve_count = 136;

void check_sample_is_read();
void check_solve_index_fault(solve_index_fault const& planted);
void check_committed_solve_index();
void check_committed_solve_files(std::vector<skeleton_solver_oracle::solve_case_entry> const& entries);
}

void add_oracle_reader_solve_index_tests()
{
    add_test("skeleton.oracle_reader.solve_index.sample", detail::check_sample_is_read);
    add_test("skeleton.oracle_reader.solve_index.committed", detail::check_committed_solve_index);
    for (auto const& planted : detail::solve_index_faults)
    {
        add_test("skeleton.oracle_reader.solve_index_faults." + std::string{planted.name},
                 [planted] { detail::check_solve_index_fault(planted); });
    }
}

namespace detail
{
void check_sample_is_read()
{
    auto const result = skeleton_solver_oracle::read_solve_index(sample_solve_index);
    ASSERT_TRUE(std::holds_alternative<std::vector<skeleton_solver_oracle::solve_case_entry>>(result));
    auto const& entries = std::get<std::vector<skeleton_solver_oracle::solve_case_entry>>(result);
    ASSERT_EQ(entries.size(), 2U);
    EXPECT_EQ(entries[0].family.value, "exhibits");
    EXPECT_EQ(entries[0].name.value, "seed_795");
    EXPECT_FALSE(entries[0].deviation.has_value());
    EXPECT_EQ(entries[1].family.value, "sort");
    EXPECT_EQ(entries[1].name.value, "regular_27");
    EXPECT_EQ(entries[1].deviation, std::optional{skeleton_solver_oracle::deviation_name{"diff_67"}});
    EXPECT_EQ(skeleton_solver_oracle::make_solve_case_path(entries[1]), "solve/sort/regular_27.case");
    EXPECT_EQ(skeleton_solver_oracle::make_solve_trace_path(entries[1]), "solve/sort/regular_27.trace");
}

void check_solve_index_fault(solve_index_fault const& planted)
{
    std::optional<std::string> const text = replace_lines(sample_solve_index, planted.from, planted.to);
    ASSERT_TRUE(text.has_value()) << "the sample does not hold the replaced lines once";
    EXPECT_TRUE(has_fault(get_failure(skeleton_solver_oracle::read_solve_index(*text)), planted.fault, planted.line));
}

void check_committed_solve_index()
{
    std::optional<std::vector<skeleton_solver_oracle::solve_case_entry>> const entries =
        read_parsed("solve/index.txt", skeleton_solver_oracle::read_solve_index);
    if (!entries)
    {
        return;
    }
    std::set<std::string> paths;
    std::ranges::transform(*entries, std::inserter(paths, paths.end()), skeleton_solver_oracle::make_solve_case_path);
    EXPECT_EQ(paths.size(), committed_solve_count);
    EXPECT_EQ(std::ranges::count_if(*entries, [](auto const& entry) { return entry.deviation.has_value(); }), 1);
    check_committed_solve_files(*entries);
}

void check_committed_solve_files(std::vector<skeleton_solver_oracle::solve_case_entry> const& entries)
{
    for (auto const& entry : entries)
    {
        EXPECT_TRUE(read_oracle_file(skeleton_solver_oracle::make_solve_case_path(entry)).has_value());
        EXPECT_TRUE(read_oracle_file(skeleton_solver_oracle::make_solve_trace_path(entry)).has_value());
    }
}
}
}
