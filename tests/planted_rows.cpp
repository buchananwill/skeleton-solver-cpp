#include "planted_rows.h"

#include "oracle_reader_boundary_samples.h"
#include "oracle_reader_numeric_samples.h"
#include "oracle_reader_samples.h"
#include "oracle_reader_solve_index_samples.h"
#include "planted_text.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <optional>
#include <skeleton_solver_oracle/boundary_index.h>
#include <skeleton_solver_oracle/boundary_record.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/number_vector.h>
#include <skeleton_solver_oracle/numeric_group.h>
#include <skeleton_solver_oracle/numeric_index_entry.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/solve_index.h>
#include <skeleton_solver_oracle/trace.h>
#include <span>
#include <string>
#include <string_view>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] std::string_view select_sample(planted_file file);
[[nodiscard]] std::optional<skeleton_solver_oracle::read_failure> find_failure(planted_file file,
                                                                               std::string_view text);
void check_fault(planted_fault row);

void add_fault_rows(std::string_view suite, std::span<planted_fault const> rows)
{
    for (auto const& row : rows)
    {
        std::string name{suite};
        name.append(".").append(row.name);
        add_test(name, [row] { check_fault(row); });
    }
}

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
    case planted_file::prepared_boundary:
        return sample_prepared_boundary;
    case planted_file::boundary_index:
        return sample_boundary_index;
    case planted_file::numeric_index:
        return sample_numeric_index;
    case planted_file::numeric_group:
        return sample_numeric_group;
    case planted_file::solve_index:
        return sample_solve_index;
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
    case planted_file::prepared_boundary:
        return get_failure(skeleton_solver_oracle::read_boundary_case(text));
    case planted_file::boundary_index:
        return get_failure(skeleton_solver_oracle::read_boundary_index(text));
    case planted_file::numeric_index:
        return get_failure(skeleton_solver_oracle::read_numeric_index(text));
    case planted_file::numeric_group:
        return get_failure(skeleton_solver_oracle::read_numeric_group(text));
    case planted_file::solve_index:
        return get_failure(skeleton_solver_oracle::read_solve_index(text));
    }
    return std::nullopt;
}

void check_fault(planted_fault row)
{
    std::optional<std::string> const text = replace_lines(select_sample(row.file), row.from, row.to);
    ASSERT_TRUE(text.has_value()) << "the sample holds no one run of the lines " << row.from.value;
    EXPECT_TRUE(has_fault(find_failure(row.file, *text), row.fault, row.line));
}
}
