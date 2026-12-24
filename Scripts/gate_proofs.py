"""The gate's proof of its own detectors on plants (foundation decision 35; warning decisions 14 and 17; single-loop
proof decision 26): the parity check, the build modes, the warnings and the preflight. The source checks' plants are
`gate_plants`', the picture check's are tooling tests, and the ThreadSanitizer row proves itself. The other detectors'
plants are `gate_proof_guard`'s, `gate_proof_programs`' and `gate_proof_window`'s.

Every plant is made in the snapshot or a copy of it, which the gate owns, and runs after the stages that read what it
changes.
"""

from __future__ import annotations

import math
import re
from collections.abc import Sequence

import builds
import gate_objects
import gate_runs
import hosts
import judging
import pictures
import programs
import sessions
from gate_sites import (SNAPSHOT, TOOLCHAIN_PRESETS, build_directory, compile_entry, deleted, on, planted, require,
                        require_fails, run_words)
from sessions import Session

MODE_PRESETS = (*TOOLCHAIN_PRESETS, *(preset for preset in hosts.PRESETS if preset.endswith("_exceptions_rtti")))
NONZERO_COORDINATE = re.compile(r"(?m)^(node \d+ (?:0 )?)((?!0 |0$)\S+)")
PROBES = SNAPSHOT / "tests" / "probes"
MODE_SOURCE = "version_tests.cpp"  # any one test source of the compile database
EXCEPTIONS_REFUSAL = "exceptions switch is not the one"  # build_mode_check.h's words
RTTI_REFUSAL = "RTTI switch is not the one"


def changed_by_one_bit(text: str) -> str:
    """The first coordinate that is not zero, among the record's nodes, moved one unit in the last place."""
    def moved(found: re.Match[str]) -> str:
        return f"{found[1]}{math.nextafter(float(found[2]), math.inf)!r}"

    return NONZERO_COORDINATE.sub(moved, text, count=1)


def red_case(manifest: dict[str, str | None], cases: Sequence[pictures.Case]) -> pictures.Case | None:
    """A single-loop case that a known red names, of which none is left once every one is cured."""
    for case in cases:
        if case.suite == "single" and any(issue and name.endswith(f".{case.case_id}")
                                          for name, issue in manifest.items()):
            return case
    return None


def prove_parity(session: Session) -> str:
    host = on(session, hosts.ROSTER.reference)
    parity = builds.find_target(host, build_directory(SNAPSHOT, host.preset), builds.PARITY_TARGET)
    cases = pictures.read_cases(SNAPSHOT)
    sound = next(case for case in cases if case.case_id == "single_square")
    known = red_case(judging.read_manifest(SNAPSHOT), cases)
    for case in (sound, *([known] if known else [])):
        with planted([SNAPSHOT / case.path], changed_by_one_bit):
            require_fails(f"one changed bit in {case.case_id}", builds.run_built(host, parity),
                          f"differs {case.case_id}:")
    with planted([SNAPSHOT / sound.path], deleted):
        require_fails("a missing case", builds.run_built(host, parity), f"unread {sound.case_id}")
    reds = f"a known red's, {known.case_id}" if known else "no single-loop case is a known red"
    return f"a changed bit and a missing case each fail; {reds}"


def mode_entry(preset: str) -> dict[str, str]:
    found = [entry for entry in gate_objects.database(preset)
             if gate_objects.slashed(entry["file"]).endswith(f"/tests/{MODE_SOURCE}")]
    require(len(found) == 1, f"{preset}: the compile database names {MODE_SOURCE} {len(found)} times")
    return found[0]


def against_mode(host: Session) -> list[tuple[str, str]]:
    """Each switch set against the preset's mode, with what the forced check must say of it."""
    is_on = gate_objects.expects_exceptions_and_rtti(host.preset)
    if sessions.is_msvc(host):
        switches = ("/EHs-c-", "/GR-") if is_on else ("/EHsc", "/GR")
    else:
        switches = ("-fno-exceptions", "-fno-rtti") if is_on else ("-fexceptions", "-frtti")
    return list(zip(switches, (EXCEPTIONS_REFUSAL, RTTI_REFUSAL)))


def try_refusal(host: Session) -> str:
    """What each compiler says of a `try` with exceptions off."""
    if sessions.is_msvc(host):
        return "C4530"
    return "exceptions disabled" if sessions.is_clang(host) else "exception handling disabled"


def prove_build_mode(session: Session, preset: str) -> None:
    host = on(session, preset)
    entry = mode_entry(preset)
    for switch, saying in against_mode(host):
        require_fails(f"{preset} with {switch}", compile_entry(host, entry, extra=(switch,)), saying)
    is_on = gate_objects.expects_exceptions_and_rtti(preset)
    wanted, other = (f"{gate_objects.EXPECTED_MODE}{int(value)}" for value in (is_on, not is_on))
    require(wanted in entry["command"], f"{preset}: the entry does not define {wanted}")
    swapped = entry | {"command": entry["command"].replace(wanted, other)}
    require_fails(f"{preset} expecting the other mode", compile_entry(host, swapped), EXCEPTIONS_REFUSAL)
    unforced = entry | {"command": entry["command"].replace(gate_objects.FORCED_CHECK, "absent")}
    require(bool(gate_objects.mode_problems(preset, [unforced])), f"undetected: {preset} without the forced check")
    if not is_on:
        require_fails(f"{preset} with a try", compile_entry(host, entry, source=PROBES / "planted_try.cpp"),
                      try_refusal(host))


def prove_modes(session: Session) -> str:
    for preset in MODE_PRESETS:
        prove_build_mode(session, preset)
    return f"refused on {len(MODE_PRESETS)} presets"


def prove_warnings(session: Session) -> str:
    """The switch plant on every preset, and MSVC's command-line warning, which /WX lets by."""
    for preset in hosts.PRESETS:
        host = on(session, preset)
        done = compile_entry(host, mode_entry(preset), source=PROBES / "planted_switch.cpp")
        require_fails(f"{preset}: the planted switch", done, "C4061" if sessions.is_msvc(host) else "switch-enum")
        if sessions.is_msvc(host):
            warned = compile_entry(host, mode_entry(preset), extra=("/wd999999",))
            require(builds.COMMAND_LINE_WARNING.search(programs.output_of(warned)) is not None,
                    f"undetected: {preset} printed no command-line warning", *sessions.tail_of(warned))
    return f"seen on {len(hosts.PRESETS)} presets"


def interfaces(device_table: str) -> list[str]:
    """The interfaces /proc/net/dev lists, which is the reading process's own network namespace."""
    return [line.split(":")[0].strip() for line in device_table.splitlines() if ":" in line]


def prove_preflight(session: Session) -> str:
    require(bool(gate_runs.missing_in_wsl("skeleton_solver_no_such_distribution", ())),
            "undetected: a nonexistent distribution")
    require("skeleton_solver_no_such_tool" in gate_runs.missing_in_wsl(sessions.DISTRIBUTION,
                                                                      ("skeleton_solver_no_such_tool",)),
            "undetected: a nonexistent tool")
    host = on(session, "linux_gcc")
    words = ["cat", "/proc/net/dev"]
    inside = interfaces(programs.text_of(run_words(host, words, isolated=True).stdout))
    outside = interfaces(programs.text_of(run_words(host, words).stdout))
    require(inside == ["lo"] and len(outside) > 1, f"isolation is not proved: inside {inside}, outside {outside}")
    return "a missing tool and distribution are named; only lo inside"
