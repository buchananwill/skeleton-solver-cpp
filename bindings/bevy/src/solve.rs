use crate::ffi::{self, SolveRoute};
use crate::{CanonicalPolygon, DiagnosticKind, InputRefusal, SolveOptions, SolveResult, SteppedSolveResult, Vector2};

/// The straight skeleton in the caller's space: a solve that could not finish has `complete` false.
pub fn solve_skeleton(outline: &[Vector2], options: &SolveOptions) -> Result<SolveResult, InputRefusal> {
    ffi::solve(outline, options, SolveRoute::Plain).map(|stepped| stepped.result)
}

/// `solve_skeleton` with a snapshot of the graph after initialisation and after every step; its `result` is the same
/// bit for bit.
pub fn solve_skeleton_stepped(outline: &[Vector2], options: &SolveOptions) -> Result<SteppedSolveResult, InputRefusal> {
    ffi::solve(outline, options, SolveRoute::Stepped)
}

/// The polygon's vertices are in unit space.
pub fn canonicalise_for_solve(
    vertices: &[Vector2],
    weights: &[f64],
    perceptual_floor: Option<f64>,
) -> Result<CanonicalPolygon, InputRefusal> {
    ffi::canonicalise(vertices, weights, perceptual_floor)
}

pub fn is_blocking(kind: DiagnosticKind) -> bool {
    ffi::is_blocking(kind)
}
