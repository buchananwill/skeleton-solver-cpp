//! The crate reports the version of the `solver/` it wraps, read here from `version.h` itself.

use skeleton_solver_bevy::{LibraryVersion, library_version};
use std::fs;
use std::path::Path;

fn header_constant<'header>(header: &'header str, name: &str) -> &'header str {
    let declaration = format!("{name} = ");
    let (_, rest) = header
        .split_once(declaration.as_str())
        .unwrap_or_else(|| panic!("version.h declares no {name}"));
    rest.split_once(';')
        .map_or_else(|| panic!("{name} has no end"), |(value, _)| value.trim())
}

fn header_integer(header: &str, name: &str) -> i32 {
    let value = header_constant(header, name);
    value
        .parse()
        .unwrap_or_else(|_| panic!("{name} is not an integer: {value}"))
}

#[test]
fn library_version_matches_version_header() {
    let path = Path::new(env!("CARGO_MANIFEST_DIR")).join("../../solver/include/skeleton_solver/version.h");
    let header = fs::read_to_string(&path).unwrap_or_else(|error| panic!("cannot read {}: {error}", path.display()));
    let expected = LibraryVersion {
        major: header_integer(&header, "version_major"),
        minor: header_integer(&header, "version_minor"),
        patch: header_integer(&header, "version_patch"),
        string: header_constant(&header, "version_string").trim_matches('"').to_owned(),
    };
    assert_eq!(library_version(), expected);
}
