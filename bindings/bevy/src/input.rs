#[repr(C)] // the layout of skeleton_solver_vector2
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Vector2 {
    pub x: f64,
    pub y: f64,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum WindingPolicy {
    #[default]
    Normalise,
    AsGiven,
}

#[derive(Clone, Debug, Default, PartialEq)]
pub struct Hole {
    pub vertices: Vec<Vector2>,
    pub weights: Vec<f64>, // empty: all ones
}

#[derive(Clone, Debug, Default, PartialEq)]
pub struct SolveOptions {
    pub weights: Vec<f64>, // the outline's; empty: all ones
    pub holes: Vec<Hole>,
    pub perceptual_floor: Option<f64>, // unit space
    pub noise_floor: Option<f64>,      // unit space
    pub winding: WindingPolicy,
}
