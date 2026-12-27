use crate::{InputRefusal, SolveOptions, SolveResult, Vector2, solve_skeleton};
use bevy_app::{App, Plugin, PostUpdate};
use bevy_ecs::component::Component;
use bevy_ecs::entity::Entity;
use bevy_ecs::query::Changed;
use bevy_ecs::system::{Commands, Query};

#[derive(Component, Clone, Debug, Default, PartialEq)]
pub struct SkeletonInput {
    pub outline: Vec<Vector2>,
    pub options: SolveOptions,
}

/// The solve of the entity's last `SkeletonInput`, which removing that input leaves in place.
#[derive(Component, Clone, Debug, PartialEq)]
pub struct SkeletonOutcome(pub Result<SolveResult, InputRefusal>);

/// Adds `solve_changed_inputs` to `PostUpdate`.
pub struct SkeletonSolverPlugin;

impl Plugin for SkeletonSolverPlugin {
    fn build(&self, app: &mut App) {
        app.add_systems(PostUpdate, solve_changed_inputs);
    }
}

/// Solves each added or changed `SkeletonInput` and inserts its `SkeletonOutcome`, replacing the previous one.
pub fn solve_changed_inputs(mut commands: Commands, inputs: Query<(Entity, &SkeletonInput), Changed<SkeletonInput>>) {
    for (entity, input) in &inputs {
        let outcome = SkeletonOutcome(solve_skeleton(&input.outline, &input.options));
        commands.entity(entity).insert(outcome);
    }
}
