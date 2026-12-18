#include "expect_read.h"
#include "oracle_reader_numeric_samples.h"
#include "planted_rows.h"
#include "planted_text.h"
#include "suites.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <array>
#include <optional>
#include <skeleton_solver_oracle/numeric_group.h>
#include <skeleton_solver_oracle/numeric_index_entry.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <string>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver_oracle::read_fault;

void check_numeric_index();
void check_numeric_group();

inline constexpr std::array<planted_fault, 14> numeric_faults{{
    {.name = "format",
     .file = planted_file::numeric_group,
     .from = replaced_lines{"skeleton_numeric 1"},
     .to = replacing_text{"skeleton_numeric 2"},
     .fault = read_fault::wrong_format,
     .line = 1},
    {.name = "no_end",
     .file = planted_file::numeric_group,
     .from = replaced_lines{"end"},
     .to = replacing_text{""},
     .fault = read_fault::missing_end,
     .line = 0},
    {.name = "bad_group_name",
     .file = planted_file::numeric_group,
     .from = replaced_lines{"group boundary"},
     .to = replacing_text{"group ../boundary"},
     .fault = read_fault::invalid_value,
     .line = 3},
    {.name = "surplus_count_value",
     .file = planted_file::numeric_group,
     .from = replaced_lines{"vectors 2"},
     .to = replacing_text{"vectors 2 2"},
     .fault = read_fault::wrong_value_count,
     .line = 4},
    {.name = "vector_count",
     .file = planted_file::numeric_group,
     .from = replaced_lines{"vectors 2"},
     .to = replacing_text{"vectors 3"},
     .fault = read_fault::inconsistent_count,
     .line = 7},
    {.name = "vector_out_of_place",
     .file = planted_file::numeric_group,
     .from = replaced_lines{"vector 1 = -"},
     .to = replacing_text{"vector 2 = -"},
     .fault = read_fault::unexpected_record,
     .line = 6},
    {.name = "no_equals",
     .file = planted_file::numeric_group,
     .from = replaced_lines{"vector 0 1 0 0 1 = 1"},
     .to = replacing_text{"vector 0 1 0 0 1 1"},
     .fault = read_fault::wrong_value_count,
     .line = 5},
    {.name = "no_results",
     .file = planted_file::numeric_group,
     .from = replaced_lines{"vector 1 = -"},
     .to = replacing_text{"vector 1 ="},
     .fault = read_fault::wrong_value_count,
     .line = 6},
    {.name = "two_equals",
     .file = planted_file::numeric_group,
     .from = replaced_lines{"vector 1 = -"},
     .to = replacing_text{"vector 1 = = -"},
     .fault = read_fault::invalid_value,
     .line = 6},
    {.name = "empty_token",
     .file = planted_file::numeric_group,
     .from = replaced_lines{"vector 0 1 0 0 1 = 1"},
     .to = replacing_text{"vector 0 1  0 0 1 = 1"},
     .fault = read_fault::invalid_value,
     .line = 5},
    {.name = "unknown_record",
     .file = planted_file::numeric_group,
     .from = replaced_lines{"vector 1 = -"},
     .to = replacing_text{"vector 1 = -\nnote"},
     .fault = read_fault::unexpected_record,
     .line = 7},
    {.name = "file_count",
     .file = planted_file::numeric_index,
     .from = replaced_lines{"files 2"},
     .to = replacing_text{"files 3"},
     .fault = read_fault::inconsistent_count,
     .line = 5},
    {.name = "bad_primitive_name",
     .file = planted_file::numeric_index,
     .from = replaced_lines{"file cross hostile 195"},
     .to = replacing_text{"file Cross hostile 195"},
     .fault = read_fault::invalid_value,
     .line = 6},
    {.name = "surplus_file_value",
     .file = planted_file::numeric_index,
     .from = replaced_lines{"file cross hostile 195"},
     .to = replacing_text{"file cross hostile 195 1"},
     .fault = read_fault::wrong_value_count,
     .line = 6},
}};

}

void add_numeric_reader_tests()
{
    add_test("skeleton.oracle_reader.numeric.index", detail::check_numeric_index);
    add_test("skeleton.oracle_reader.numeric.group", detail::check_numeric_group);
    detail::add_fault_rows("skeleton.oracle_reader.numeric_faults", detail::numeric_faults);
}

namespace detail
{
void check_numeric_index()
{
    std::optional<std::vector<skeleton_solver_oracle::numeric_index_entry>> const entries =
        expect_read(skeleton_solver_oracle::read_numeric_index(sample_numeric_index));
    if (!entries)
    {
        return;
    }
    ASSERT_EQ(entries->size(), 2U);
    EXPECT_EQ(entries->front().primitive.value, "cross");
    EXPECT_EQ(entries->front().group.value, "hostile");
    EXPECT_EQ(entries->front().count, 195);
    EXPECT_EQ(entries->back().group.value, "unit_roundoff");
    EXPECT_EQ(skeleton_solver_oracle::make_numeric_id(entries->front()), "cross.hostile");
    EXPECT_EQ(skeleton_solver_oracle::make_numeric_path(entries->front()), "numeric/cross/hostile.vectors");
}

void check_numeric_group()
{
    std::optional<skeleton_solver_oracle::numeric_group> const group =
        expect_read(skeleton_solver_oracle::read_numeric_group(sample_numeric_group));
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
}
}
