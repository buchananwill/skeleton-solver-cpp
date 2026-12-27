#pragma once

#include <cstddef>
#include <cstdint>

inline constexpr std::int32_t skeleton_solver_absent = -1; // an absent id or index

extern "C"
{
    struct skeleton_solver_vector2
    {
        double x;
        double y;
    };

    struct skeleton_solver_optional_double
    {
        bool has_value;
        double value;
    };

    // One value per library enumerator, in the library's order, and a count.
    enum class skeleton_solver_winding_policy : std::int32_t { normalise, as_given, count };

    enum class skeleton_solver_diagnostic_kind : std::int32_t {
        winding_normalised,
        vertices_canonicalised,
        step_failure,
        unresolved_edges,
        coaxial_completion,
        causality_violation,
        simultaneous_across_rings,
        multi_ring_step_refused,
        holed_topology_violation,
        holed_equal_time_violation,
        holed_time_order_violation,
        holed_planarity_violation,
        holed_unculled_self_loop,
        count,
    };

    enum class skeleton_solver_causality_oracle : std::int32_t { offset, clearance, direction, rate, count };

    enum class skeleton_solver_refusal_kind : std::int32_t {
        too_few_vertices,
        non_finite_vertex,
        weight_count,
        weight_not_finite_positive,
        weight_ratio,
        weight_change_without_corner,
        mis_wound_loop,
        loop_conflict,
        self_intersecting,
        outline_touches_itself,
        outline_without_area,
        invalid_option,
        input_too_large,
        unsupported_floating_point_environment,
        extent_out_of_range,
        count,
    };

    enum class skeleton_solver_element_kind : std::int32_t { edge, node, count };

    enum class skeleton_solver_index_kind : std::int32_t { none, vertex, edge, count };

    struct skeleton_solver_options
    {
        skeleton_solver_optional_double perceptual_floor;
        skeleton_solver_optional_double noise_floor;
        skeleton_solver_winding_policy winding;
    };

    struct skeleton_solver_normalisation
    {
        skeleton_solver_vector2 centre;
        double to_unit_scale;
        double from_unit_scale;
        bool degenerate_extent;
    };

    struct skeleton_solver_enum_counts
    {
        std::int32_t diagnostic_kinds;
        std::int32_t causality_oracles;
        std::int32_t refusal_kinds;
    };

    struct skeleton_solver_version_record
    {
        std::int32_t major;
        std::int32_t minor;
        std::int32_t patch;
        std::size_t string_length;
    };

    struct skeleton_solver_refusal_record
    {
        skeleton_solver_refusal_kind kind;
        std::int32_t loop;
        skeleton_solver_index_kind index_kind;
        std::int32_t index;
        std::size_t detail_length;
    };

    struct skeleton_solver_result_record
    {
        bool complete;
        skeleton_solver_normalisation normalisation;
        std::size_t diagnostic_count;
        std::size_t loop_map_count;
        std::size_t snapshot_count;
        bool has_first_failed_snapshot;
        std::size_t first_failed_snapshot;
    };

    struct skeleton_solver_diagnostic
    {
        skeleton_solver_diagnostic_kind kind;
        bool has_causality;
        skeleton_solver_causality_oracle oracle;
        skeleton_solver_element_kind element_kind;
        std::int32_t element_id;
        double magnitude;
        std::size_t detail_length;
    };

    struct skeleton_solver_loop_map_record
    {
        std::size_t vertex_count;
        std::size_t edge_count;
        bool reversed;
    };

    struct skeleton_solver_graph_record
    {
        std::size_t node_count;
        std::size_t node_edge_id_count;
        std::size_t edge_count;
        std::size_t interior_edge_count;
        std::size_t exterior_weight_count;
        std::size_t loop_count;
        std::int32_t num_exterior_nodes;
    };

    struct skeleton_solver_node // in_ and out_ index the graph's node edge id pool
    {
        skeleton_solver_vector2 position;
        std::size_t in_first;
        std::size_t in_count;
        std::size_t out_first;
        std::size_t out_count;
    };

    struct skeleton_solver_edge
    {
        std::int32_t source;
        std::int32_t target;
        skeleton_solver_vector2 basis;
    };

    struct skeleton_solver_interior_edge
    {
        std::int32_t edge_id;
        std::int32_t clockwise_parent;
        std::int32_t widdershins_parent;
        double length;
        skeleton_solver_optional_double max_offset;
        bool culled;
    };

    struct skeleton_solver_loop
    {
        std::int32_t start;
        std::int32_t count;
    };

    struct skeleton_solver_canonical_record
    {
        std::size_t vertex_count;
        std::size_t remap_count;
        std::int32_t removed;
        double max_deviation;
        std::int32_t pinned;
        std::int32_t pinned_under_floor;
    };

    struct skeleton_solver_outcome;   // owned: a stepped_solve_outcome
    struct skeleton_solver_canonical; // owned: a canonicalise_outcome
    struct skeleton_solver_refusal;   // borrowed from its owner
    struct skeleton_solver_graph;     // borrowed from its outcome

    // solve: loop 0 is the outline; vertices and weights hold every loop's, concatenated in loop order
    skeleton_solver_outcome* skeleton_solver_solve(skeleton_solver_vector2 const* vertices,
                                                   std::size_t const* loop_vertex_counts, double const* weights,
                                                   std::size_t const* loop_weight_counts, std::size_t loop_count,
                                                   skeleton_solver_options options) noexcept;
    skeleton_solver_outcome* skeleton_solver_solve_stepped(skeleton_solver_vector2 const* vertices,
                                                           std::size_t const* loop_vertex_counts, double const* weights,
                                                           std::size_t const* loop_weight_counts,
                                                           std::size_t loop_count,
                                                           skeleton_solver_options options) noexcept;
    skeleton_solver_canonical* skeleton_solver_canonicalise(skeleton_solver_vector2 const* vertices,
                                                            std::size_t vertex_count, double const* weights,
                                                            std::size_t weight_count,
                                                            skeleton_solver_optional_double perceptual_floor) noexcept;

    // free
    void skeleton_solver_outcome_free(skeleton_solver_outcome* outcome) noexcept;
    void skeleton_solver_canonical_free(skeleton_solver_canonical* canonical) noexcept;

    // borrow: null where there is none
    skeleton_solver_refusal const* skeleton_solver_outcome_refusal(skeleton_solver_outcome const* outcome) noexcept;
    skeleton_solver_refusal const*
    skeleton_solver_canonical_refusal(skeleton_solver_canonical const* canonical) noexcept;
    skeleton_solver_graph const* skeleton_solver_outcome_graph(skeleton_solver_outcome const* outcome) noexcept;
    skeleton_solver_graph const* skeleton_solver_outcome_snapshot(skeleton_solver_outcome const* outcome,
                                                                  std::size_t index) noexcept;

    // read
    skeleton_solver_refusal_record skeleton_solver_refusal_read(skeleton_solver_refusal const* refusal) noexcept;
    skeleton_solver_result_record skeleton_solver_outcome_read(skeleton_solver_outcome const* outcome) noexcept;
    skeleton_solver_loop_map_record skeleton_solver_outcome_loop_map_read(skeleton_solver_outcome const* outcome,
                                                                          std::size_t index) noexcept;
    skeleton_solver_graph_record skeleton_solver_graph_read(skeleton_solver_graph const* graph) noexcept;
    skeleton_solver_canonical_record
    skeleton_solver_canonical_read(skeleton_solver_canonical const* canonical) noexcept;
    skeleton_solver_version_record skeleton_solver_version() noexcept;
    skeleton_solver_enum_counts skeleton_solver_enum_count() noexcept;

    // fill: writes exactly the count its read gave into a buffer the caller owns
    void skeleton_solver_refusal_detail(skeleton_solver_refusal const* refusal, char* out) noexcept;
    void skeleton_solver_outcome_diagnostics(skeleton_solver_outcome const* outcome,
                                             skeleton_solver_diagnostic* out) noexcept;
    void skeleton_solver_outcome_diagnostic_detail(skeleton_solver_outcome const* outcome, std::size_t index,
                                                   char* out) noexcept;
    void skeleton_solver_outcome_loop_map_vertices(skeleton_solver_outcome const* outcome, std::size_t index,
                                                   std::int32_t* out) noexcept;
    void skeleton_solver_outcome_loop_map_edges(skeleton_solver_outcome const* outcome, std::size_t index,
                                                std::int32_t* out) noexcept;
    void skeleton_solver_graph_nodes(skeleton_solver_graph const* graph, skeleton_solver_node* out) noexcept;
    void skeleton_solver_graph_node_edge_ids(skeleton_solver_graph const* graph, std::int32_t* out) noexcept;
    void skeleton_solver_graph_edges(skeleton_solver_graph const* graph, skeleton_solver_edge* out) noexcept;
    void skeleton_solver_graph_interior_edges(skeleton_solver_graph const* graph,
                                              skeleton_solver_interior_edge* out) noexcept;
    void skeleton_solver_graph_exterior_weights(skeleton_solver_graph const* graph, double* out) noexcept;
    void skeleton_solver_graph_loops(skeleton_solver_graph const* graph, skeleton_solver_loop* out) noexcept;
    void skeleton_solver_canonical_vertices(skeleton_solver_canonical const* canonical,
                                            skeleton_solver_vector2* out) noexcept;
    void skeleton_solver_canonical_remap(skeleton_solver_canonical const* canonical, std::int32_t* out) noexcept;
    void skeleton_solver_version_string(char* out) noexcept;

    // call
    bool skeleton_solver_is_blocking(skeleton_solver_diagnostic_kind diagnostic_kind) noexcept;
    skeleton_solver_vector2 skeleton_solver_normalise_position(skeleton_solver_normalisation across,
                                                               skeleton_solver_vector2 caller_position) noexcept;
    skeleton_solver_vector2 skeleton_solver_denormalise_position(skeleton_solver_normalisation across,
                                                                 skeleton_solver_vector2 unit_position) noexcept;
    double skeleton_solver_normalise_length(skeleton_solver_normalisation across, double caller_length) noexcept;
    double skeleton_solver_denormalise_length(skeleton_solver_normalisation across, double unit_length) noexcept;
    double skeleton_solver_normalise_area(skeleton_solver_normalisation across, double caller_area) noexcept;
    double skeleton_solver_denormalise_area(skeleton_solver_normalisation across, double unit_area) noexcept;
}
