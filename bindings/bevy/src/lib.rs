//! `solver/`'s Core for Bevy: plain data and plain functions over its hand-written C interface, which may be called
//! from any thread at once, and `SkeletonSolverPlugin`, a thin layer over them.

mod canonical;
mod ffi;
mod graph;
mod ids;
mod input;
mod normalisation;
mod plugin;
mod refusal;
mod result;
mod solve;
mod version;

pub use canonical::CanonicalPolygon;
pub use graph::{Edge, Graph, InteriorEdge, Loop, Node};
pub use ids::{CanonicalVertexIndex, EdgeId, ExteriorId, InputEdgeIndex, InputVertexIndex, LoopIndex, NodeId};
pub use input::{Hole, SolveOptions, Vector2, WindingPolicy};
pub use normalisation::{
    denormalise_area, denormalise_length, denormalise_position, normalise_area, normalise_length, normalise_position,
};
pub use plugin::{SkeletonInput, SkeletonOutcome, SkeletonSolverPlugin, solve_changed_inputs};
pub use refusal::{InputRefusal, RefusalIndex, RefusalKind};
pub use result::{
    CausalityDetail, CausalityElement, CausalityOracle, Diagnostic, DiagnosticKind, LoopMap, Normalisation,
    SolveResult, SteppedSolveResult,
};
pub use solve::{canonicalise_for_solve, is_blocking, solve_skeleton, solve_skeleton_stepped};
pub use version::{LibraryVersion, library_version};
