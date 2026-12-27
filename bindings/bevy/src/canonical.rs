use crate::{CanonicalVertexIndex, Vector2};

#[derive(Clone, Debug, PartialEq)]
pub struct CanonicalPolygon {
    pub vertices: Vec<Vector2>, // the survivors, in input order, in unit space
    pub removed: i32,
    pub max_deviation: f64,                             // the largest discarded; 0 when none
    pub index_remap: Vec<Option<CanonicalVertexIndex>>, // by input vertex; none: removed
    pub pinned: i32,
    pub pinned_under_floor: i32,
}
