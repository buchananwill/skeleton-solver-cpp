//! Compiles `solver/`'s Core and Geometry sources, as the blocks of `solver/CMakeLists.txt` list them, with the C
//! interface.

use std::env;
use std::fs;
use std::path::PathBuf;

const BLOCKS: [&str; 2] = ["skeleton_solver_core", "skeleton_solver_geometry"];

fn block_sources(lists: &str, block: &str) -> Vec<String> {
    let opening = format!("add_library({block} STATIC");
    let body = lists
        .split_once(opening.as_str())
        .and_then(|(_, rest)| rest.split_once(')'))
        .map_or("", |(body, _)| body);
    let sources: Vec<String> = body.split_whitespace().map(String::from).collect();
    assert!(
        !sources.is_empty(),
        "solver/CMakeLists.txt lists no source in its {block} block"
    );
    sources
}

fn main() {
    let manifest = PathBuf::from(env::var("CARGO_MANIFEST_DIR").expect("cargo sets CARGO_MANIFEST_DIR"));
    let solver = manifest.join("../../solver");
    let shim = manifest.join("shim");
    let lists_path = solver.join("CMakeLists.txt");
    let lists =
        fs::read_to_string(&lists_path).unwrap_or_else(|error| panic!("cannot read {}: {error}", lists_path.display()));
    let sources: Vec<PathBuf> = BLOCKS
        .iter()
        .flat_map(|block| block_sources(&lists, block))
        .map(|source| solver.join(source))
        .collect();
    println!("cargo:rerun-if-changed={}", solver.display());
    println!("cargo:rerun-if-changed={}", shim.display());
    cc::Build::new()
        .cpp(true)
        .std("c++20")
        .include(solver.join("include"))
        .files(sources)
        .file(shim.join("skeleton_solver_c.cpp"))
        .compile("skeleton_solver");
}
