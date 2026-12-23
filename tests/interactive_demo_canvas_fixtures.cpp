#include "interactive_demo_canvas_fixtures.h"

#include "graph_fixtures.h"
#include "interactive_demo_edit_rows.h"
#include "interactive_demo_session_rows.h"

#include <skeleton_solver/diagnostic.h>
#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/loop_map.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>

#include <cmath>
#include <cstddef>
#include <optional>
#include <skeleton_solver_demo/canvas_drawing.h>
#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_oracle/case_record.h>
#include <string>
#include <utility>
#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] skeleton_solver::graph make_canvas_graph();
[[nodiscard]] skeleton_solver::graph make_holed_graph();
void append_loop_edges(skeleton_solver::graph& graph, std::vector<skeleton_solver::vector2> const& corners);
[[nodiscard]] skeleton_solver_oracle::case_record make_record_of(std::vector<skeleton_solver::vector2> outline,
                                                                 skeleton_solver::loop_map map);
[[nodiscard]] std::string make_stroke_text(skeleton_solver_demo::canvas_stroke const& stroke);
[[nodiscard]] std::string make_dot_text(skeleton_solver_demo::canvas_dot const& dot);
[[nodiscard]] std::string make_point_text(skeleton_solver_demo::canvas_point point);
[[nodiscard]] std::string make_emphasis_text(skeleton_solver_demo::emphasis drawn_with);

skeleton_solver_demo::canvas_view make_canvas_view()
{
    return {
        .size = {.width = skeleton_solver_demo::canvas_width{400}, .height = skeleton_solver_demo::canvas_height{400}},
        .camera = {.scale = skeleton_solver_demo::points_per_length{50}, .centre = {.x = 2, .y = 2}}};
}

skeleton_solver_oracle::case_record make_canvas_record()
{
    return make_record_of({corner_a, corner_b, corner_c, corner_d},
                          {.vertex_to_node = {skeleton_solver::node_id{0}, skeleton_solver::node_id{1},
                                              skeleton_solver::node_id{2}, skeleton_solver::node_id{3}},
                           .edge_to_edge = {skeleton_solver::edge_id{0}, skeleton_solver::edge_id{1},
                                            skeleton_solver::edge_id{2}, skeleton_solver::edge_id{3}},
                           .reversed = false});
}

skeleton_solver_oracle::case_record make_removal_record()
{
    return make_record_of(
        {corner_a, {.x = 0, .y = 2}, corner_b, corner_c, corner_d},
        {.vertex_to_node = {skeleton_solver::node_id{0}, std::nullopt, skeleton_solver::node_id{1},
                            skeleton_solver::node_id{2}, skeleton_solver::node_id{3}},
         .edge_to_edge = {skeleton_solver::edge_id{0}, skeleton_solver::edge_id{0}, skeleton_solver::edge_id{1},
                          skeleton_solver::edge_id{2}, skeleton_solver::edge_id{3}},
         .reversed = false});
}

skeleton_solver_oracle::case_record make_reversed_record()
{
    return make_record_of({corner_a, corner_d, corner_c, corner_b},
                          {.vertex_to_node = {skeleton_solver::node_id{3}, skeleton_solver::node_id{2},
                                              skeleton_solver::node_id{1}, skeleton_solver::node_id{0}},
                           .edge_to_edge = {skeleton_solver::edge_id{2}, skeleton_solver::edge_id{1},
                                            skeleton_solver::edge_id{0}, skeleton_solver::edge_id{3}},
                           .reversed = true});
}

skeleton_solver_oracle::case_record make_holed_record()
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    record.input.loops.push_back(
        {.vertices = {{.x = 1, .y = 1}, {.x = 2, .y = 1}, {.x = 2, .y = 2}}, .weights = std::nullopt});
    skeleton_solver::stepped_solve_result& stepped = get_stepped(record);
    stepped.snapshots.clear();
    stepped.result.graph = make_holed_graph();
    stepped.result.loop_maps.push_back(
        {.vertex_to_node = {skeleton_solver::node_id{4}, skeleton_solver::node_id{5}, skeleton_solver::node_id{6}},
         .edge_to_edge = {skeleton_solver::edge_id{4}, skeleton_solver::edge_id{5}, skeleton_solver::edge_id{6}},
         .reversed = false});
    return record;
}

skeleton_solver_oracle::case_record make_clipped_record()
{
    skeleton_solver_oracle::case_record record = make_canvas_record();
    skeleton_solver::graph& graph = get_stepped(record).result.graph;
    graph.nodes[0].position = {.x = 10, .y = 0};
    graph.nodes[4].position = {.x = 10, .y = 2};
    return record;
}

skeleton_solver_demo::canvas_drawing compose_plain(skeleton_solver_demo::session const& shown)
{
    return skeleton_solver_demo::compose_canvas(shown, make_canvas_view(), skeleton_solver_demo::id_labels::hidden);
}

skeleton_solver_demo::canvas_drawing compose_refused(skeleton_solver_oracle::case_record record,
                                                     skeleton_solver::input_refusal refusal)
{
    record.outcome = std::move(refusal);
    return compose_plain(make_recorded_session(record));
}

skeleton_solver::stepped_solve_result& get_stepped(skeleton_solver_oracle::case_record& record)
{
    return std::get<skeleton_solver::stepped_solve_result>(record.outcome);
}

skeleton_solver::diagnostic make_edge_violation(std::string detail)
{
    return {.kind = skeleton_solver::diagnostic_kind::causality_violation,
            .detail = std::move(detail),
            .causality = skeleton_solver::causality_detail{.oracle = skeleton_solver::causality_oracle::offset,
                                                           .element_id = skeleton_solver::edge_id{4},
                                                           .magnitude = 1}};
}

described_texts describe_strokes(skeleton_solver_demo::canvas_drawing const& drawing)
{
    described_texts described;
    for (skeleton_solver_demo::canvas_stroke const& stroke : drawing.strokes)
    {
        described.push_back(make_stroke_text(stroke));
    }
    return described;
}

described_texts describe_dots(skeleton_solver_demo::canvas_drawing const& drawing)
{
    described_texts described;
    for (skeleton_solver_demo::canvas_dot const& dot : drawing.dots)
    {
        described.push_back(make_dot_text(dot));
    }
    return described;
}

described_texts describe_labels(skeleton_solver_demo::canvas_drawing const& drawing)
{
    described_texts described;
    for (skeleton_solver_demo::canvas_label const& label : drawing.labels)
    {
        bool const is_removed = label.kind == skeleton_solver_demo::label_kind::removed;
        described.push_back(label.text + " " + make_point_text(label.at) + (is_removed ? " removed" : ""));
    }
    return described;
}

described_texts list_labels(skeleton_solver_demo::session const& shown)
{
    return describe_labels(
        skeleton_solver_demo::compose_canvas(shown, make_canvas_view(), skeleton_solver_demo::id_labels::shown));
}

described_texts describe_class(skeleton_solver_demo::canvas_drawing const& drawing,
                               skeleton_solver_demo::element_class drawn_as)
{
    described_texts described;
    for (skeleton_solver_demo::canvas_stroke const& stroke : drawing.strokes)
    {
        if (stroke.drawn_as == drawn_as)
        {
            described.push_back(make_stroke_text(stroke));
        }
    }
    for (skeleton_solver_demo::canvas_dot const& dot : drawing.dots)
    {
        if (dot.drawn_as == drawn_as)
        {
            described.push_back(make_dot_text(dot));
        }
    }
    return described;
}

skeleton_solver::graph make_canvas_graph()
{
    skeleton_solver::graph graph{.nodes = {make_node(corner_a), make_node(corner_b), make_node(corner_c),
                                           make_node(corner_d), make_node({.x = 2, .y = 2})},
                                 .edges = {},
                                 .interior_edges = {},
                                 .exterior_weights = {},
                                 .loops = {},
                                 .num_exterior_nodes = 4};
    append_loop_edges(graph, {corner_a, corner_b, corner_c, corner_d});
    for (int corner = 0; corner < 4; ++corner)
    {
        graph.edges.push_back({.source = skeleton_solver::node_id{corner},
                               .target = skeleton_solver::node_id{4},
                               .basis = {.x = 0.6, .y = 0.8}});
        graph.interior_edges.push_back(make_record(4 + corner, culling::live));
    }
    return graph;
}

skeleton_solver::graph make_holed_graph()
{
    skeleton_solver::graph graph{.nodes = {make_node(corner_a), make_node(corner_b), make_node(corner_c),
                                           make_node(corner_d), make_node({.x = 1, .y = 1}),
                                           make_node({.x = 2, .y = 1}), make_node({.x = 2, .y = 2}),
                                           make_node({.x = 3, .y = 3})},
                                 .edges = {},
                                 .interior_edges = {},
                                 .exterior_weights = {},
                                 .loops = {},
                                 .num_exterior_nodes = 7};
    append_loop_edges(graph, {corner_a, corner_b, corner_c, corner_d});
    append_loop_edges(graph, {{.x = 1, .y = 1}, {.x = 2, .y = 1}, {.x = 2, .y = 2}});
    graph.edges.push_back(
        {.source = skeleton_solver::node_id{4}, .target = skeleton_solver::node_id{7}, .basis = {.x = 0.6, .y = 0.8}});
    graph.interior_edges.push_back(make_record(7, culling::live));
    return graph;
}

// Each runs from its corner to the next one round, whose node follows it.
void append_loop_edges(skeleton_solver::graph& graph, std::vector<skeleton_solver::vector2> const& corners)
{
    auto const first = static_cast<int>(graph.edges.size());
    auto const count = static_cast<int>(corners.size());
    for (int at = 0; at < count; ++at)
    {
        skeleton_solver::vector2 const from = corners[static_cast<std::size_t>(at)];
        skeleton_solver::vector2 const to = corners[static_cast<std::size_t>((at + 1) % count)];
        double const side = std::abs(to.x - from.x) + std::abs(to.y - from.y);
        graph.edges.push_back({.source = skeleton_solver::node_id{first + at},
                               .target = skeleton_solver::node_id{first + (at + 1) % count},
                               .basis = {.x = (to.x - from.x) / side, .y = (to.y - from.y) / side}});
    }
}

skeleton_solver_oracle::case_record make_record_of(std::vector<skeleton_solver::vector2> outline,
                                                   skeleton_solver::loop_map map)
{
    skeleton_solver::graph snapshot = make_canvas_graph();
    for (std::size_t at = 5; at < 8; ++at)
    {
        snapshot.edges[at].target.reset();
    }
    return {.input = {.loops = {{.vertices = std::move(outline), .weights = std::nullopt}},
                      .perceptual_floor = std::nullopt,
                      .noise_floor = std::nullopt,
                      .winding = {}},
            .outcome = skeleton_solver::stepped_solve_result{.snapshots = {std::move(snapshot)},
                                                             .result = {.graph = make_canvas_graph(),
                                                                        .diagnostics = {},
                                                                        .loop_maps = {std::move(map)},
                                                                        .normalisation = {},
                                                                        .complete = true},
                                                             .first_failed_snapshot = std::nullopt}};
}

std::string make_stroke_text(skeleton_solver_demo::canvas_stroke const& stroke)
{
    return std::string{skeleton_solver_demo::spell(stroke.drawn_as)} + " " + make_point_text(stroke.ends[0]) + " "
           + make_point_text(stroke.ends[1]) + make_emphasis_text(stroke.emphasis);
}

std::string make_dot_text(skeleton_solver_demo::canvas_dot const& dot)
{
    return std::string{skeleton_solver_demo::spell(dot.drawn_as)} + " " + make_point_text(dot.centre)
           + make_emphasis_text(dot.emphasis);
}

std::string make_point_text(skeleton_solver_demo::canvas_point point)
{
    return std::to_string(std::lround(point.x)) + "," + std::to_string(std::lround(point.y));
}

std::string make_emphasis_text(skeleton_solver_demo::emphasis drawn_with)
{
    if (drawn_with == skeleton_solver_demo::emphasis::dimmed)
    {
        return " dimmed";
    }
    return drawn_with == skeleton_solver_demo::emphasis::selected ? " selected" : "";
}
}
