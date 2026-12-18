#include "corpus_path.h"
#include "expect_read.h"
#include "loop_crossing.h"
#include "numeric_evaluations.h"
#include "numeric_tokens.h"
#include "planar_geometry.h"
#include "pun_check.h"
#include "ray.h"
#include "ray_intersection.h"
#include "same_bits.h"
#include "segment.h"
#include "suites.h"
#include "test_registry.h"
#include "vector_math.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <skeleton_solver_oracle/numeric_group.h>
#include <skeleton_solver_oracle/numeric_index.h>
#include <skeleton_solver_oracle/parse_token.h>
#include <skeleton_solver_oracle/read_text.h>
#include <span>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver_oracle::numeric_group;
using skeleton_solver_oracle::numeric_index_entry;
using skeleton_solver_oracle::numeric_vector;

[[nodiscard]] evaluation_table make_evaluations();
[[nodiscard]] std::optional<std::vector<numeric_index_entry>> read_index_file();
[[nodiscard]] std::optional<numeric_group> read_group_file(numeric_index_entry const& entry);
void check_group(numeric_index_entry const& entry, evaluation_table const& table);
void check_vector(numeric_vector const& vector, std::size_t place, evaluation const& evaluate);
[[nodiscard]] testing::AssertionResult match_answer(answer const& actual, std::string const& expected);
[[nodiscard]] testing::AssertionResult match_number(double actual, std::string const& expected);
}

void add_numeric_tests()
{
    std::optional<std::vector<detail::numeric_index_entry>> const entries = detail::read_index_file();
    if (!entries)
    {
        // With no index there is no row, and the manifest's names then go missing.
        std::cerr << "skeleton_solver_tests: tests/oracle/numeric/index.txt could not be read\n";
        return;
    }
    auto const table = std::make_shared<detail::evaluation_table const>(detail::make_evaluations());
    for (detail::numeric_index_entry const& entry : *entries)
    {
        std::string const name = "skeleton.numeric." + entry.primitive.value + "." + entry.group.value;
        add_test(name, [entry, table] { detail::check_group(entry, *table); });
    }
}

namespace detail
{
evaluation_table make_evaluations()
{
    evaluation_table table = make_scalar_evaluations();
    table.merge(make_vector_evaluations());
    table.merge(make_planar_evaluations());
    table.merge(make_sort_evaluations());
    return table;
}

std::optional<std::vector<numeric_index_entry>> read_index_file()
{
    auto const text = skeleton_solver_oracle::read_text(make_corpus_path("numeric/index.txt"));
    if (!std::holds_alternative<std::string>(text))
    {
        return std::nullopt;
    }
    auto read = skeleton_solver_oracle::read_numeric_index(std::get<std::string>(text));
    if (!std::holds_alternative<std::vector<numeric_index_entry>>(read))
    {
        return std::nullopt;
    }
    return std::get<std::vector<numeric_index_entry>>(std::move(read));
}

std::optional<numeric_group> read_group_file(numeric_index_entry const& entry)
{
    std::string const path = "numeric/" + entry.primitive.value + "/" + entry.group.value + ".vectors";
    std::optional<std::string> const text = expect_read(skeleton_solver_oracle::read_text(make_corpus_path(path)));
    if (!text)
    {
        return std::nullopt;
    }
    return expect_read(skeleton_solver_oracle::read_numeric_group(*text));
}

void check_group(numeric_index_entry const& entry, evaluation_table const& table)
{
    std::optional<numeric_group> const group = read_group_file(entry);
    if (!group)
    {
        return;
    }
    ASSERT_EQ(group->primitive.value, entry.primitive.value);
    ASSERT_EQ(group->group.value, entry.group.value);
    ASSERT_EQ(group->vectors.size(), static_cast<std::size_t>(entry.count));
    auto const own_form = table.find(entry.primitive.value + "/" + entry.group.value);
    auto const found = own_form != table.end() ? own_form : table.find(entry.primitive.value);
    if (found == table.end())
    {
        ADD_FAILURE() << "no evaluation for " << entry.primitive.value;
        return;
    }
    for (std::size_t place = 0; place < group->vectors.size(); ++place)
    {
        check_vector(group->vectors[place], place, found->second);
    }
}

void check_vector(numeric_vector const& vector, std::size_t place, evaluation const& evaluate)
{
    token_reader inputs{.tokens = vector.inputs.value};
    answers const actual = evaluate(inputs);
    std::span<std::string const> const expected = vector.results.value;
    if (inputs.is_malformed || inputs.next != inputs.tokens.size())
    {
        ADD_FAILURE() << "vector " << place << ": the inputs do not fit the primitive";
        return;
    }
    if (actual.size() != expected.size())
    {
        ADD_FAILURE() << "vector " << place << ": " << actual.size() << " results and not " << expected.size();
        return;
    }
    for (std::size_t at = 0; at < actual.size(); ++at)
    {
        EXPECT_TRUE(match_answer(actual[at], expected[at])) << "vector " << place << ", result " << at;
    }
}

testing::AssertionResult match_answer(answer const& actual, std::string const& expected)
{
    if (std::holds_alternative<double>(actual))
    {
        return match_number(std::get<double>(actual), expected);
    }
    if (std::holds_alternative<bool>(actual))
    {
        std::string const spelled = std::get<bool>(actual) ? "1" : "0";
        if (spelled == expected)
        {
            return testing::AssertionSuccess();
        }
        return testing::AssertionFailure() << "the flag " << spelled << " and not " << expected;
    }
    if (std::get<std::string>(actual) == expected)
    {
        return testing::AssertionSuccess();
    }
    return testing::AssertionFailure() << std::get<std::string>(actual) << " and not " << expected;
}

testing::AssertionResult match_number(double actual, std::string const& expected)
{
    std::optional<double> const number = skeleton_solver_oracle::parse_number(expected);
    if (!number)
    {
        return testing::AssertionFailure() << "a number and not " << expected;
    }
    // A NaN's payload is no contract.
    if (std::isnan(actual) && std::isnan(*number))
    {
        return testing::AssertionSuccess();
    }
    return have_same_bits("the result", "the expectation", actual, *number);
}
}
}

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::segment, start, end);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::ray, source, basis);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::normalised_vector, direction, length);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::ray_intersection, first, second, kind);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::segment_intersection, first, second, point);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver::detail::loop_crossing, first, second);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::numeric_index_entry, primitive, group, count);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::numeric_vector, inputs, results);
SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_oracle::numeric_group, primitive, group, vectors);
