//! A host that changes the floating-point environment gets a refusal and no wrong bits: the solver checks the
//! environment on each call, and the check is per thread. x86-64 only, as it sets MXCSR.

#![cfg(target_arch = "x86_64")]

use skeleton_solver_bevy::{RefusalKind, Vector2, canonicalise_for_solve};
use std::arch::asm;

const FLUSH_TO_ZERO: u32 = 1 << 15;
const DENORMALS_ARE_ZERO: u32 = 1 << 6;

fn read_mxcsr() -> u32 {
    let mut value: u32 = 0;
    // SAFETY: stores the thread's MXCSR into a live local.
    unsafe { asm!("stmxcsr [{}]", in(reg) &mut value, options(nostack)) };
    value
}

fn write_mxcsr(value: u32) {
    // SAFETY: loads a value read from MXCSR, with its reserved bits as read.
    unsafe { asm!("ldmxcsr [{}]", in(reg) &value, options(nostack)) };
}

fn triangle() -> [Vector2; 3] {
    [
        Vector2 { x: 0.0, y: 0.0 },
        Vector2 { x: 0.0, y: 10.0 },
        Vector2 { x: 10.0, y: 0.0 },
    ]
}

#[test]
fn flush_to_zero_and_denormals_are_zero_are_refused_and_restoring_them_recovers() {
    let original = read_mxcsr();
    for flags in [FLUSH_TO_ZERO, DENORMALS_ARE_ZERO] {
        write_mxcsr(original | flags);
        let outcome = canonicalise_for_solve(&triangle(), &[], None);
        write_mxcsr(original);
        let refused = outcome.map_err(|refusal| refusal.kind);
        assert_eq!(
            refused.err(),
            Some(RefusalKind::UnsupportedFloatingPointEnvironment),
            "flags {flags:#x}"
        );
    }
    assert!(canonicalise_for_solve(&triangle(), &[], None).is_ok());
}
