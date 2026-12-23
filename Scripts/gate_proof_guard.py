"""The plants against the guard and what stands behind it (foundation decision 35): the environment test, the ARM64
scan, the host's mode, the refusals, the smoke's macros, the lone copy and the unity probe.
"""

from __future__ import annotations

import re

import builds
import gate_objects
import sessions
from gate_hosts import REFUSED_ROWS, copy_solver, library_sources, plain_host, refusal_problem
from gate_sites import (SNAPSHOT, WORK, build_directory, build_target, first_replaced, on, planted, raise_problems,
                        require, require_built, require_fails)
from sessions import BuildFailure, Session

FMA_PRESETS = ("windows_msvc_fma", "windows_clang_fma", "linux_gcc_fma", "linux_clang_fma")
GUARD_PRESETS = (*FMA_PRESETS, *gate_objects.ARM64_PRESETS)
GUARD_INCLUDES = re.compile(r'(?m)^#include "fp_guard(_end)?\.h"\n')
END_INCLUDE = re.compile(r'(?m)^#include "fp_guard_end\.h"\n')
REFUSALS = re.compile(r"(?m)^(#error|static_assert).*$")
DEFAULT_TEST = "skeleton.fp_environment.default"
# Each text a plant replaces, which a tooling test holds to the tree.
PARENTHESISED_MIN = "(std::numeric_limits<double>::min)()"
OWN_INCLUDE = '#include "fp_environment.h"\n'
END_DIRECTIVE = '#include "fp_guard_end.h"'


def without_guard(session: Session) -> None:
    """Neither include: the default environment test fails, and on ARM64 the archive holds a fused instruction."""
    with planted(library_sources(SNAPSHOT), lambda text: GUARD_INCLUDES.sub("", text)):
        require_built(f"{session.preset} without the guard", build_target(session, builds.TESTS_TARGET))
        tests = builds.find_target(session, build_directory(SNAPSHOT, session.preset), builds.TESTS_TARGET)
        require_fails(f"{session.preset} without the guard: the default environment test",
                      builds.run_built(session, tests, f"--gtest_filter={DEFAULT_TEST}"),
                      f"[  FAILED  ] {DEFAULT_TEST}")
        if session.preset in gate_objects.ARM64_PRESETS:
            found = gate_objects.archive_problems(session, session.preset, gate_objects.CORE_ARCHIVE)
            require(any("fused instruction" in each for each in found),
                    f"undetected: {session.preset} without the guard has no fused instruction")


def without_guard_end(session: Session) -> None:
    """No end include: the host's mode is not given back, and the smoke says so."""
    with planted(library_sources(SNAPSHOT), lambda text: END_INCLUDE.sub("", text)):
        require_built(f"{session.preset} without the end", build_target(session, builds.SMOKE_TARGET))
        smoke = builds.find_target(session, build_directory(SNAPSHOT, session.preset), builds.SMOKE_TARGET)
        done = builds.run_built(session, smoke)
        # Exit 1 is the smoke's own verdict; a crash or a program that did not start has another code.
        require(done.returncode == 1, f"undetected: {session.preset} without the guard's end: the smoke",
                *sessions.tail_of(done))


def prove_guard(session: Session) -> str:
    for preset in GUARD_PRESETS:
        without_guard(on(session, preset))
        without_guard_end(on(session, preset))
    return f"seen on {len(GUARD_PRESETS)} presets"


def prove_refusals(session: Session) -> str:
    """With no refusals in the guard, each refused row of the host-flag table reports that it was not refused."""
    copy = WORK / "no_refusals"
    copy_solver(copy)
    cases = [(on(session, preset), row) for row in REFUSED_ROWS for preset in row.presets]
    with planted([copy / "solver" / "src" / "fp_guard.h"], lambda text: REFUSALS.sub("", text)):
        problems = [f"undetected: {host.preset} with {row.flag} still refused" for host, row in cases
                    if refusal_problem(host, copy, row) is None]
    raise_problems(problems)
    return f"{len(cases)} rows report not refused"


def prove_smoke_macros(session: Session) -> str:
    host = on(session, "windows_msvc")
    source = SNAPSHOT / "solver" / "src" / "fp_environment.cpp"
    with planted([source], first_replaced(PARENTHESISED_MIN, "std::numeric_limits<double>::min()")):
        # C2589 is what MSVC says of `::` before the expansion of a function-like macro.
        require_fails("an unparenthesised min under <windows.h>", build_target(host, builds.SMOKE_TARGET), "C2589")
    return "the smoke refuses an unparenthesised min"


def prove_lone_include(session: Session) -> str:
    """A library source that includes from tests/ does not build in a copy of solver/ alone."""
    copy = WORK / "outside_include"
    copy_solver(copy)
    host = on(session, "windows_msvc")
    source = copy / "solver" / "src" / "fp_environment.cpp"
    with planted([source], first_replaced(OWN_INCLUDE, f'{OWN_INCLUDE}#include "../../tests/suites.h"\n')):
        try:
            plain_host(host, copy)
        except BuildFailure as failure:
            said = "\n".join(failure.lines)
            require("C1083" in said and "suites.h" in said, "the copy failed for another reason", *failure.lines)
            return "the copy refuses an include from tests/"
    raise BuildFailure(["undetected: a copy of solver/ built with an include from tests/"])


def prove_unity(session: Session) -> str:
    """A library function returning std::inner_product fuses in the unity probe, whose scan must say so."""
    source = SNAPSHOT / "solver" / "src" / "vector_math.cpp"
    function = ("namespace skeleton_solver::detail\n{\ndouble planted_inner(std::array<double, 2> const& left, "
                "std::array<double, 2> const& right)\n{\n    return std::inner_product(left.begin(), left.end(), "
                "right.begin(), 0.0);\n}\n}\n\n")
    with planted([source], first_replaced(END_DIRECTIVE, f"{function}{END_DIRECTIVE}")):
        require(any("fused instruction" in each for each in gate_objects.unity_problems(session)),
                "undetected: std::inner_product in the unity probe")
    return "the planted std::inner_product is found"
