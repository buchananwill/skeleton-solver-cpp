#include "numeric_answers.h"
#include "numeric_evaluations.h"
#include "read_parsed.h"
#include "same_bits.h"
#include "suites.h"
#include "test_registry.h"
#include "token_reader.h"

#include <skeleton_solver/strong_value.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <skeleton_solver_oracle/numeric_group.h>
#include <skeleton_solver_oracle/numeric_index_entry.h>
#include <skeleton_solver_oracle/parse_token.h>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
using skeleton_solver_oracle::numeric_group;
using skeleton_solver_oracle::numeric_index_entry;
using skeleton_solver_oracle::numeric_vector;

using expected_token = skeleton_solver::strong_value<struct expected_token_tag, std::string_view>;

[[nodiscard]] evaluation_table make_evaluations();
void check_group(numeric_index_entry const& entry, evaluation_table const& table);
void check_vector(numeric_vector const& vector, std::size_t place, evaluation const& evaluate);
[[nodiscard]] testing::AssertionResult match_answer(answer const& actual, expected_token expected);
[[nodiscard]] testing::AssertionResult match_number(double actual, expected_token expected);
}

void add_numeric_tests()
{
    // With no index there is no row, and the manifest's names then go missing.
    std::optional<std::vector<detail::numeric_index_entry>> const entries =
        detail::read_parsed("numeric/index.txt", skeleton_solver_oracle::read_numeric_index);
    if (!entries)
    {
        return;
    }
    auto const table = std::make_shared<detail::evaluation_table const>(detail::make_evaluations());
    for (auto const& entry : *entries)
    {
        add_test("skeleton.numeric." + skeleton_solver_oracle::make_numeric_id(entry),
                 [entry, table] { detail::check_group(entry, *table); });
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

void check_group(numeric_index_entry const& entry, evaluation_table const& table)
{
    std::optional<numeric_group> const group =
        read_parsed(skeleton_solver_oracle::make_numeric_path(entry), skeleton_solver_oracle::read_numeric_group);
    if (!group)
    {
        return;
    }
    ASSERT_EQ(group->primitive.value, entry.primitive.value);
    ASSERT_EQ(group->group.value, entry.group.value);
    ASSERT_EQ(group->vectors.size(), static_cast<std::size_t>(entry.count));
    std::string const own_form = entry.primitive.value + "/" + entry.group.value;
    std::string const& key = table.contains(own_form) ? own_form : entry.primitive.value;
    if (!table.contains(key))
    {
        ADD_FAILURE() << "no evaluation for " << entry.primitive.value;
        return;
    }
    for (std::size_t place = 0; place < group->vectors.size(); ++place)
    {
        check_vector(group->vectors[place], place, table.at(key));
    }
}

void check_vector(numeric_vector const& vector, std::size_t place, evaluation const& evaluate);
[[nodiscard]] testing::AssertionResult match_answer(answer const& actual, expected_token expected);
[[nodiscard]] testing::AssertionResult match_number(double actual, expected_token expected);
}

void add_numeric_tests()
{
    // With no index there is no row, and the manifest's names then go missing.
    std::optional<std::vector<detail::numeric_index_entry>> const entries =
        detail::read_parsed("numeric/index.txt", skeleton_solver_oracle::read_numeric_index);
    if (!entries)
    {
        return;
    }
    auto const table = std::make_shared<detail::evaluation_table const>(detail::make_evaluations());
    for (auto const& entry : *entries)
    {
        add_test("skeleton.numeric." + skeleton_solver_oracle::make_numeric_id(entry),
                 [entry, table] { detail::check_group(entry, *table); });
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

void check_group(numeric_index_entry const& entry, evaluation_table const& table)
{
    std::optional<numeric_group> const group =
        read_parsed(skeleton_solver_oracle::make_numeric_path(entry), skeleton_solver_oracle::read_numeric_group);
    if (!group)
    {
        return;
    }
    ASSERT_EQ(group->primitive.value, entry.primitive.value);
    ASSERT_EQ(group->group.value, entry.group.value);
    ASSERT_EQ(group->vectors.size(), static_cast<std::size_t>(entry.count));
    evaluation_table::const_iterator const own_form = table.find(entry.primitive.value + "/" + entry.group.value);
    evaluation_table::const_iterator const found =
        own_form != table.end() ? own_form : table.find(entry.primitive.value);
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
    bool const is_unfit = inputs.is_malformed || inputs.next.value != inputs.tokens.size();
    if (is_unfit)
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
        EXPECT_TRUE(match_answer(actual[at], expected_token{expected[at]})) << "vector " << place << ", result " << at;
    }
}

testing::AssertionResult match_answer(answer const& actual, expected_token expected)
{
    if (std::holds_alternative<double>(actual))
    {
        return match_number(std::get<double>(actual), expected);
    }
    std::string const spelled = std::holds_alternative<bool>(actual) ? std::string{std::get<bool>(actual) ? "1" : "0"}
                                                                     : std::get<std::string>(actual);
    if (spelled == expected.value)
    {
        return testing::AssertionSuccess();
    }
    return testing::AssertionFailure() << spelled << " and not " << expected.value;
}

testing::AssertionResult match_number(double actual, expected_token expected)
{
    std::optional<double> const number = skeleton_solver_oracle::parse_number(expected.value);
    if (!number)
    {
        return testing::AssertionFailure() << "a number and not " << expected.value;
    }
    return have_same_number("the result", "the expectation", actual, *number);
}
}
}
