//! None of these checks what it is given.

use crate::ffi::{
    skeleton_solver_denormalise_area, skeleton_solver_denormalise_length, skeleton_solver_denormalise_position,
    skeleton_solver_normalise_area, skeleton_solver_normalise_length, skeleton_solver_normalise_position,
};
use crate::{Normalisation, Vector2};

pub fn normalise_position(across: &Normalisation, caller_position: Vector2) -> Vector2 {
    skeleton_solver_normalise_position(across.into(), caller_position)
}

pub fn denormalise_position(across: &Normalisation, unit_position: Vector2) -> Vector2 {
    skeleton_solver_denormalise_position(across.into(), unit_position)
}

pub fn normalise_length(across: &Normalisation, caller_length: f64) -> f64 {
    skeleton_solver_normalise_length(across.into(), caller_length)
}

pub fn denormalise_length(across: &Normalisation, unit_length: f64) -> f64 {
    skeleton_solver_denormalise_length(across.into(), unit_length)
}

pub fn normalise_area(across: &Normalisation, caller_area: f64) -> f64 {
    skeleton_solver_normalise_area(across.into(), caller_area)
}

pub fn denormalise_area(across: &Normalisation, unit_area: f64) -> f64 {
    skeleton_solver_denormalise_area(across.into(), unit_area)
}
