#include "fp_guard.h"

#include "step_driver.h"

#include "diagnostic_construction.h"
#include "edge_queries.h"
#include "graph_edits.h"
#include "layer.h"
#include "several_rings.h"
#include "skeleton_solver/diagnostic.h"
#include "skeleton_solver/element_ids.h"
#include "skeleton_solver/graph.h"
#include "solver_state.h"
#include "step_failure.h"
#include "step_input.h"
#include "terminal_cases.h"
#include "wavefront_links.h"
#include "wavefront_member.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver::detail
{
inline constexpr int steps_per_exterior_node = 16;
inline constexpr int base_step_limit = 64;

// handleAlgorithmStepInput without its scope; an input has two members or more, as add_children keeps no smaller child
// and the first has one a wall. A step of several rings never goes to the pair or the triangle, which are of one ring.
[[nodiscard]] step_result<std::vector<step_input>> dispatch_step(solver_state& state, step_input const& input);
[[nodiscard]] bool has_ring_under_three(std::span<wavefront_ring const> rings);
[[nodiscard]] step_result<std::vector<step_input>> finish_without_children(std::optional<step_failure_kind> failure);
void take_step(solver_state& state, step_input const& input, step_output& output);
void add_children(std::vector<step_input> const& children, step_input const& parent,
                  std::span<interior_edge const> births, step_output& output);
[[nodiscard]] failure_source make_failure_source(step_input const& input, std::span<interior_edge const> births);
void add_step_failure(solver_state& state, step_failure_kind failure, failure_source source, step_output& output);
void add_failure(step_failure_kind failure, failure_source source, step_output& output);
[[nodiscard]] step_input make_first_input(graph const& solved);
[[nodiscard]] bool has_born_bisector(graph const& solved);
// The inputs still to run are the first bisectors, and no step has failed.
void notify_first_boundary(step_observer const& observer, solver_state const& state,
                           std::span<step_input const> inputs);
// The inputs still to run are the children of the step just taken.
void notify_boundary(step_observer const& observer, solver_state const& state, step_output const& taken);

step_limit make_step_limit(graph const& solved)
{
    return step_limit{steps_per_exterior_node * solved.num_exterior_nodes + base_step_limit};
}

step_output advance_steps(solver_state& state, std::span<step_input const> inputs)
{
    step_output output;
    for (step_input const& input : inputs)
    {
        take_step(state, input, output);
    }
    return output;
}

void accept_closed_faces(solver_state& state)
{
    if (!has_born_bisector(state.graph))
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

void apply_step_limit(graph const& solved, int steps_taken, step_limit limit, step_output& output)
{
    bool const is_at_step_bound = steps_taken >= limit.value;
    bool const is_at_edge_bound = std::cmp_greater_equal(solved.interior_edges.size(), limit.value);
    bool const is_cut_short = !output.child_steps.empty() && (is_at_step_bound || is_at_edge_bound);
    if (is_cut_short)
    {
        output.child_steps.clear();
        add_failure(step_failure_kind::step_limit_reached, failure_source{}, output);
    }
}

std::vector<step_failure_kind> drive_steps(solver_state& state, step_limit limit, step_observer const& observer)
{
    std::vector<step_input> inputs{make_first_input(state.graph)};
    std::vector<step_failure_kind> failures;
    notify_first_boundary(observer, state, inputs);
    for (int step_number = 1; !inputs.empty(); ++step_number)
    {
        step_output output = advance_steps(state, inputs);
        accept_closed_faces(state);
        apply_step_limit(state.graph, step_number, limit, output);
        failures.insert(failures.end(), output.failures.begin(), output.failures.end());
        notify_boundary(observer, state, output);
        inputs = std::move(output.child_steps);
    }
    return failures;
}

step_result<std::vector<step_input>> dispatch_step(solver_state& state, step_input const& input)
{
    std::vector<wavefront_ring> const rings = find_rings(state, input.members);
    if (has_several_rings(rings))
    {
        if (has_ring_under_three(rings))
        {
            return step_failure_kind::several_rings;
        }
        return handle_layer(state, input, rings);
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

bool has_ring_under_three(std::span<wavefront_ring const> rings)
{
    return std::ranges::any_of(rings, [](wavefront_ring const& ring) { return ring.value.size() < 3; });
}

step_result<std::vector<step_input>> finish_without_children(std::optional<step_failure_kind> failure)
{
    if (failure)
    {
        return *failure;
    }
    return std::vector<step_input>{};
}

void take_step(solver_state& state, step_input const& input, step_output& output)
{
    std::size_t const first_birth = state.graph.interior_edges.size();
    state.step_members = input.members;
    step_result<std::vector<step_input>> const handled = dispatch_step(state, input);
    state.step_members.clear();
    std::span<interior_edge const> const births = std::span{state.graph.interior_edges}.subspan(first_birth);
    if (std::holds_alternative<step_failure_kind>(handled))
    {
        add_step_failure(state, std::get<step_failure_kind>(handled), make_failure_source(input, births), output);
        return;
    }
    add_children(std::get<std::vector<step_input>>(handled), input, births, output);
}

// A child of no bisector is a finished region, and one of one bisector can meet nothing.
void add_children(std::vector<step_input> const& children, step_input const& parent,
                  std::span<interior_edge const> births, step_output& output)
{
    for (step_input const& child : children)
    {
        if (child.members.size() == 1)
        {
            add_failure(step_failure_kind::one_bisector_child, make_failure_source(parent, births), output);
        }
        else if (child.members.size() > 1)
        {
            output.child_steps.push_back(child);
        }
    }
}

failure_source make_failure_source(step_input const& input, std::span<interior_edge const> births)
{
    failure_source source{input.members};
    std::ranges::transform(births, std::back_inserter(source.edges), &interior_edge::edge_id);
    return source;
}

void add_step_failure(solver_state& state, step_failure_kind failure, failure_source source, step_output& output)
{
    std::optional<diagnostic_kind> const refusal = find_refusal_diagnostic(failure);
    if (refusal)
    {
        state.diagnostics.push_back(make_diagnostic(*refusal, describe_step_failure(failure)));
    }
    add_failure(failure, std::move(source), output);
}

void add_failure(step_failure_kind failure, failure_source source, step_output& output)
{
    output.failures.push_back(failure);
    output.failure_sources.push_back(std::move(source));
}

step_input make_first_input(graph const& solved)
{
    step_input first;
    std::ranges::transform(solved.interior_edges, std::back_inserter(first.members), &interior_edge::edge_id);
    return first;
}

bool has_born_bisector(graph const& solved)
{
    return !solved.interior_edges.empty();
}

void notify_first_boundary(step_observer const& observer, solver_state const& state, std::span<step_input const> inputs)
{
    if (observer)
    {
        observer(state, inputs, {}, {});
    }
}

void notify_boundary(step_observer const& observer, solver_state const& state, step_output const& taken)
{
    if (observer)
    {
        observer(state, taken.child_steps, taken.failures, taken.failure_sources);
    }
}
}

#include "fp_guard_end.h"
