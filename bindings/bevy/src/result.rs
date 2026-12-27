use crate::{EdgeId, Graph, NodeId, Vector2};

#[derive(Clone, Debug, PartialEq)]
pub struct LoopMap {
    pub vertex_to_node: Vec<Option<NodeId>>, // none: removed
    pub edge_to_edge: Vec<EdgeId>,
    pub reversed: bool,
}

#[derive(Clone, Debug, PartialEq)]
pub struct Normalisation {
    pub centre: Vector2,
    pub to_unit_scale: f64,
    pub from_unit_scale: f64,
    pub degenerate_extent: bool,
}

#[non_exhaustive]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum DiagnosticKind {
    WindingNormalised,
    VerticesCanonicalised,
    StepFailure,
    UnresolvedEdges,
    CoaxialCompletion,
    CausalityViolation,
    SimultaneousAcrossRings,
    MultiRingStepRefused,
    HoledTopologyViolation,
    HoledEqualTimeViolation,
    HoledTimeOrderViolation,
    HoledPlanarityViolation,
    HoledUnculledSelfLoop,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum CausalityOracle {
    Offset,
    Clearance,
    Direction,
    Rate,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum CausalityElement {
    Edge(EdgeId),
    Node(NodeId),
} // a node for clearance, an interior edge otherwise

#[derive(Clone, Debug, PartialEq)]
pub struct CausalityDetail {
    pub oracle: CausalityOracle,
    pub element_id: CausalityElement,
    pub magnitude: f64, // unit space
}

#[derive(Clone, Debug, PartialEq)]
pub struct Diagnostic {
    pub kind: DiagnosticKind,
    pub detail: String, // for people; not a contract
    pub causality: Option<CausalityDetail>,
}

#[derive(Clone, Debug, PartialEq)]
pub struct SolveResult {
    pub graph: Graph,
    pub diagnostics: Vec<Diagnostic>,
    pub loop_maps: Vec<LoopMap>,
    pub normalisation: Normalisation,
    pub complete: bool,
}

#[derive(Clone, Debug, PartialEq)]
pub struct SteppedSolveResult {
    pub snapshots: Vec<Graph>,
    pub result: SolveResult,
    pub first_failed_snapshot: Option<usize>,
}
