"""Tests for resolving what `provision` built, over a scratch toolchain whose tools are scripts that answer as the real
ones do. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import hashlib
import stat
from pathlib import Path
from unittest import mock

import host_toolchain
import hosts
import provision
import toolchain_provisioned
from programs import Refusal
from test_support import ScratchDirectory, posix_only
from toolchain_layout import CLANG_FORMAT, CLANG_TIDY
from toolchain_provisioned import STAMP_NAME

CLANG_SCRIPT = """#!/bin/sh
case "$*" in
*--version*) echo 'clang version {version}' ;;
*-print-resource-dir*) echo '{root}/lib/clang/22' ;;
*) {report} ;;
esac
"""


def report_of(*lines: str) -> str:
    said = "\n".join(["#include <...> search starts here:", *lines, "End of search list."])
    return f"printf '%s\\n' '{said}' >&2"


@posix_only("what `provision` built is this host's toolchain")
class ResolveTest(ScratchDirectory):
    def setUp(self):
        super().setUp()
        self.target = self.root / "toolchain"
        self.target.mkdir()
        digest = hashlib.sha256(toolchain_provisioned.LOCK.read_bytes()).hexdigest()
        (self.target / STAMP_NAME).write_text(digest + "\n", encoding="utf-8")
        (self.target / "include").mkdir()
        (self.target / "lib" / "clang" / "22").mkdir(parents=True)
        self.clang("22.1.5", report_of(f" {self.target}/include"))
        self.tool(CLANG_FORMAT, "echo 'clang-format version 22.1.8'")
        self.tool(CLANG_TIDY, "echo 'LLVM version 22.1.8'")
        self.tool(Path("bin") / "g++", "echo 15.2.0")
        for patch in (mock.patch.object(hosts, "LINUX_SIDE", hosts.provisioned_side(self.target)),
                      mock.patch.object(hosts, "PROVISIONED_ROOT", self.target)):
            patch.start()
            self.addCleanup(patch.stop)

    def tool(self, relative: Path, body: str) -> None:
        path = self.target / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(f"#!/bin/sh\n{body}\n", encoding="utf-8")
        path.chmod(path.stat().st_mode | stat.S_IXUSR)

    def clang(self, version: str, report: str) -> None:
        path = self.target / "bin" / "clang++"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(CLANG_SCRIPT.format(version=version, root=self.target, report=report), encoding="utf-8")
        path.chmod(path.stat().st_mode | stat.S_IXUSR)

    def refused(self, pattern: str) -> None:
        with self.assertRaisesRegex(Refusal, pattern):
            host_toolchain.resolve()

    def test_a_matching_toolchain_resolves_with_its_tools_and_says_what_it_is(self):
        found = host_toolchain.resolve()
        self.assertEqual(found.clang, self.target / "bin" / "clang++")
        self.assertEqual(found.clang_tidy, self.target / CLANG_TIDY)
        self.assertEqual(found.description, f"clang 22.1.5, clang-format and clang-tidy 22.1.8, GCC 15.2.0 "
                                            f"(provisioned at {self.target})")

    def test_no_matching_stamp_refuses_the_toolchain_by_name(self):
        (self.target / STAMP_NAME).write_text("another\n", encoding="utf-8")
        self.refused("run python Scripts/dev.py provision")

    def test_each_tool_missing_under_a_matching_stamp_is_refused_by_name(self):
        for relative in (Path("bin") / "clang++", CLANG_FORMAT, CLANG_TIDY, Path("bin") / "g++"):
            kept = (self.target / relative).read_bytes()
            (self.target / relative).unlink()
            with self.subTest(tool=relative):
                self.refused(f"no such tool: {self.target / relative}")
            (self.target / relative).write_bytes(kept)
            (self.target / relative).chmod(0o755)

    def test_a_tool_of_another_version_under_a_matching_stamp_is_refused_by_its_own_pin(self):
        self.tool(CLANG_TIDY, "echo 'LLVM version 22.1.5'")
        self.refused("clang-tidy is version 22.1.5, and the pin is 22.1.8")

    def test_a_clang_of_the_other_pin_is_refused(self):
        self.clang("22.1.8", report_of(f" {self.target}/include"))
        self.refused("is version 22.1.8, and the pin is 22.1.5")

    def test_the_host_s_g_plus_plus_version_is_refused(self):
        self.tool(Path("bin") / "g++", "echo 13.3.0")
        self.refused("is version 13.3.0, and the pin is 15.2.0")

    def test_a_clang_that_falls_back_on_the_host_s_headers_is_refused_before_any_operation_runs(self):
        self.clang("22.1.5", report_of(" /usr/include"))
        self.refused("outside the allowed roots, not opened: /usr/include")

    def test_a_clang_that_reads_a_configuration_file_outside_the_toolchain_is_refused(self):
        self.clang("22.1.5", "echo 'Configuration file: /etc/clang/hostile.cfg' >&2; " + report_of(" /a"))
        self.refused("/etc/clang/hostile.cfg")

    def test_another_process_replacing_the_toolchain_refuses_by_name(self):
        toolchain_provisioned.held_for_use.cache_clear()
        with provision.alone(self.target):
            self.refused("provision is replacing what stands at")

    def test_the_toolchain_in_use_is_refused_to_a_provision_that_would_replace_it(self):
        host_toolchain.resolve()
        with self.assertRaisesRegex(Refusal, "is in use"), provision.alone(self.target):
            self.fail("the block ran")
        toolchain_provisioned.held_for_use.cache_clear()
