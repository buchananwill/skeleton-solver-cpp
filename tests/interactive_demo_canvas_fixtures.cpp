#include "interactive_demo_canvas_rows.h"

#include <skeleton_solver/element_ids.h>
#include <skeleton_solver/graph.h>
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
[[nodiscard]] skeleton_solver::graph make_square_graph();
[[nodiscard]] skeleton_solver_oracle::case_record make_record_of(std::vector<skeleton_solver::vector2> outline,
                                                                 skeleton_solver::loop_map map);
[[nodiscard]] std::string make_stroke_text(skeleton_solver_demo::canvas_stroke const& stroke);
[[nodiscard]] std::string make_dot_text(skeleton_solver_demo::canvas_dot const& dot);
[[nodiscard]] std::string make_point_label(skeleton_solver_demo::canvas_point point);
[[nodiscard]] std::string make_emphasis_label(skeleton_solver_demo::emphasis drawn_with);

skeleton_solver_demo::canvas_view make_canvas_view()
{
    return {
        .size = {.width = skeleton_solver_demo::canvas_width{400}, .height = skeleton_solver_demo::canvas_height{400}},
        .camera = {.scale = skeleton_solver_demo::points_per_length{50}, .centre = {.x = 2, .y = 2}}};
}

skeleton_solver_oracle::case_record make_canvas_record()
{
    return make_record_of({{.x = 0, .y = 0}, {.x = 0, .y = 4}, {.x = 4, .y = 4}, {.x = 4, .y = 0}},
                          {.vertex_to_node = {skeleton_solver::node_id{0}, skeleton_solver::node_id{1},
                                              skeleton_solver::node_id{2}, skeleton_solver::node_id{3}},
                           .edge_to_edge = {skeleton_solver::edge_id{0}, skeleton_solver::edge_id{1},
                                            skeleton_solver::edge_id{2}, skeleton_solver::edge_id{3}},
                           .reversed = false});
}

skeleton_solver_oracle::case_record make_removal_record()
{
    return make_record_of(
        {{.x = 0, .y = 0}, {.x = 0, .y = 2}, {.x = 0, .y = 4}, {.x = 4, .y = 4}, {.x = 4, .y = 0}},
        {.vertex_to_node = {skeleton_solver::node_id{0}, std::nullopt, skeleton_solver::node_id{1},
                            skeleton_solver::node_id{2}, skeleton_solver::node_id{3}},
         .edge_to_edge = {skeleton_solver::edge_id{0}, skeleton_solver::edge_id{0}, skeleton_solver::edge_id{1},
                          skeleton_solver::edge_id{2}, skeleton_solver::edge_id{3}},
         .reversed = false});
}

skeleton_solver_oracle::case_record make_reversed_record()
{
    return make_record_of({{.x = 0, .y = 0}, {.x = 4, .y = 0}, {.x = 4, .y = 4}, {.x = 0, .y = 4}},
                          {.vertex_to_node = {skeleton_solver::node_id{3}, skeleton_solver::node_id{2},
                                              skeleton_solver::node_id{1}, skeleton_solver::node_id{0}},
                           .edge_to_edge = {skeleton_solver::edge_id{2}, skeleton_solver::edge_id{1},
                                            skeleton_solver::edge_id{0}, skeleton_solver::edge_id{3}},
                           .reversed = true});
}

skeleton_solver_demo::session make_shown_record(skeleton_solver_oracle::case_record const& record)
{
    return skeleton_solver_demo::make_replay_session(record);
}

skeleton_solver::stepped_solve_result& get_stepped(skeleton_solver_oracle::case_record& record)
{
    return std::get<skeleton_solver::stepped_solve_result>(record.outcome);
}

std::vector<std::string> describe_strokes(skeleton_solver_demo::canvas_drawing const& drawing)
{
    std::vector<std::string> described;
    for (skeleton_solver_demo::canvas_stroke const& stroke : drawing.strokes)
    {
        described.push_back(make_stroke_text(stroke));
    }
    return described;
}

std::vector<std::string> describe_dots(skeleton_solver_demo::canvas_drawing const& drawing)
{
    std::vector<std::string> described;
    for (skeleton_solver_demo::canvas_dot const& dot : drawing.dots)
    {
        described.push_back(make_dot_text(dot));
    }
    return described;
}

std::vector<std::string> describe_labels(skeleton_solver_demo::canvas_drawing const& drawing)
{
    std::vector<std::string> described;
    for (skeleton_solver_demo::canvas_label const& label : drawing.labels)
    {
        bool const is_removed = label.kind == skeleton_solver_demo::label_kind::removed;
        described.push_back(label.text + " " + make_point_label(label.at) + (is_removed ? " removed" : ""));
    }
    return described;
}

std::vector<std::string> describe_class(skeleton_solver_demo::canvas_drawing const& drawing,
                                        skeleton_solver_demo::element_class drawn_as)
{
    std::vector<std::string> described;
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

skeleton_solver::graph make_square_graph()
{
    skeleton_solver::graph graph;
    graph.nodes = {{.position = {.x = 0, .y = 0}, .in_edges = {}, .out_edges = {}},
                   {.position = {.x = 0, .y = 4}, .in_edges = {}, .out_edges = {}},
                   {.position = {.x = 4, .y = 4}, .in_edges = {}, .out_edges = {}},
                   {.position = {.x = 4, .y = 0}, .in_edges = {}, .out_edges = {}},
                   {.position = {.x = 2, .y = 2}, .in_edges = {}, .out_edges = {}}};
    graph.num_exterior_nodes = 4;
    for (int corner = 0; corner < 4; ++corner)
    {
        graph.edges.push_back(
            {.source = skeleton_solver::node_id{corner}, .target = std::nullopt, .basis = {.x = 0, .y = 1}});
    }
    for (int corner = 0; corner < 4; ++corner)
    {
        graph.edges.push_back({.source = skeleton_solver::node_id{corner},
                               .target = skeleton_solver::node_id{4},
                               .basis = {.x = 0.6, .y = 0.8}});
        graph.interior_edges.push_back({.edge_id = skeleton_solver::edge_id{4 + corner},
                                        .clockwise_parent = {},
                                        .widdershins_parent = {},
                                        .length = {},
                                        .max_offset = std::nullopt,
                                        .culled = false});
    }
    return graph;
}

skeleton_solver_oracle::case_record make_record_of(std::vector<skeleton_solver::vector2> outline,
                                                   skeleton_solver::loop_map map)
{
    skeleton_solver::graph snapshot = make_square_graph();
    for (std::size_t at = 5; at < 8; ++at)
    {
        snapshot.edges[at].target.reset();
    }
    return {.input = {.loops = {{.vertices = std::move(outline), .weights = std::nullopt}},
                      .perceptual_floor = std::nullopt,
                      .noise_floor = std::nullopt,
                      .winding = {}},
            .outcome = skeleton_solver::stepped_solve_result{.snapshots = {std::move(snapshot)},
                                                             .result = {.graph = make_square_graph(),
                                                                        .diagnostics = {},
                                                                        .loop_maps = {std::move(map)},
                                                                        .normalisation = {},
                                                                        .complete = true},
                                                             .first_failed_snapshot = std::nullopt}};
}

std::string make_stroke_text(skeleton_solver_demo::canvas_stroke const& stroke)
{
    return std::string{skeleton_solver_demo::spell(stroke.drawn_as)} + " " + make_point_label(stroke.ends[0]) + " "
           + make_point_label(stroke.ends[1]) + make_emphasis_label(stroke.emphasis);
}

std::string make_dot_text(skeleton_solver_demo::canvas_dot const& dot)
{
    return std::string{skeleton_solver_demo::spell(dot.drawn_as)} + " " + make_point_label(dot.centre)
           + make_emphasis_label(dot.emphasis);
}

std::string make_point_label(skeleton_solver_demo::canvas_point point)
{
    return std::to_string(std::lround(point.x)) + "," + std::to_string(std::lround(point.y));
}

std::string make_emphasis_label(skeleton_solver_demo::emphasis drawn_with)
{
    return drawn_with == skeleton_solver_demo::emphasis::selected ? " selected" : "";
}
}
