//! In a headless `App`, the plugin solves an added input and re-solves a changed one, each outcome as
//! `solve_skeleton` gives it.

use bevy_app::App;
use skeleton_solver_bevy::{
    SkeletonInput, SkeletonOutcome, SkeletonSolverPlugin, SolveOptions, Vector2, solve_skeleton,
};

fn square(side: f64) -> Vec<Vector2> {
    vec![
        Vector2 { x: 0.0, y: 0.0 },
        Vector2 { x: side, y: 0.0 },
        Vector2 { x: side, y: side },
        Vector2 { x: 0.0, y: side },
    ]
}

// Rust prints a double's shortest round trip with its sign, so equal text is equal bits but for a NaN's payload.
fn assert_same_bits(actual: &SkeletonOutcome, input: &SkeletonInput) {
    let expected = solve_skeleton(&input.outline, &input.options);
    assert_eq!(format!("{:?}", actual.0), format!("{expected:?}"));
}

fn outcome_of(app: &App, entity: bevy_ecs::entity::Entity) -> SkeletonOutcome {
    app.world()
        .get::<SkeletonOutcome>(entity)
        .expect("the plugin inserted an outcome")
        .clone()
}

#[test]
fn an_added_input_is_solved_and_a_changed_input_re_solved() {
    let mut app = App::new();
    app.add_plugins(SkeletonSolverPlugin);
    let first = SkeletonInput {
        outline: square(10.0),
        options: SolveOptions::default(),
    };
    let entity = app.world_mut().spawn(first.clone()).id();
    app.update();
    let solved = outcome_of(&app, entity);
    assert!(solved.0.is_ok(), "the square was refused: {:?}", solved.0);
    assert_same_bits(&solved, &first);

    let second = SkeletonInput {
        outline: square(3.0),
        options: SolveOptions::default(),
    };
    *app.world_mut()
        .get_mut::<SkeletonInput>(entity)
        .expect("the input is in place") = second.clone();
    app.update();
    let re_solved = outcome_of(&app, entity);
    assert_ne!(re_solved, solved, "the changed input was not solved again");
    assert_same_bits(&re_solved, &second);
}
