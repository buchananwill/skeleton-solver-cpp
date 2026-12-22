#include "fp_guard.h"

#include "step_driver.h"

#include "diagnostic_construction.h"
#include "edge_queries.h"
#include "graph_edits.h"
#include "layer.h"
#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "solver_state.h"
#include "step_failure.h"
#include "step_input.h"
#include "terminal_cases.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <array>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
inline constexpr int steps_per_exterior_node = 16;
inline constexpr int base_step_limit = 64;

// handleAlgorithmStepInput without its scope: the handler by ring count, then by size.
[[nodiscard]] step_result<std::vector<step_input>> dispatch_step(solver_state& state, step_input const& input);
// A base case, which leaves no child.
[[nodiscard]] step_result<std::vector<step_input>> finish_without_children(std::optional<step_failure_kind> failure);
void add_step(solver_state& state, step_input const& input, step_output& output);
void add_children(std::vector<step_input> const& children, step_output& output);
void add_step_failure(solver_state& state, step_failure_kind failure, step_output& output);
[[nodiscard]] step_input make_first_input(graph const& solved);
[[nodiscard]] bool has_reached_step_limit(graph const& solved, int steps_taken, step_limit limit);
void notify_boundary(step_observer const& observer, solver_state const& state, std::span<step_input const> inputs,
                     std::span<step_failure_kind const> failures);

step_limit make_step_limit(graph const& solved)
{
    return step_limit{steps_per_exterior_node * solved.num_exterior_nodes + base_step_limit};
}

step_output advance_steps(solver_state& state, std::span<step_input const> inputs)
{
    step_output output;
    for (step_input const& input : inputs)
    {
        add_step(state, input, output);
    }
    return output;
}

void accept_closed_faces(solver_state& state)
{
    // Before the first births no bisector has traced a face, so none has closed.
    if (state.graph.interior_edges.empty())
    {
        return;
    }
    for (int index = 0; index < state.graph.num_exterior_nodes; ++index)
    {
        exterior_id const wall{index};
        if (is_face_closed(state, wall))
        {
            accept_edges(state, std::array<edge_id, 1>{to_edge_id(wall)});
        }
    }
}

std::vector<step_failure_kind> drive_steps(solver_state& state, step_limit limit, step_observer const& observer)
{
    std::vector<step_input> inputs{make_first_input(state.graph)};
    std::vector<step_failure_kind> failures;
    notify_boundary(observer, state, inputs, {});
    for (int steps_taken = 1; !inputs.empty(); ++steps_taken)
    {
        step_output output = advance_steps(state, inputs);
        accept_closed_faces(state);
        if (!output.child_steps.empty() && has_reached_step_limit(state.graph, steps_taken, limit))
        {
            output.child_steps.clear();
            output.failures.push_back(step_failure_kind::step_limit_reached);
        }
        inputs = std::move(output.child_steps);
        failures.insert(failures.end(), output.failures.begin(), output.failures.end());
        notify_boundary(observer, state, inputs, output.failures);
    }
    return failures;
}

step_result<std::vector<step_input>> dispatch_step(solver_state& state, step_input const& input)
{
    std::vector<wavefront_ring> const rings = find_rings(state, input.members);
    if (rings.size() > 1)
    {
        return step_failure_kind::several_rings;
    }
    std::vector<edge_id> const& members = input.members;
    if (members.size() == 2)
    {
        return finish_without_children(handle_pair(state, {members[0], members[1]}));
    }
    if (members.size() == 3)
    {
        return finish_without_children(handle_triangle(state, {members[0], members[1], members[2]}));
    }
    return handle_layer(state, input, rings);
}

step_result<std::vector<step_input>> finish_without_children(std::optional<step_failure_kind> failure)
{
    if (failure)
    {
        return *failure;
    }
    return std::vector<step_input>{};
}

void add_step(solver_state& state, step_input const& input, step_output& output)
{
    state.step_members = input.members;
    step_result<std::vector<step_input>> const handled = dispatch_step(state, input);
    state.step_members.clear();
    if (std::holds_alternative<step_failure_kind>(handled))
    {
        add_step_failure(state, std::get<step_failure_kind>(handled), output);
        return;
    }
    add_children(std::get<std::vector<step_input>>(handled), output);
}

// A child of no bisector is a finished region, and one of one bisector can meet nothing.
void add_children(std::vector<step_input> const& children, step_output& output)
{
    for (step_input const& child : children)
    {
        if (child.members.size() == 1)
        {
            output.failures.push_back(step_failure_kind::one_bisector_child);
        }
        else if (child.members.size() > 1)
        {
            output.child_steps.push_back(child);
        }
    }
}

void add_step_failure(solver_state& state, step_failure_kind failure, step_output& output)
{
    std::optional<diagnostic_kind> const refusal = find_refusal_diagnostic(failure);
    if (refusal)
    {
        state.diagnostics.push_back(make_diagnostic(*refusal, describe_step_failure(failure)));
    }
    output.failures.push_back(failure);
}

step_input make_first_input(graph const& solved)
{
    step_input first;
    for (interior_edge const& bisector : solved.interior_edges)
    {
        first.members.push_back(bisector.edge_id);
    }
    return first;
}

bool has_reached_step_limit(graph const& solved, int steps_taken, step_limit limit)
{
    bool const has_taken_its_steps = steps_taken >= limit.value;
    bool const has_borne_its_edges = std::cmp_greater_equal(solved.interior_edges.size(), limit.value);
    return has_taken_its_steps || has_borne_its_edges;
}

void notify_boundary(step_observer const& observer, solver_state const& state, std::span<step_input const> inputs,
                     std::span<step_failure_kind const> failures)
{
    if (observer)
    {
        observer(state, inputs, failures);
    }
}
}

#include "fp_guard_end.h"
