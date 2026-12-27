use crate::{EdgeId, ExteriorId, NodeId, Vector2};

#[derive(Clone, Debug, PartialEq)]
pub struct Node {
    pub position: Vector2,
    pub in_edges: Vec<EdgeId>,
    pub out_edges: Vec<EdgeId>,
} // its id is its index

#[derive(Clone, Debug, PartialEq)]
pub struct Edge {
    pub source: NodeId,
    pub target: Option<NodeId>,
    pub basis: Vector2,
} // its id is its index

#[derive(Clone, Debug, PartialEq)]
pub struct InteriorEdge {
    pub edge_id: EdgeId,
    pub clockwise_parent: EdgeId,
    pub widdershins_parent: EdgeId,
    pub length: f64,
    pub max_offset: Option<f64>,
    pub culled: bool,
}

#[derive(Clone, Debug, PartialEq)]
pub struct Loop {
    pub start: ExteriorId,
    pub count: i32,
}

#[derive(Clone, Debug, PartialEq)]
pub struct Graph {
    pub nodes: Vec<Node>,
    pub edges: Vec<Edge>,
    pub interior_edges: Vec<InteriorEdge>,
    pub exterior_weights: Vec<f64>,
    pub loops: Vec<Loop>, // 0 is the outline
    pub num_exterior_nodes: i32,
}
