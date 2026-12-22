#include "headless_demo_class_counts.h"

#include "picture_reading.h"

#include <skeleton_solver/graph.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <span>
#include <string>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] std::string expect_live_class(skeleton_solver::graph const& graph, std::size_t at,
                                            std::optional<std::span<skeleton_solver::edge const>> before);

class_counts count_input_edges(skeleton_solver_oracle::case_input const& input)
{
    class_counts counts;
    for (std::size_t place = 0; place < input.loops.size(); ++place)
    {
        counts[place == 0 ? "outline" : "hole"] += static_cast<int>(input.loops[place].vertices.size());
    }
    return counts;
}

// The spec's table of classes, over a record whose ids the reader has held to their ranges.
void add_interior_edges(class_counts& counts, skeleton_solver::graph const& graph, std::string const& stub,
                        std::optional<std::span<skeleton_solver::edge const>> before)
{
    for (auto const& interior : graph.interior_edges)
    {
        auto const at = static_cast<std::size_t>(interior.edge_id.value);
        bool const has_target = graph.edges[at].target.has_value();
        bool const is_culled_with_target = interior.culled && has_target;
        if (is_culled_with_target)
        {
            ++counts["culled"];
        }
        else if (!interior.culled)
        {
            ++counts[has_target ? expect_live_class(graph, at, before) : stub];
        }
    }
}

std::string expect_live_class(skeleton_solver::graph const& graph, std::size_t at,
                              std::optional<std::span<skeleton_solver::edge const>> before)
{
    bool const is_new = before && !(at < before->size() && (*before)[at].target == graph.edges[at].target);
    return is_new ? "new" : "skeleton";
}
}
