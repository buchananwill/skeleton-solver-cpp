"""Tests of the gate's own readings and judgements, with no C++ built and nothing run in WSL.
`python Scripts/dev.py tooling` runs them.
"""

from __future__ import annotations

import contextlib
import io
import subprocess
import unittest
from unittest import mock

import builds
import gate
import gate_checks
import gate_hosts
import gate_objects
import gate_proof_guard
import gate_proof_programs
import gate_proof_window
import gate_proofs
import gate_runs
import gate_sites
import judging
import programs
import test_support
import tree_state
from pictures import Case
from sessions import BuildFailure
from test_support import ScratchDirectory
from toolchains import REPOSITORY
from verdicts import Verdict

DISASSEMBLY = "\n".join([
    "0000000000000000 <f>:",
    "       0:\tfmul\td0, d0, d1",
    "       4:\tfmadd\td0, d0, d1, d2",
    "       8:\tfmla\tv0.2d, v1.2d, v2.2d",
    "       c:\tret",
])
# In their order, which says that none was dropped or repeated and that the plants follow what they change.
STAGES = ("preflight", "check_full", "tooling", "cited_rows", "presets", "viewer_check", "build_modes", "lone_copy",
          "host_flags", "fused_sources", "arm64_scan", "unity_probe", "thread_sanitizer", "plant_preflight",
          "plant_parity", "plant_build_modes", "plant_warnings", "plant_programs", "plant_lone_include",
          "plant_refusals", "plant_smoke", "plant_unity", "plant_window", "plant_guard")


class SnapshotTest(unittest.TestCase):
    def test_what_the_gate_takes_and_leaves(self):
        taken = ("CMakeLists.txt", ".gitignore", "solver/src/a.cpp", "tests/oracle/index.txt", "Scripts/dev.py",
                 "demo/CMakeLists.txt", "tools/oracle_reader/CMakeLists.txt", "elsewhere/a.h",
                 "Notes/core/ISSUE-a.md", "Notes/core/difference-register.md", "tools/oracle/solve_unreached.mjs")
        left = ("README.md", "CLAUDE.md", "Notes/core/foundation-decisions.md", "tools/oracle/main.mjs")
        self.assertEqual([name for name in (*taken, *left) if gate.is_snapshotted(name)], list(taken))

    def test_what_the_tooling_stage_reads_is_judged_though_it_is_not_snapshotted(self):
        judged = ("solver/src/a.cpp", "tools/oracle/solve_unreached.mjs", ".claude/agents/a.md", "AGENTS.md",
                  "CLAUDE.md", "Notes/core/foundation-decisions.md")
        left = ("README.md", "tools/oracle/main.mjs")
        self.assertEqual([name for name in (*judged, *left) if gate.is_judged(name)], list(judged))

    def test_a_change_is_named_only_where_the_snapshot_takes_it(self):
        status = " M README.md\n M solver/src/a.cpp\nR  docs/a.cpp -> docs/b.md\n?? Scripts/new.py\n"
        cases = ((status, ["tree: not clean", "   M solver/src/a.cpp", "  R  docs/a.cpp -> docs/b.md",
                           "  ?? Scripts/new.py"]),
                 (" M README.md\n", ["tree: clean"]))
        for changes, wanted in cases:
            printed = io.StringIO()
            with self.subTest(changes=changes), contextlib.redirect_stdout(printed), mock.patch.object(
                    programs, "git", side_effect=test_support.tree_answers(("abc\n", changes))):
                tree_state.report_tree(REPOSITORY, gate.is_snapshotted)
                self.assertEqual(printed.getvalue().splitlines(), ["commit: abc", *wanted])


class VerdictOfTheTreeTest(unittest.TestCase):
    def verdict(self, *reads: tuple[str, str], stage: Verdict = Verdict.PASS) -> tuple[Verdict, str]:
        """`run`, every stage's report taken as read, on a tree read as a commit and a status at each end."""
        printed = io.StringIO()
        report = mock.Mock(return_value=stage)
        with contextlib.redirect_stdout(printed), \
                mock.patch.object(programs, "git", side_effect=test_support.tree_answers(*reads)), \
                mock.patch.object(gate, "make_snapshot"), mock.patch.object(builds, "perform"), \
                mock.patch.object(builds, "print_report", report), \
                mock.patch.object(gate, "stages", return_value=(("a", mock.Mock()),)):
            return gate.run(mock.Mock()), printed.getvalue()

    def test_a_pass_stands_only_on_what_was_clean_at_both_ends_at_one_commit(self):
        clean = ("abc\n", "")
        cases = (((clean, clean), Verdict.PASS),
                 ((("abc\n", " M README.md\n"), ("abc\n", " M README.md\n")), Verdict.PASS),
                 ((("abc\n", " M solver/src/a.cpp\n"), ("abc\n", " M solver/src/a.cpp\n")), Verdict.INCOMPLETE),
                 ((("abc\n", " M solver/src/a.cpp\n"), clean), Verdict.INCOMPLETE),
                 ((clean, ("abc\n", " M CLAUDE.md\n")), Verdict.INCOMPLETE),
                 ((clean, ("abc\n", "?? Notes/core/a.md\n")), Verdict.INCOMPLETE),
                 ((clean, ("def\n", "")), Verdict.INCOMPLETE))
        for reads, expected in cases:
            with self.subTest(reads=reads):
                verdict, printed = self.verdict(*reads)
                self.assertEqual(verdict, expected)
                self.assertEqual("no one clean commit" in printed, expected is Verdict.INCOMPLETE)

    def test_the_tree_s_state_is_among_the_run_s_last_lines(self):
        _, printed = self.verdict(("abc\n", " M solver/src/a.cpp\n"))
        self.assertEqual(printed.splitlines()[-4:-1], ["commit: abc", "tree: not clean", "   M solver/src/a.cpp"])

    def test_a_failed_stage_outranks_a_tree_that_is_not_clean(self):
        verdict, _ = self.verdict(("abc\n", " M solver/src/a.cpp\n"), stage=Verdict.FAIL)
        self.assertEqual(verdict, Verdict.FAIL)


class MakeSnapshotTest(ScratchDirectory):
    def test_it_deletes_build_gate_alone_copies_the_downloads_and_commits(self):
        snapshot = self.root / "build" / "gate" / "tree"
        for name, text in (("CMakeLists.txt", "project(a)\n"), (".gitignore", "build/\n"), ("README.md", "a\n"),
                           ("build/downloads/archive", "held\n"), ("build/other/kept", "kept\n"),
                           ("build/gate/tree/stale.txt", "stale\n")):
            self.write(name, text)
        programs.git(self.root, "init", "-q")
        with mock.patch.object(gate, "REPOSITORY", self.root), mock.patch.object(gate, "SNAPSHOT", snapshot), \
                mock.patch.object(gate, "GATE", snapshot.parent):
            gate.make_snapshot()
        self.assertTrue((self.root / "build" / "other" / "kept").is_file())
        self.assertFalse((snapshot / "stale.txt").exists())
        self.assertFalse((snapshot / "README.md").exists())
        self.assertEqual((snapshot / "build" / "downloads" / "archive").read_text(encoding="utf-8"), "held\n")
        self.assertEqual(programs.git(snapshot, "ls-files").split(), [".gitignore", "CMakeLists.txt"])
        self.assertEqual(tree_state.read_tree(snapshot).changes, ())
        self.assertEqual(programs.git(snapshot, "rev-list", "--count", "HEAD").strip(), "1")


class StageTest(unittest.TestCase):
    def test_a_stage_takes_its_operation_s_verdict(self):
        session = mock.Mock()
        for code, raised in ((1, BuildFailure), (2, gate.Refusal)):
            with self.subTest(code=code), mock.patch.object(gate.programs, "stream", return_value=code):
                with self.assertRaises(raised):
                    gate.operation(REPOSITORY, "check-full")(session)
        with mock.patch.object(gate.programs, "stream", return_value=0):
            self.assertEqual(gate.operation(REPOSITORY, "verify", "all")(session), "verify all")

    def test_the_gate_runs_exactly_its_stages_in_their_order(self):
        self.assertEqual(tuple(name for name, _ in gate.stages()), STAGES)


class ScanTest(unittest.TestCase):
    def test_fused_instructions_and_nothing_else_are_found(self):
        self.assertEqual(gate_objects.fused_instructions(DISASSEMBLY), ["fmadd", "fmla"])

    def test_a_fused_instruction_an_fma_call_and_no_arithmetic_each_fail(self):
        clean = "       0:\tfmul\td0, d0, d1\n"
        self.assertEqual(gate_objects.object_problems("a", clean, "         U memcpy\n"), [])
        self.assertEqual(len(gate_objects.object_problems("a", clean, "         U fma\n         U fmaf\n")), 2)
        self.assertEqual(len(gate_objects.object_problems("a", DISASSEMBLY, "")), 2)
        self.assertEqual(len(gate_objects.object_problems("a", "       0:\tret\n", "")), 1)


class DatabaseTest(unittest.TestCase):
    ENTRY = {"file": "a.cpp", "command": "c++ -DSKELETON_SOLVER_EXPECT_EXCEPTIONS_AND_RTTI=0 -include x/build_mode_check.h"}

    def test_an_entry_out_of_its_preset_s_mode_is_a_problem(self):
        self.assertEqual(gate_objects.mode_problems("linux_gcc", [self.ENTRY]), [])
        self.assertEqual(len(gate_objects.mode_problems("linux_gcc_exceptions_rtti", [self.ENTRY])), 1)
        unforced = self.ENTRY | {"command": "c++ -DSKELETON_SOLVER_EXPECT_EXCEPTIONS_AND_RTTI=0"}
        self.assertEqual(len(gate_objects.mode_problems("linux_gcc", [unforced])), 1)
        self.assertEqual(len(gate_objects.mode_problems("linux_gcc", [])), 1)

    def test_library_commands_are_compared_without_their_build_directory(self):
        def entries(directory: str, extra: str = "") -> list[dict[str, str]]:
            return [{"file": "C:/r/solver/src/a.cpp", "command": f"cl /Fo{directory}/a.obj{extra}"},
                    {"file": "C:/r/tests/b.cpp", "command": "cl b"}]

        first = gate_objects.library_commands(entries("C:/r/build/one"), r"C:\r\build\one")
        self.assertEqual(first, gate_objects.library_commands(entries("C:/r/build/two"), "C:/r/build/two"))
        self.assertNotEqual(first, gate_objects.library_commands(entries("C:/r/build/two", " /O1"), "C:/r/build/two"))
        self.assertEqual(list(first), ["C:/r/solver/src/a.cpp"])


class HostTest(ScratchDirectory):
    def test_the_probed_sources_are_those_that_define_a_probe(self):
        probed, plain = self.root / "a.cpp", self.root / "b.cpp"
        probed.write_text("SKELETON_SOLVER_DEFINE_FUSION_PROBE(a_avoids_fusion)\n", encoding="utf-8")
        plain.write_text("bool b_avoids_fusion();\n", encoding="utf-8")
        self.assertEqual(gate_hosts.probed_sources([probed, plain]), [probed])

    def test_every_library_probe_has_a_source_that_defines_it(self):
        declared = sum((REPOSITORY / "solver" / "src" / name).read_text(encoding="utf-8").count("_avoids_fusion();")
                       for name in ("fusion_probe.h", "geometry_fusion_probe.h"))
        sources = gate_hosts.library_sources(REPOSITORY)
        self.assertEqual(len(gate_hosts.probed_sources(sources)), declared)

    def test_the_table_s_refused_rows_name_the_guard_s_texts(self):
        guard = (REPOSITORY / "solver" / "src" / "fp_guard.h").read_text(encoding="utf-8")
        for row in gate_hosts.REFUSED_ROWS:
            with self.subTest(flag=row.flag):
                self.assertTrue(row.guard_text)
                self.assertIn(row.guard_text, guard)


class PlantTest(ScratchDirectory):
    def test_a_plant_is_made_and_undone(self):
        path = self.root / "a.cpp"
        path.write_bytes(b"one\ntwo\n")
        with gate_sites.planted([path], gate_sites.first_replaced("one", "three")):
            self.assertEqual(path.read_bytes(), b"three\ntwo\n")
        self.assertEqual(path.read_bytes(), b"one\ntwo\n")

    def test_a_plant_that_changes_nothing_is_a_failure(self):
        path = self.root / "a.cpp"
        path.write_bytes(b"one\n")
        with self.assertRaises(BuildFailure):
            with gate_sites.planted([path], gate_sites.first_replaced("absent", "x")):
                pass

    def test_a_raising_block_and_a_partly_made_plant_are_undone(self):
        first, second = self.root / "a.cpp", self.root / "b.cpp"
        first.write_bytes(b"one\n")
        second.write_bytes(b"two\n")
        edit = gate_sites.first_replaced("one", "three")
        with self.assertRaises(KeyError):
            with gate_sites.planted([first], edit):
                raise KeyError
        self.assertEqual(first.read_bytes(), b"one\n")
        # The edit changes the first file and nothing in the second, so the plant stops half made.
        with self.assertRaises(BuildFailure):
            with gate_sites.planted([first, second], edit):
                pass
        self.assertEqual((first.read_bytes(), second.read_bytes()), (b"one\n", b"two\n"))

    def test_a_plant_can_delete_a_file_and_restore_it(self):
        path = self.root / "a.cpp"
        path.write_bytes(b"one\n")
        with gate_sites.planted([path], gate_sites.deleted):
            self.assertFalse(path.exists())
        self.assertEqual(path.read_bytes(), b"one\n")

    def test_each_text_the_plants_replace_is_in_the_tree(self):
        cases = (("solver/src/fp_environment.cpp", gate_proof_guard.PARENTHESISED_MIN),
                 ("solver/src/fp_environment.cpp", gate_proof_guard.OWN_INCLUDE),
                 ("solver/src/vector_math.cpp", gate_proof_guard.END_DIRECTIVE),
                 ("tests/viewer_check/main.cpp", gate_proof_window.HIDDEN_WINDOW))
        for name, text in cases:
            with self.subTest(name=name, text=text):
                self.assertIn(text, (REPOSITORY / name).read_text(encoding="utf-8"))
        square = (REPOSITORY / "tests" / "oracle" / "cases" / "single" / "square.case").read_text(encoding="utf-8")
        self.assertNotEqual(gate_proofs.changed_by_one_bit(square), square)

    def test_a_planted_test_judged_otherwise_than_planted_is_named(self):
        problems = ["s.bad: failed", "s.leaks: a known red that passes", "no report: s.good"]
        wanted = ["s.bad: failed", "s.leaks: leaked"]
        self.assertEqual(gate_proof_programs.judged_problems(["s.good"], wanted, problems),
                         ["undetected: s.leaks: leaked", "a holding test is a problem: s.good"])

    def test_every_planted_problem_names_a_planted_test(self):
        source = (REPOSITORY / "tests" / "probes" / "planted_results_main.cpp").read_text(encoding="utf-8")
        manifest = judging.read_manifest_file(REPOSITORY / gate_proof_programs.RESULTS_MANIFEST)
        for line in gate_proof_programs.PLANTED_PROBLEMS:
            with self.subTest(line=line):
                self.assertTrue(any(name in line for name in manifest) or any(
                    f'"{word}"' in source for word in line.split()))

    def test_the_planted_manifests_are_well_formed(self):
        for name in ("planted_results_manifest.txt", "planted_faults_manifest.txt"):
            manifest = judging.read_manifest_file(REPOSITORY / "tests" / "probes" / name)
            source = (REPOSITORY / "tests" / "probes" / name.replace("manifest.txt", "main.cpp")).read_text("utf-8")
            unregistered = [each for each in manifest if f'"{each}"' not in source]
            expected = (["skeleton.planted_green.absent", "skeleton.planted_empty.nothing"]
                        if "results" in name else [])
            self.assertEqual(unregistered, expected)

    def test_only_lo_is_read_from_an_isolated_device_table(self):
        table = "Inter-|   Receive\n face |bytes\n    lo: 0 0\n  eth0: 1 1\n"
        self.assertEqual(gate_proofs.interfaces(table), ["lo", "eth0"])

    def test_the_red_cases_are_the_single_loop_ones_and_there_may_be_none(self):
        square = Case("single", "square", "roster", "a square")
        star = Case("single", "star", "roster", "a star")
        holed = Case("holed", "ring", "roster", "a ring")
        red = "Notes/core/ISSUE-a.md"
        cases = [holed, square, star]
        self.assertEqual(gate_proofs.red_cases({"skeleton.a.single_star": red, "skeleton.a.single_square": red}, cases),
                         [square, star])
        self.assertEqual(gate_proofs.red_cases({"skeleton.a.single_square": None}, cases), [])
        self.assertEqual(gate_proofs.red_cases({"skeleton.a.holed_ring": red}, cases), [])
        self.assertEqual(gate_proofs.red_cases({}, cases), [])

    def test_the_parity_proof_plants_the_sound_case_each_known_red_and_a_missing_case(self):
        sound = Case("single", "square", "roster", "a square")
        star = Case("single", "star", "roster", "a star")
        red = {"skeleton.a.single_star": "Notes/core/ISSUE-a.md"}
        cases = (({}, ["one changed bit in single_square", "a missing case"]),
                 (red, ["one changed bit in single_square", "one changed bit in single_star", "a missing case"]))
        for manifest, proved in cases:
            with self.subTest(manifest=manifest), mock.patch.object(gate_proofs, "planted"), \
                    mock.patch.object(builds, "find_target"), mock.patch.object(builds, "run_built"), \
                    mock.patch.object(gate_proofs.pictures, "read_cases", return_value=[sound, star]), \
                    mock.patch.object(judging, "read_manifest", return_value=manifest), \
                    mock.patch.object(gate_proofs, "require_fails") as required:
                gate_proofs.prove_parity(gate_sites.Session("linux_gcc", mock.Mock()))
                self.assertEqual([call.args[0] for call in required.call_args_list], proved)

    def test_a_wrong_hash_is_detected_only_by_cmake_s_words_for_a_mismatch(self):
        self.write("demo/third_party/CMakeLists.txt", f"URL_HASH SHA256={'a' * 64}\n")
        said = b"error: SHA256 hash of\n\n  a.tar.gz\n\ndoes not match expected value\n"
        def prove(code: int, output: bytes) -> None:
            with mock.patch.object(gate_proof_window, "SNAPSHOT", self.root), \
                    mock.patch.object(builds, "run_cmake",
                                      return_value=subprocess.CompletedProcess([], code, output, b"")):
                gate_proof_window.prove_wrong_hash(gate_sites.Session("linux_viewer", mock.Mock()))

        prove(1, said)
        for code, output in ((1, b"a hash was not reached: the configure failed\n"), (0, said)):
            with self.subTest(code=code, output=output), self.assertRaises(BuildFailure):
                prove(code, output)

    def test_a_windows_compile_that_runs_past_its_limit_fails_and_is_not_left_incomplete(self):
        entry = {"file": "a.cpp", "directory": str(self.root), "command": "cl -c a.cpp"}
        session = gate_sites.Session("windows_msvc", mock.Mock(environment={}))
        with mock.patch.object(programs, "run", side_effect=programs.Timeout("ran past")), \
                self.assertRaises(BuildFailure):
            gate_sites.compile_entry(session, entry)


class RunTest(ScratchDirectory):
    def test_an_uninstrumented_source_of_the_thread_row_is_named(self):
        instrumented = {"file": "a.cpp", "command": "clang++ -fsanitize=thread -c a.cpp"}
        plain = {"file": "b.cpp", "command": "clang++ -c b.cpp"}
        self.assertEqual(gate_runs.uninstrumented([instrumented]), [])
        self.assertEqual(len(gate_runs.uninstrumented([instrumented, plain])), 1)
        self.assertEqual(len(gate_runs.uninstrumented([])), 1)

    def test_a_cited_row_that_the_manifest_lacks_is_named(self):
        text = ("...group(STAGE_TEST, 'skeleton.solve_stages.a.b', [\n...group(NOT_PORTED, 'decision 1', never(\n"
                "...group(NO_ROW, 'Notes/core/ISSUE-a.md', [\n...group(\n    STAGE_TEST,\n    "
                "'skeleton.wavefront_invariants.c', [")
        rows = ["skeleton.solve_stages.a.b", "skeleton.wavefront_invariants.c"]
        self.assertEqual(gate_runs.cited_rows(text), rows)
        self.assertEqual(gate_runs.uncited(rows, rows), [])
        self.assertEqual(len(gate_runs.uncited(rows, ["skeleton.solve_stages.a.c"])), 2)
        self.assertEqual(len(gate_runs.uncited(["skeleton.headless_demo.a"], ["skeleton.headless_demo.a"])), 1)

    def test_a_stage_group_whose_row_cannot_be_read_fails(self):
        with self.assertRaises(BuildFailure):
            gate_runs.cited_rows('...group(STAGE_TEST, "skeleton.solve_stages.a.b", [')

    def test_every_cited_row_is_in_the_manifest(self):
        rows = gate_runs.cited_rows((REPOSITORY / gate_runs.UNREACHED_LIST).read_text(encoding="utf-8"))
        self.assertTrue(rows)
        self.assertEqual(gate_runs.uncited(rows, list(judging.read_manifest(REPOSITORY))), [])

    def test_the_stage_reads_the_snapshot_s_list_and_manifest(self):
        self.write(gate_runs.UNREACHED_LIST, "...group(STAGE_TEST, 'skeleton.solve_stages.only_here', [")
        self.write("tests/test_manifest.txt", "skeleton.solve_stages.only_here\n")
        with mock.patch.object(gate_runs, "SNAPSHOT", self.root):
            self.assertEqual(gate_runs.check_cited_rows(mock.Mock()), "1 cited rows in the manifest")
            self.write("tests/test_manifest.txt", "skeleton.solve_stages.another\n")
            with self.assertRaises(BuildFailure):
                gate_runs.check_cited_rows(mock.Mock())

    def test_each_thread_checked_group_names_a_test_and_an_empty_one_fails(self):
        names = list(judging.read_manifest(REPOSITORY))
        self.assertTrue(gate_runs.thread_checked(names, gate_checks.THREAD_CHECKED_TESTS))
        with self.assertRaises(BuildFailure):
            gate_runs.thread_checked(names, ("skeleton.interactive_demo.work",))

    def test_a_thread_checked_program_passes_only_on_exit_0_with_no_report(self):
        def done(code: int, out: str) -> subprocess.CompletedProcess[bytes]:
            return subprocess.CompletedProcess([], code, out.encode(), b"")

        gate_runs.require_unreported(done(0, "parity 1 equal 1 excused 0\n"), "parity")
        for ran in (done(0, "WARNING: ThreadSanitizer: data race"), done(2, "differs single_a: x (1 in all)\n")):
            with self.subTest(code=ran.returncode), self.assertRaises(BuildFailure):
                gate_runs.require_unreported(ran, "parity")

    def test_the_thread_row_builds_the_tests_and_the_parity_check(self):
        self.assertEqual(gate_runs.THREAD_TARGETS, (builds.TESTS_TARGET, builds.PARITY_TARGET))

    def test_a_race_proof_never_passes_unrun(self):
        def done(code: int, out: str = "") -> subprocess.CompletedProcess[bytes]:
            return subprocess.CompletedProcess([], code, out.encode(), b"")

        cases = ((done(1), done(0), gate_runs.Refusal), (done(0), done(0), BuildFailure),
                 (done(0), done(1, "FATAL: ThreadSanitizer"), gate_runs.Refusal))
        session = gate_sites.Session("linux_clang", mock.Mock())
        for compiled, ran, raised in cases:
            with self.subTest(compiled=compiled.returncode, ran=ran.returncode), \
                    mock.patch.object(gate_runs, "run_words", return_value=compiled), \
                    mock.patch.object(gate_runs, "WORK", self.root), \
                    mock.patch.object(builds, "run_built", return_value=ran):
                with self.assertRaises(raised):
                    gate_runs.prove_race_is_reported(session)


class CommandLineWarningTest(unittest.TestCase):
    def test_a_command_line_warning_fails_a_build(self):
        warned = subprocess.CompletedProcess([], 0, b"cl : Command line warning D9002 : ignoring\n", b"")
        with self.assertRaises(BuildFailure):
            builds.require_no_command_line_warning(warned)
        builds.require_no_command_line_warning(subprocess.CompletedProcess([], 0, b"a.cpp\n", b""))
