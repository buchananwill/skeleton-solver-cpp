//! The C interface of `shim/skeleton_solver_c.h` under its C names, and the conversions into the public types. Every
//! `unsafe` block of the crate is here, and every handle is freed before the function that made it returns.

use crate::{
    CanonicalPolygon, CanonicalVertexIndex, CausalityDetail, CausalityElement, CausalityOracle, Diagnostic,
    DiagnosticKind, Edge, EdgeId, ExteriorId, Graph, InputEdgeIndex, InputRefusal, InputVertexIndex, InteriorEdge,
    LibraryVersion, Loop, LoopIndex, LoopMap, Node, NodeId, Normalisation, RefusalIndex, RefusalKind, SolveOptions,
    SolveResult, SteppedSolveResult, Vector2, WindingPolicy,
};
use std::ffi::c_char;

const ABSENT: i32 = -1;
const ELEMENT_KIND_EDGE: i32 = 0;
const ELEMENT_KIND_NODE: i32 = 1;
const INDEX_KIND_NONE: i32 = 0;
const INDEX_KIND_VERTEX: i32 = 1;
const INDEX_KIND_EDGE: i32 = 2;

// Each table lists its enum's variants in the order of the C enum, whose value is the index.
const WINDING_POLICIES: [WindingPolicy; 2] = [WindingPolicy::Normalise, WindingPolicy::AsGiven];
const DIAGNOSTIC_KINDS: [DiagnosticKind; 13] = [
    DiagnosticKind::WindingNormalised,
    DiagnosticKind::VerticesCanonicalised,
    DiagnosticKind::StepFailure,
    DiagnosticKind::UnresolvedEdges,
    DiagnosticKind::CoaxialCompletion,
    DiagnosticKind::CausalityViolation,
    DiagnosticKind::SimultaneousAcrossRings,
    DiagnosticKind::MultiRingStepRefused,
    DiagnosticKind::HoledTopologyViolation,
    DiagnosticKind::HoledEqualTimeViolation,
    DiagnosticKind::HoledTimeOrderViolation,
    DiagnosticKind::HoledPlanarityViolation,
    DiagnosticKind::HoledUnculledSelfLoop,
];
const CAUSALITY_ORACLES: [CausalityOracle; 4] = [
    CausalityOracle::Offset,
    CausalityOracle::Clearance,
    CausalityOracle::Direction,
    CausalityOracle::Rate,
];
const REFUSAL_KINDS: [RefusalKind; 15] = [
    RefusalKind::TooFewVertices,
    RefusalKind::NonFiniteVertex,
    RefusalKind::WeightCount,
    RefusalKind::WeightNotFinitePositive,
    RefusalKind::WeightRatio,
    RefusalKind::WeightChangeWithoutCorner,
    RefusalKind::MisWoundLoop,
    RefusalKind::LoopConflict,
    RefusalKind::SelfIntersecting,
    RefusalKind::OutlineTouchesItself,
    RefusalKind::OutlineWithoutArea,
    RefusalKind::InvalidOption,
    RefusalKind::InputTooLarge,
    RefusalKind::UnsupportedFloatingPointEnvironment,
    RefusalKind::ExtentOutOfRange,
];
const DIAGNOSTIC_KIND: &str = "skeleton_solver_diagnostic_kind";
const CAUSALITY_ORACLE: &str = "skeleton_solver_causality_oracle";
const REFUSAL_KIND: &str = "skeleton_solver_refusal_kind";

#[repr(C)]
#[derive(Clone, Copy, Default)]
struct SkeletonSolverOptionalDouble {
    has_value: bool,
    value: f64,
}

#[repr(C)]
struct SkeletonSolverOptions {
    perceptual_floor: SkeletonSolverOptionalDouble,
    noise_floor: SkeletonSolverOptionalDouble,
    winding: i32,
}

#[repr(C)]
#[derive(Clone, Copy)]
pub(crate) struct SkeletonSolverNormalisation {
    centre: Vector2,
    to_unit_scale: f64,
    from_unit_scale: f64,
    degenerate_extent: bool,
}

#[repr(C)]
struct SkeletonSolverVersionRecord {
    major: i32,
    minor: i32,
    patch: i32,
    string_length: usize,
}

#[repr(C)]
struct SkeletonSolverRefusalRecord {
    kind: i32,
    r#loop: i32,
    index_kind: i32,
    index: i32,
    detail_length: usize,
}

#[repr(C)]
struct SkeletonSolverResultRecord {
    complete: bool,
    normalisation: SkeletonSolverNormalisation,
    diagnostic_count: usize,
    loop_map_count: usize,
    snapshot_count: usize,
    has_first_failed_snapshot: bool,
    first_failed_snapshot: usize,
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
struct SkeletonSolverDiagnostic {
    kind: i32,
    has_causality: bool,
    oracle: i32,
    element_kind: i32,
    element_id: i32,
    magnitude: f64,
    detail_length: usize,
}

#[repr(C)]
struct SkeletonSolverLoopMapRecord {
    vertex_count: usize,
    edge_count: usize,
    reversed: bool,
}

#[repr(C)]
struct SkeletonSolverGraphRecord {
    node_count: usize,
    node_edge_id_count: usize,
    edge_count: usize,
    interior_edge_count: usize,
    exterior_weight_count: usize,
    loop_count: usize,
    num_exterior_nodes: i32,
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
struct SkeletonSolverNode {
    position: Vector2,
    in_first: usize,
    in_count: usize,
    out_first: usize,
    out_count: usize,
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
struct SkeletonSolverEdge {
    source: i32,
    target: i32,
    basis: Vector2,
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
struct SkeletonSolverInteriorEdge {
    edge_id: i32,
    clockwise_parent: i32,
    widdershins_parent: i32,
    length: f64,
    max_offset: SkeletonSolverOptionalDouble,
    culled: bool,
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
struct SkeletonSolverLoop {
    start: i32,
    count: i32,
}

#[repr(C)]
struct SkeletonSolverCanonicalRecord {
    vertex_count: usize,
    remap_count: usize,
    removed: i32,
    max_deviation: f64,
    pinned: i32,
    pinned_under_floor: i32,
}

#[repr(C)]
struct SkeletonSolverOutcome {
    _opaque: [u8; 0],
}

#[repr(C)]
struct SkeletonSolverCanonical {
    _opaque: [u8; 0],
}

#[repr(C)]
struct SkeletonSolverRefusal {
    _opaque: [u8; 0],
}

#[repr(C)]
struct SkeletonSolverGraph {
    _opaque: [u8; 0],
}

// A function declared `safe` takes and returns plain values alone.
unsafe extern "C" {
    fn skeleton_solver_solve(
        vertices: *const Vector2,
        loop_vertex_counts: *const usize,
        weights: *const f64,
        loop_weight_counts: *const usize,
        loop_count: usize,
        options: SkeletonSolverOptions,
    ) -> *mut SkeletonSolverOutcome;
    fn skeleton_solver_solve_stepped(
        vertices: *const Vector2,
        loop_vertex_counts: *const usize,
        weights: *const f64,
        loop_weight_counts: *const usize,
        loop_count: usize,
        options: SkeletonSolverOptions,
    ) -> *mut SkeletonSolverOutcome;
    fn skeleton_solver_canonicalise(
        vertices: *const Vector2,
        vertex_count: usize,
        weights: *const f64,
        weight_count: usize,
        perceptual_floor: SkeletonSolverOptionalDouble,
    ) -> *mut SkeletonSolverCanonical;
    fn skeleton_solver_outcome_free(outcome: *mut SkeletonSolverOutcome);
    fn skeleton_solver_canonical_free(canonical: *mut SkeletonSolverCanonical);
    fn skeleton_solver_outcome_refusal(outcome: *const SkeletonSolverOutcome) -> *const SkeletonSolverRefusal;
    fn skeleton_solver_canonical_refusal(canonical: *const SkeletonSolverCanonical) -> *const SkeletonSolverRefusal;
    fn skeleton_solver_outcome_graph(outcome: *const SkeletonSolverOutcome) -> *const SkeletonSolverGraph;
    fn skeleton_solver_outcome_snapshot(
        outcome: *const SkeletonSolverOutcome,
        index: usize,
    ) -> *const SkeletonSolverGraph;
    fn skeleton_solver_refusal_read(refusal: *const SkeletonSolverRefusal) -> SkeletonSolverRefusalRecord;
    fn skeleton_solver_outcome_read(outcome: *const SkeletonSolverOutcome) -> SkeletonSolverResultRecord;
    fn skeleton_solver_outcome_loop_map_read(
        outcome: *const SkeletonSolverOutcome,
        index: usize,
    ) -> SkeletonSolverLoopMapRecord;
    fn skeleton_solver_graph_read(graph: *const SkeletonSolverGraph) -> SkeletonSolverGraphRecord;
    fn skeleton_solver_canonical_read(canonical: *const SkeletonSolverCanonical) -> SkeletonSolverCanonicalRecord;
    safe fn skeleton_solver_version() -> SkeletonSolverVersionRecord;
    fn skeleton_solver_refusal_detail(refusal: *const SkeletonSolverRefusal, out: *mut c_char);
    fn skeleton_solver_outcome_diagnostics(outcome: *const SkeletonSolverOutcome, out: *mut SkeletonSolverDiagnostic);
    fn skeleton_solver_outcome_diagnostic_detail(outcome: *const SkeletonSolverOutcome, index: usize, out: *mut c_char);
    fn skeleton_solver_outcome_loop_map_vertices(outcome: *const SkeletonSolverOutcome, index: usize, out: *mut i32);
    fn skeleton_solver_outcome_loop_map_edges(outcome: *const SkeletonSolverOutcome, index: usize, out: *mut i32);
    fn skeleton_solver_graph_nodes(graph: *const SkeletonSolverGraph, out: *mut SkeletonSolverNode);
    fn skeleton_solver_graph_node_edge_ids(graph: *const SkeletonSolverGraph, out: *mut i32);
    fn skeleton_solver_graph_edges(graph: *const SkeletonSolverGraph, out: *mut SkeletonSolverEdge);
    fn skeleton_solver_graph_interior_edges(graph: *const SkeletonSolverGraph, out: *mut SkeletonSolverInteriorEdge);
    fn skeleton_solver_graph_exterior_weights(graph: *const SkeletonSolverGraph, out: *mut f64);
    fn skeleton_solver_graph_loops(graph: *const SkeletonSolverGraph, out: *mut SkeletonSolverLoop);
    fn skeleton_solver_canonical_vertices(canonical: *const SkeletonSolverCanonical, out: *mut Vector2);
    fn skeleton_solver_canonical_remap(canonical: *const SkeletonSolverCanonical, out: *mut i32);
    fn skeleton_solver_version_string(out: *mut c_char);
    safe fn skeleton_solver_is_blocking(diagnostic_kind: i32) -> bool;
    pub(crate) safe fn skeleton_solver_normalise_position(
        across: SkeletonSolverNormalisation,
        caller_position: Vector2,
    ) -> Vector2;
    pub(crate) safe fn skeleton_solver_denormalise_position(
        across: SkeletonSolverNormalisation,
        unit_position: Vector2,
    ) -> Vector2;
    pub(crate) safe fn skeleton_solver_normalise_length(across: SkeletonSolverNormalisation, caller_length: f64)
    -> f64;
    pub(crate) safe fn skeleton_solver_denormalise_length(across: SkeletonSolverNormalisation, unit_length: f64)
    -> f64;
    pub(crate) safe fn skeleton_solver_normalise_area(across: SkeletonSolverNormalisation, caller_area: f64) -> f64;
    pub(crate) safe fn skeleton_solver_denormalise_area(across: SkeletonSolverNormalisation, unit_area: f64) -> f64;
}

pub(crate) enum SolveRoute {
    Plain,
    Stepped,
}

/// An owned handle, freed when dropped.
struct Owned<Handle> {
    handle: *mut Handle,
    free: unsafe extern "C" fn(*mut Handle),
}

impl<Handle> Drop for Owned<Handle> {
    fn drop(&mut self) {
        // SAFETY: the handle came from the solve or canonicalise this `free` pairs with, and is freed once, here.
        unsafe { (self.free)(self.handle) }
    }
}

impl From<&Normalisation> for SkeletonSolverNormalisation {
    fn from(across: &Normalisation) -> Self {
        Self {
            centre: across.centre,
            to_unit_scale: across.to_unit_scale,
            from_unit_scale: across.from_unit_scale,
            degenerate_extent: across.degenerate_extent,
        }
    }
}

impl From<SkeletonSolverNormalisation> for Normalisation {
    fn from(across: SkeletonSolverNormalisation) -> Self {
        Self {
            centre: across.centre,
            to_unit_scale: across.to_unit_scale,
            from_unit_scale: across.from_unit_scale,
            degenerate_extent: across.degenerate_extent,
        }
    }
}

fn from_c<T: Copy>(table: &[T], name: &str, value: i32) -> T {
    let known = usize::try_from(value).ok().and_then(|index| table.get(index));
    *known.unwrap_or_else(|| panic!("{name} {value} is unknown to this crate"))
}

fn to_c<T: PartialEq>(table: &[T], variant: T) -> i32 {
    let index = table
        .iter()
        .position(|each| *each == variant)
        .expect("every variant is in its table");
    i32::try_from(index).expect("a table is shorter than i32::MAX")
}

fn present(value: i32) -> Option<i32> {
    (value != ABSENT).then_some(value)
}

fn optional(value: Option<f64>) -> SkeletonSolverOptionalDouble {
    SkeletonSolverOptionalDouble {
        has_value: value.is_some(),
        value: value.unwrap_or_default(),
    }
}

/// A buffer of `count` values, written by `fill`.
fn filled<T: Clone + Default>(count: usize, fill: impl FnOnce(*mut T)) -> Vec<T> {
    let mut buffer = vec![T::default(); count];
    fill(buffer.as_mut_ptr());
    buffer
}

fn text(length: usize, fill: impl FnOnce(*mut c_char)) -> String {
    String::from_utf8_lossy(&filled::<u8>(length, |out| fill(out.cast()))).into_owned()
}

pub(crate) fn solve(
    outline: &[Vector2],
    options: &SolveOptions,
    route: SolveRoute,
) -> Result<SteppedSolveResult, InputRefusal> {
    let holes = options
        .holes
        .iter()
        .map(|hole| (hole.vertices.as_slice(), hole.weights.as_slice()));
    let loops: Vec<(&[Vector2], &[f64])> = std::iter::once((outline, options.weights.as_slice()))
        .chain(holes)
        .collect();
    let vertices: Vec<Vector2> = loops
        .iter()
        .flat_map(|(loop_vertices, _)| loop_vertices.iter().copied())
        .collect();
    let weights: Vec<f64> = loops
        .iter()
        .flat_map(|(_, loop_weights)| loop_weights.iter().copied())
        .collect();
    let vertex_counts: Vec<usize> = loops.iter().map(|(loop_vertices, _)| loop_vertices.len()).collect();
    let weight_counts: Vec<usize> = loops.iter().map(|(_, loop_weights)| loop_weights.len()).collect();
    let settings = SkeletonSolverOptions {
        perceptual_floor: optional(options.perceptual_floor),
        noise_floor: optional(options.noise_floor),
        winding: to_c(&WINDING_POLICIES, options.winding),
    };
    let solve_route = match route {
        SolveRoute::Plain => skeleton_solver_solve,
        SolveRoute::Stepped => skeleton_solver_solve_stepped,
    };
    // SAFETY: each pointer is to a live vector of this function, and the counts sum to the vectors' lengths.
    let handle = unsafe {
        solve_route(
            vertices.as_ptr(),
            vertex_counts.as_ptr(),
            weights.as_ptr(),
            weight_counts.as_ptr(),
            loops.len(),
            settings,
        )
    };
    let outcome = Owned {
        handle,
        free: skeleton_solver_outcome_free,
    };
    read_outcome(outcome.handle)
}

fn read_outcome(outcome: *const SkeletonSolverOutcome) -> Result<SteppedSolveResult, InputRefusal> {
    // SAFETY: the outcome is live; this borrow is the outcome's own.
    let refusal = unsafe { skeleton_solver_outcome_refusal(outcome) };
    if !refusal.is_null() {
        return Err(read_refusal(refusal));
    }
    // SAFETY: the outcome is live and holds a result, as it holds no refusal.
    let record = unsafe { skeleton_solver_outcome_read(outcome) };
    // SAFETY: the outcome holds a result, and the buffer holds the count its read gave.
    let diagnostics = filled(record.diagnostic_count, |out| unsafe {
        skeleton_solver_outcome_diagnostics(outcome, out)
    });
    // SAFETY: the outcome holds a result, whose graph it lends.
    let graph = read_graph(unsafe { skeleton_solver_outcome_graph(outcome) });
    Ok(SteppedSolveResult {
        // SAFETY: each index is below the snapshot count the read gave.
        snapshots: (0..record.snapshot_count)
            .map(|index| read_graph(unsafe { skeleton_solver_outcome_snapshot(outcome, index) }))
            .collect(),
        result: SolveResult {
            graph,
            diagnostics: diagnostics
                .iter()
                .enumerate()
                .map(|(index, each)| read_diagnostic(outcome, index, each))
                .collect(),
            loop_maps: (0..record.loop_map_count)
                .map(|index| read_loop_map(outcome, index))
                .collect(),
            normalisation: record.normalisation.into(),
            complete: record.complete,
        },
        first_failed_snapshot: record.has_first_failed_snapshot.then_some(record.first_failed_snapshot),
    })
}

fn read_diagnostic(outcome: *const SkeletonSolverOutcome, index: usize, each: &SkeletonSolverDiagnostic) -> Diagnostic {
    let element_id = match each.element_kind {
        ELEMENT_KIND_EDGE => CausalityElement::Edge(EdgeId(each.element_id)),
        ELEMENT_KIND_NODE => CausalityElement::Node(NodeId(each.element_id)),
        other => panic!("skeleton_solver_element_kind {other} is unknown to this crate"),
    };
    Diagnostic {
        kind: from_c(&DIAGNOSTIC_KINDS, DIAGNOSTIC_KIND, each.kind),
        // SAFETY: the outcome holds a result with this diagnostic, and the buffer holds its detail's length.
        detail: text(each.detail_length, |out| unsafe {
            skeleton_solver_outcome_diagnostic_detail(outcome, index, out)
        }),
        causality: each.has_causality.then(|| CausalityDetail {
            oracle: from_c(&CAUSALITY_ORACLES, CAUSALITY_ORACLE, each.oracle),
            element_id,
            magnitude: each.magnitude,
        }),
    }
}

fn read_loop_map(outcome: *const SkeletonSolverOutcome, index: usize) -> LoopMap {
    // SAFETY: the outcome holds a result with this loop map.
    let record = unsafe { skeleton_solver_outcome_loop_map_read(outcome, index) };
    // SAFETY: as above, and the buffer holds the vertex count the read gave.
    let vertices = filled(record.vertex_count, |out| unsafe {
        skeleton_solver_outcome_loop_map_vertices(outcome, index, out)
    });
    // SAFETY: as above, and the buffer holds the edge count the read gave.
    let edges = filled(record.edge_count, |out| unsafe {
        skeleton_solver_outcome_loop_map_edges(outcome, index, out)
    });
    LoopMap {
        vertex_to_node: vertices.into_iter().map(|node| present(node).map(NodeId)).collect(),
        edge_to_edge: edges.into_iter().map(EdgeId).collect(),
        reversed: record.reversed,
    }
}

fn read_graph(graph: *const SkeletonSolverGraph) -> Graph {
    // SAFETY: the graph is lent by a live outcome, as in each call below.
    let record = unsafe { skeleton_solver_graph_read(graph) };
    // SAFETY: the buffer holds the node edge id count the read gave.
    let pool = filled(record.node_edge_id_count, |out| unsafe {
        skeleton_solver_graph_node_edge_ids(graph, out)
    });
    // SAFETY: the buffer holds the node count the read gave.
    let nodes = filled(record.node_count, |out| unsafe {
        skeleton_solver_graph_nodes(graph, out)
    });
    // SAFETY: the buffer holds the edge count the read gave.
    let edges = filled(record.edge_count, |out| unsafe {
        skeleton_solver_graph_edges(graph, out)
    });
    // SAFETY: the buffer holds the interior edge count the read gave.
    let interior_edges = filled(record.interior_edge_count, |out| unsafe {
        skeleton_solver_graph_interior_edges(graph, out)
    });
    // SAFETY: the buffer holds the loop count the read gave.
    let loops = filled(record.loop_count, |out| unsafe {
        skeleton_solver_graph_loops(graph, out)
    });
    let edge_ids = |first: usize, count: usize| -> Vec<EdgeId> {
        pool[first..first + count].iter().copied().map(EdgeId).collect()
    };
    Graph {
        nodes: nodes
            .iter()
            .map(|node: &SkeletonSolverNode| Node {
                position: node.position,
                in_edges: edge_ids(node.in_first, node.in_count),
                out_edges: edge_ids(node.out_first, node.out_count),
            })
            .collect(),
        edges: edges
            .iter()
            .map(|edge| Edge {
                source: NodeId(edge.source),
                target: present(edge.target).map(NodeId),
                basis: edge.basis,
            })
            .collect(),
        interior_edges: interior_edges
            .iter()
            .map(|edge| InteriorEdge {
                edge_id: EdgeId(edge.edge_id),
                clockwise_parent: EdgeId(edge.clockwise_parent),
                widdershins_parent: EdgeId(edge.widdershins_parent),
                length: edge.length,
                max_offset: edge.max_offset.has_value.then_some(edge.max_offset.value),
                culled: edge.culled,
            })
            .collect(),
        // SAFETY: the buffer holds the exterior weight count the read gave.
        exterior_weights: filled(record.exterior_weight_count, |out| unsafe {
            skeleton_solver_graph_exterior_weights(graph, out)
        }),
        loops: loops
            .iter()
            .map(|each| Loop {
                start: ExteriorId(each.start),
                count: each.count,
            })
            .collect(),
        num_exterior_nodes: record.num_exterior_nodes,
    }
}

fn read_refusal(refusal: *const SkeletonSolverRefusal) -> InputRefusal {
    // SAFETY: the refusal is lent by a live owner, as in the call below.
    let record = unsafe { skeleton_solver_refusal_read(refusal) };
    let index = match record.index_kind {
        INDEX_KIND_NONE => None,
        INDEX_KIND_VERTEX => Some(RefusalIndex::Vertex(InputVertexIndex(record.index))),
        INDEX_KIND_EDGE => Some(RefusalIndex::Edge(InputEdgeIndex(record.index))),
        other => panic!("skeleton_solver_index_kind {other} is unknown to this crate"),
    };
    InputRefusal {
        kind: from_c(&REFUSAL_KINDS, REFUSAL_KIND, record.kind),
        loop_index: present(record.r#loop).map(LoopIndex),
        index,
        // SAFETY: the buffer holds the detail length the read gave.
        detail: text(record.detail_length, |out| unsafe {
            skeleton_solver_refusal_detail(refusal, out)
        }),
    }
}

pub(crate) fn canonicalise(
    vertices: &[Vector2],
    weights: &[f64],
    perceptual_floor: Option<f64>,
) -> Result<CanonicalPolygon, InputRefusal> {
    // SAFETY: each pointer and count describe a live slice.
    let handle = unsafe {
        skeleton_solver_canonicalise(
            vertices.as_ptr(),
            vertices.len(),
            weights.as_ptr(),
            weights.len(),
            optional(perceptual_floor),
        )
    };
    let canonical = Owned {
        handle,
        free: skeleton_solver_canonical_free,
    };
    // SAFETY: the handle is live; this borrow is its own.
    let refusal = unsafe { skeleton_solver_canonical_refusal(canonical.handle) };
    if !refusal.is_null() {
        return Err(read_refusal(refusal));
    }
    // SAFETY: the handle is live and holds a polygon, as it holds no refusal.
    let record = unsafe { skeleton_solver_canonical_read(canonical.handle) };
    // SAFETY: as above, and the buffer holds the remap count the read gave.
    let remap = filled(record.remap_count, |out| unsafe {
        skeleton_solver_canonical_remap(canonical.handle, out)
    });
    Ok(CanonicalPolygon {
        // SAFETY: as above, and the buffer holds the vertex count the read gave.
        vertices: filled(record.vertex_count, |out| unsafe {
            skeleton_solver_canonical_vertices(canonical.handle, out)
        }),
        removed: record.removed,
        max_deviation: record.max_deviation,
        index_remap: remap
            .into_iter()
            .map(|index| present(index).map(CanonicalVertexIndex))
            .collect(),
        pinned: record.pinned,
        pinned_under_floor: record.pinned_under_floor,
    })
}

pub(crate) fn is_blocking(kind: DiagnosticKind) -> bool {
    skeleton_solver_is_blocking(to_c(&DIAGNOSTIC_KINDS, kind))
}

pub(crate) fn library_version() -> LibraryVersion {
    let record = skeleton_solver_version();
    LibraryVersion {
        major: record.major,
        minor: record.minor,
        patch: record.patch,
        // SAFETY: the buffer holds the string length the read gave.
        string: text(record.string_length, |out| unsafe {
            skeleton_solver_version_string(out)
        }),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[repr(C)]
    struct SkeletonSolverEnumCounts {
        diagnostic_kinds: i32,
        causality_oracles: i32,
        refusal_kinds: i32,
    }

    // A function declared `safe` takes and returns plain values alone.
    unsafe extern "C" {
        safe fn skeleton_solver_enum_count() -> SkeletonSolverEnumCounts;
    }

    fn assert_converts_and_back<T: Copy + PartialEq>(table: &[T], name: &str, count: i32) {
        assert_eq!(i32::try_from(table.len()), Ok(count), "{name} has another count in C");
        for value in 0..count {
            assert_eq!(to_c(table, from_c(table, name, value)), value, "{name} {value}");
        }
    }

    #[test]
    fn every_c_enum_value_converts_and_back() {
        let counts = skeleton_solver_enum_count();
        assert_converts_and_back(&DIAGNOSTIC_KINDS, DIAGNOSTIC_KIND, counts.diagnostic_kinds);
        assert_converts_and_back(&CAUSALITY_ORACLES, CAUSALITY_ORACLE, counts.causality_oracles);
        assert_converts_and_back(&REFUSAL_KINDS, REFUSAL_KIND, counts.refusal_kinds);
    }
}
