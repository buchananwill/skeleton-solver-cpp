#include "finding_lines.h"

#include "wavefront_member.h"

#include <skeleton_solver/element_ids.h>

#include <gtest/gtest.h>

#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
std::string join_findings(std::vector<std::string> const& found)
{
    std::string joined;
    for (std::string const& finding : found)
    {
        joined += "\n  " + finding;
    }
    return joined;
}

void expect_no_findings(std::vector<std::string> const& found, std::string_view what)
{
    EXPECT_TRUE(found.empty()) << what << ":\n" << join_findings(found);
}

void append_findings(std::vector<std::string>& found, std::vector<std::string> more)
{
    found.insert(found.end(), std::make_move_iterator(more.begin()), std::make_move_iterator(more.end()));
}

std::string spell_edge(skeleton_solver::edge_id id)
{
    return "e" + std::to_string(id.value);
}

std::string spell_link(std::optional<skeleton_solver::detail::wavefront_member> held)
{
    if (!held)
    {
        return "none";
    }
    if (std::holds_alternative<skeleton_solver::edge_id>(*held))
    {
        return spell_edge(std::get<skeleton_solver::edge_id>(*held));
    }
    return "t" + std::to_string(std::get<skeleton_solver::detail::birth_token>(*held).value);
}
}
