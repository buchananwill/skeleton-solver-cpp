use crate::ffi;

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct LibraryVersion {
    pub major: i32,
    pub minor: i32,
    pub patch: i32,
    pub string: String,
}

/// The wrapped `solver/`'s version, from its `version.h`.
pub fn library_version() -> LibraryVersion {
    ffi::library_version()
}
