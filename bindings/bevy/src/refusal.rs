use crate::{InputEdgeIndex, InputVertexIndex, LoopIndex};

#[non_exhaustive]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum RefusalKind {
    TooFewVertices,
    NonFiniteVertex,
    WeightCount,
    WeightNotFinitePositive,
    WeightRatio,
    WeightChangeWithoutCorner,
    MisWoundLoop,
    LoopConflict,
    SelfIntersecting,
    OutlineTouchesItself,
    OutlineWithoutArea,
    InvalidOption,
    InputTooLarge,
    UnsupportedFloatingPointEnvironment,
    ExtentOutOfRange,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum RefusalIndex {
    Vertex(InputVertexIndex),
    Edge(InputEdgeIndex),
} // an edge for a weight

#[derive(Clone, Debug, PartialEq)]
pub struct InputRefusal {
    pub kind: RefusalKind,
    pub loop_index: Option<LoopIndex>,
    pub index: Option<RefusalIndex>,
    pub detail: String, // for people; not a contract
}
