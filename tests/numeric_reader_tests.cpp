#include "expect_read.h"
#include "planted_text.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <array>
#include <optional>
#include <skeleton_solver_oracle/numeric_group.h>
#include <skeleton_solver_oracle/numeric_index.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver_oracle::read_fault;

inline constexpr std::string_view sample_numeric_index = "skeleton_numeric_index 1\n"
                                                         "upstream abc\n"
                                                         "runtime node 24.6.0 v8 13.6 win32 x64\n"
                                                         "compiler typescript 5.9.3 abc\n"
                                                         "files 2\n"
                                                         "file cross hostile 195\n"
                                                         "file constants unit_roundoff 1\n"
                                                         "end\n";

inline constexpr std::string_view sample_numeric_group = "skeleton_numeric 1\n"
                                                         "primitive cross\n"
                                                         "group boundary\n"
                                                         "vectors 2\n"
                                                         "vector 0 1 0 0 1 = 1\n"
                                                         "vector 1 = -\n"
                                                         "end\n";

enum class numeric_file { index, group };

struct numeric_fault
{
    std::string_view name;
    numeric_file file{};
    replaced_lines from;
    replacing_text to;
    read_fault fault{};
    int line{};
};

inline constexpr std::array<numeric_fault, 14> numeric_faults{{
    {.name = "format",
     .file = numeric_file::group,
     .from = replaced_lines{"skeleton_numeric 1"},
     .to = replacing_text{"skeleton_numeric 2"},
     .fault = read_fault::wrong_format,
     .line = 1},
    {.name = "no_end",
     .file = numeric_file::group,
     .from = replaced_lines{"end"},
     .to = replacing_text{""},
     .fault = read_fault::missing_end,
     .line = 0},
    {.name = "bad_group_name",
     .file = numeric_file::group,
     .from = replaced_lines{"group boundary"},
     .to = replacing_text{"group ../boundary"},
     .fault = read_fault::invalid_value,
     .line = 3},
    {.name = "surplus_count_value",
     .file = numeric_file::group,
     .from = replaced_lines{"vectors 2"},
     .to = replacing_text{"vectors 2 2"},
     .fault = read_fault::wrong_value_count,
     .line = 4},
    {.name = "vector_count",
     .file = numeric_file::group,
     .from = replaced_lines{"vectors 2"},
     .to = replacing_text{"vectors 3"},
     .fault = read_fault::inconsistent_count,
     .line = 4},
    {.name = "vector_out_of_place",
     .file = numeric_file::group,
     .from = replaced_lines{"vector 1 = -"},
     .to = replacing_text{"vector 2 = -"},
     .fault = read_fault::unexpected_record,
     .line = 6},
    {.name = "no_equals",
     .file = numeric_file::group,
     .from = replaced_lines{"vector 0 1 0 0 1 = 1"},
     .to = replacing_text{"vector 0 1 0 0 1 1"},
     .fault = read_fault::wrong_value_count,
     .line = 5},
    {.name = "no_results",
     .file = numeric_file::group,
     .from = replaced_lines{"vector 1 = -"},
     .to = replacing_text{"vector 1 ="},
     .fault = read_fault::wrong_value_count,
     .line = 6},
    {.name = "two_equals",
     .file = numeric_file::group,
     .from = replaced_lines{"vector 1 = -"},
     .to = replacing_text{"vector 1 = = -"},
     .fault = read_fault::invalid_value,
     .line = 6},
    {.name = "empty_token",
     .file = numeric_file::group,
     .from = replaced_lines{"vector 0 1 0 0 1 = 1"},
     .to = replacing_text{"vector 0 1  0 0 1 = 1"},
     .fault = read_fault::invalid_value,
     .line = 5},
    {.name = "unknown_record",
     .file = numeric_file::group,
     .from = replaced_lines{"vector 1 = -"},
     .to = replacing_text{"vector 1 = -\nnote"},
     .fault = read_fault::unexpected_record,
     .line = 7},
    {.name = "file_count",
     .file = numeric_file::index,
     .from = replaced_lines{"files 2"},
     .to = replacing_text{"files 3"},
     .fault = read_fault::inconsistent_count,
     .line = 5},
    {.name = "bad_primitive_name",
     .file = numeric_file::index,
     .from = replaced_lines{"file cross hostile 195"},
     .to = replacing_text{"file Cross hostile 195"},
     .fault = read_fault::invalid_value,
     .line = 6},
    {.name = "surplus_file_value",
     .file = numeric_file::index,
     .from = replaced_lines{"file cross hostile 195"},
     .to = replacing_text{"file cross hostile 195 1"},
     .fault = read_fault::wrong_value_count,
     .line = 6},
}};

void check_numeric_index();
void check_numeric_group();
void check_numeric_fault(numeric_fault row);
[[nodiscard]] std::optional<skeleton_solver_oracle::read_failure> find_numeric_failure(numeric_file file,
                                                                                       std::string_view text);
}

void add_numeric_reader_tests()
{
    add_test("skeleton.oracle_reader.numeric.index", detail::check_numeric_index);
    add_test("skeleton.oracle_reader.numeric.group", detail::check_numeric_group);
    for (auto const& row : detail::numeric_faults)
    {
        std::string name{"skeleton.oracle_reader.numeric_faults."};
        name.append(row.name);
        add_test(name, [row] { detail::check_numeric_fault(row); });
    }
}

namespace detail
{
void check_numeric_index()
{
    auto const entries = expect_read(skeleton_solver_oracle::read_numeric_index(sample_numeric_index));
    if (!entries)
    {
        return;
    }
    ASSERT_EQ(entries->size(), 2U);
    EXPECT_EQ(entries->front().primitive.value, "cross");
    EXPECT_EQ(entries->front().group.value, "hostile");
    EXPECT_EQ(entries->front().count, 195);
    EXPECT_EQ(entries->back().group.value, "unit_roundoff");
}

void check_numeric_group()
{
    auto const group = expect_read(skeleton_solver_oracle::read_numeric_group(sample_numeric_group));
    if (!group)
    {
        return;
    }
    EXPECT_EQ(group->primitive.value, "cross");
    EXPECT_EQ(group->group.value, "boundary");
    ASSERT_EQ(group->vectors.size(), 2U);
    EXPECT_EQ(group->vectors.front().inputs.value, (std::vector<std::string>{"1", "0", "0", "1"}));
    EXPECT_EQ(group->vectors.front().results.value, std::vector<std::string>{"1"});
    EXPECT_TRUE(group->vectors.back().inputs.value.empty());
    EXPECT_EQ(group->vectors.back().results.value, std::vector<std::string>{"-"});
}

void check_numeric_fault(numeric_fault row)
{
    std::string_view const sample = row.file == numeric_file::index ? sample_numeric_index : sample_numeric_group;
    std::optional<std::string> const text = replace_lines(sample, row.from, row.to);
    if (!text)
    {
        ADD_FAILURE() << "the sample holds no single line " << row.from.value;
        return;
    }
    EXPECT_TRUE(has_fault(find_numeric_failure(row.file, *text), row.fault, row.line));
}

std::optional<skeleton_solver_oracle::read_failure> find_numeric_failure(numeric_file file, std::string_view text)
{
    if (file == numeric_file::index)
    {
        return get_failure(skeleton_solver_oracle::read_numeric_index(text));
    }
    return get_failure(skeleton_solver_oracle::read_numeric_group(text));
}
}
}
