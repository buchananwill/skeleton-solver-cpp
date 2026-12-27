#include "corpus_read.h"
#include "expect_read.h"
#include "oracle_reader_solve_index_samples.h"
#include "planted_rows.h"
#include "planted_text.h"
#include "solve_case_list.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/input_refusal.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/solve_index.h>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver_oracle::read_fault;
using skeleton_solver_oracle::solve_case_entry;

inline constexpr std::array<planted_fault, 13> solve_index_faults{{
    {.name = "format_of_the_corpus_index",
     .file = planted_file::solve_index,
     .from = replaced_lines{"skeleton_solve_index 1"},
     .to = replacing_text{"skeleton_index 1"},
     .fault = read_fault::wrong_format,
     .line = 1},
    {.name = "count_unmet",
     .file = planted_file::solve_index,
     .from = replaced_lines{"cases 2"},
     .to = replacing_text{"cases 3"},
     .fault = read_fault::inconsistent_count,
     .line = 5},
    {.name = "deviation_not_a_register_name",
     .file = planted_file::solve_index,
     .from = replaced_lines{"case sort regular_27 diff_67"},
     .to = replacing_text{"case sort regular_27 deviation_67"},
     .fault = read_fault::invalid_value,
     .line = 7},
    {.name = "deviation_without_digits",
     .file = planted_file::solve_index,
     .from = replaced_lines{"case sort regular_27 diff_67"},
     .to = replacing_text{"case sort regular_27 diff_"},
     .fault = read_fault::invalid_value,
     .line = 7},
    {.name = "deviation_with_one_digit",
     .file = planted_file::solve_index,
     .from = replaced_lines{"case sort regular_27 diff_67"},
     .to = replacing_text{"case sort regular_27 diff_7"},
     .fault = read_fault::invalid_value,
     .line = 7},
    {.name = "deviation_with_three_digits",
     .file = planted_file::solve_index,
     .from = replaced_lines{"case sort regular_27 diff_67"},
     .to = replacing_text{"case sort regular_27 diff_670"},
     .fault = read_fault::invalid_value,
     .line = 7},
    {.name = "deviation_with_leading_zeros",
     .file = planted_file::solve_index,
     .from = replaced_lines{"case sort regular_27 diff_67"},
     .to = replacing_text{"case sort regular_27 diff_067"},
     .fault = read_fault::invalid_value,
     .line = 7},
    {.name = "deviation_with_a_letter",
     .file = planted_file::solve_index,
     .from = replaced_lines{"case sort regular_27 diff_67"},
     .to = replacing_text{"case sort regular_27 diff_6x"},
     .fault = read_fault::invalid_value,
     .line = 7},
    {.name = "deviation_column_missing",
     .file = planted_file::solve_index,
     .from = replaced_lines{"case exhibits seed_795 -"},
     .to = replacing_text{"case exhibits seed_795"},
     .fault = read_fault::wrong_value_count,
     .line = 6},
    {.name = "surplus_column",
     .file = planted_file::solve_index,
     .from = replaced_lines{"case sort regular_27 diff_67"},
     .to = replacing_text{"case sort regular_27 diff_67 1"},
     .fault = read_fault::wrong_value_count,
     .line = 7},
    {.name = "family_leaves_directory",
     .file = planted_file::solve_index,
     .from = replaced_lines{"case exhibits seed_795 -"},
     .to = replacing_text{"case ../exhibits seed_795 -"},
     .fault = read_fault::invalid_value,
     .line = 6},
    {.name = "name_not_a_path_word",
     .file = planted_file::solve_index,
     .from = replaced_lines{"case sort regular_27 diff_67"},
     .to = replacing_text{"case sort Regular_27 diff_67"},
     .fault = read_fault::invalid_value,
     .line = 7},
    {.name = "record_after_the_cases",
     .file = planted_file::solve_index,
     .from = replaced_lines{"end"},
     .to = replacing_text{"case sort regular_23 -\nend"},
     .fault = read_fault::inconsistent_count,
     .line = 5},
}};

struct family_count
{
    std::string_view family;
    std::size_t cases{};
};

inline constexpr std::array<family_count, 9> committed_family_counts{{
    {.family = "exhibits", .cases = 4},
    {.family = "roster_reversed", .cases = 72},
    {.family = "weighted_rosters", .cases = 53},
    {.family = "unwound", .cases = 3},
    {.family = "sort", .cases = 2},
    {.family = "branches", .cases = 2},
    {.family = "holed_exhibits", .cases = 10},
    {.family = "holed_specimens", .cases = 17},
    {.family = "holed_branches", .cases = 11},
}};
inline constexpr std::size_t committed_deviation_count = 1;
inline constexpr std::array<std::string_view, 3> holed_family_names{"holed_exhibits", "holed_specimens",
                                                                    "holed_branches"};

void check_sample_is_read();
void add_planted_holed_family_rows();
void check_planted_holed_family(std::string_view family);
void check_committed_solve_index();
void check_committed_deviation(std::vector<solve_case_entry> const& entries);
void check_committed_families(std::vector<solve_case_entry> const& entries);
void check_solve_entry_files(solve_case_entry const& entry);
void add_committed_solve_rows();
[[nodiscard]] std::vector<solve_case_entry> read_committed_solve_entries();
}

void add_oracle_reader_solve_index_tests()
{
    add_test("skeleton.oracle_reader.solve_index.sample", detail::check_sample_is_read);
    add_test("skeleton.oracle_reader.solve_index.committed", detail::check_committed_solve_index);
    detail::add_planted_holed_family_rows();
    detail::add_fault_rows("skeleton.oracle_reader.solve_index_faults", detail::solve_index_faults);
    detail::add_committed_solve_rows();
}

namespace detail
{
void check_sample_is_read()
{
    std::optional<std::vector<solve_case_entry>> const entries =
        expect_read(skeleton_solver_oracle::read_solve_index(sample_solve_index));
    if (!entries)
    {
        return;
    }
    ASSERT_EQ(entries->size(), 2U);
    EXPECT_EQ((*entries)[0].family.value, "exhibits");
    EXPECT_EQ((*entries)[0].name.value, "seed_795");
    EXPECT_FALSE((*entries)[0].deviation.has_value());
    EXPECT_EQ((*entries)[1].family.value, "sort");
    EXPECT_EQ((*entries)[1].name.value, "regular_27");
    EXPECT_EQ((*entries)[1].deviation, std::optional{skeleton_solver_oracle::deviation_name{"diff_67"}});
    EXPECT_EQ(skeleton_solver_oracle::make_solve_case_path((*entries)[1]), "solve/sort/regular_27.case");
    EXPECT_EQ(skeleton_solver_oracle::make_solve_trace_path((*entries)[1]), "solve/sort/regular_27.trace");
}

void add_planted_holed_family_rows()
{
    for (std::string_view const family : holed_family_names)
    {
        add_test("skeleton.oracle_reader.solve_index.planted_holed_family." + std::string{family},
                 [family] { check_planted_holed_family(family); });
    }
}

// Holed proof decision 1: a holed family's case lists as holed, beside a family that stays single-loop.
void check_planted_holed_family(std::string_view family)
{
    std::string const replacement = "case " + std::string{family} + " seed_10 -";
    std::optional<std::string> const planted = replace_lines(
        sample_solve_index, replaced_lines{"case exhibits seed_795 -"}, replacing_text{std::string_view{replacement}});
    if (!planted)
    {
        ADD_FAILURE() << "the sample solve index has no line `case exhibits seed_795 -`";
        return;
    }
    std::optional<std::vector<solve_case_entry>> const entries =
        expect_read(skeleton_solver_oracle::read_solve_index(*planted));
    if (!entries)
    {
        return;
    }
    ASSERT_EQ(entries->size(), 2U);
    listed_case const holed = make_family_case((*entries)[0]);
    EXPECT_EQ(holed.id.value, std::string{family} + "_seed_10");
    EXPECT_EQ(holed.shape, case_shape::holed_family);
    EXPECT_TRUE(is_holed(holed.shape));
    listed_case const single = make_family_case((*entries)[1]);
    EXPECT_EQ(single.shape, case_shape::single_loop);
    EXPECT_FALSE(is_holed(single.shape));
}

void check_committed_solve_index()
{
    std::vector<solve_case_entry> const entries = read_committed_solve_entries();
    std::set<std::string> paths;
    std::ranges::transform(entries, std::inserter(paths, paths.end()), skeleton_solver_oracle::make_solve_case_path);
    std::size_t const committed_solve_count =
        std::accumulate(committed_family_counts.begin(), committed_family_counts.end(), std::size_t{0},
                        [](std::size_t sum, family_count listed) { return sum + listed.cases; });
    EXPECT_EQ(paths.size(), committed_solve_count);
    check_committed_deviation(entries);
    check_committed_families(entries);
}

void check_committed_deviation(std::vector<solve_case_entry> const& entries)
{
    std::vector<solve_case_entry> deviating;
    std::ranges::copy_if(entries, std::back_inserter(deviating),
                         [](solve_case_entry const& entry) { return entry.deviation.has_value(); });
    ASSERT_EQ(deviating.size(), committed_deviation_count);
    EXPECT_EQ(deviating.front().family.value, "sort");
    EXPECT_EQ(deviating.front().name.value, "regular_27");
    EXPECT_EQ(deviating.front().deviation, std::optional{skeleton_solver_oracle::deviation_name{"diff_67"}});
}

void check_committed_families(std::vector<solve_case_entry> const& entries)
{
    std::map<std::string, std::size_t> counts;
    for (auto const& entry : entries)
    {
        ++counts[entry.family.value];
    }
    std::map<std::string, std::size_t> roster;
    for (family_count const& listed : committed_family_counts)
    {
        roster.emplace(listed.family, listed.cases);
    }
    EXPECT_EQ(counts, roster);
}

void add_committed_solve_rows()
{
    for (auto const& entry : read_committed_solve_entries())
    {
        add_test("skeleton.oracle_reader.solve_index.files." + entry.family.value + "." + entry.name.value,
                 [entry] { check_solve_entry_files(entry); });
    }
}

// A refused case has no trace: the reference run records none for it.
void check_solve_entry_files(solve_case_entry const& entry)
{
    std::optional<skeleton_solver_oracle::case_record> const record =
        read_parsed(skeleton_solver_oracle::make_solve_case_path(entry), skeleton_solver_oracle::read_case);
    if (!record || std::holds_alternative<skeleton_solver::input_refusal>(record->outcome))
    {
        return;
    }
    // The row's assertion is that the file is read: read_oracle_file fails the test with the fault.
    static_cast<void>(read_oracle_file(skeleton_solver_oracle::make_solve_trace_path(entry)));
}

std::vector<solve_case_entry> read_committed_solve_entries()
{
    std::optional<std::vector<solve_case_entry>> entries =
        read_parsed("solve/index.txt", skeleton_solver_oracle::read_solve_index);
    return std::move(entries).value_or(std::vector<solve_case_entry>{});
}
}
}
