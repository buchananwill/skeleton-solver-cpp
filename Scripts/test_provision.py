"""Tests for `provision` and its lock, which reach no network: every download is a local file. `python Scripts/dev.py
tooling` runs them."""

from __future__ import annotations

import hashlib
import io
import contextlib
import stat
import tarfile
import unittest
import zipfile
from pathlib import Path
from unittest import mock

import provision
from programs import Refusal
from test_support import ScratchDirectory, posix_only

# It stands for micromamba: whatever the arguments, the prefix holds what the links need. The real one is never run here.
FAKE_MICROMAMBA = """#!/bin/sh
while [ "$1" != "--prefix" ]; do shift; done
mkdir -p "$2/bin"
cd "$2/bin"
{commands}
"""
FAILING_MICROMAMBA = """#!/bin/sh
while [ "$1" != "--prefix" ]; do shift; done
mkdir -p "$2/partial"
echo no solution >&2
exit 3
"""


def digest_of(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


@posix_only("provision builds only the Linux workspace's toolchain")
class ProvisionTest(ScratchDirectory):
    def setUp(self):
        super().setUp()
        self.files = self.root / "files"
        self.files.mkdir()
        self.target = self.root / "share" / "toolchain"
        self.lock = self.root / "linux_toolchain.lock"
        touch = "\n".join(f"touch '{target}'" for target in provision.LINKS.values())
        self.write_lock(FAKE_MICROMAMBA.format(commands=touch))

    def add_tar(self, name: str, members: dict[str, str], mode: str) -> Path:
        path = self.files / name
        with tarfile.open(path, mode) as archive:
            for member, text in members.items():
                info = tarfile.TarInfo(member)
                data = text.encode()
                info.size = len(data)
                info.mode = 0o755
                archive.addfile(info, io.BytesIO(data))
        return path

    def add_wheel(self, name: str, member: str) -> Path:
        path = self.files / name
        with zipfile.ZipFile(path, "w") as wheel:
            info = zipfile.ZipInfo(member)
            info.external_attr = (stat.S_IFREG | 0o755) << 16
            wheel.writestr(info, "a tool")
        return path

    def write_lock(self, micromamba: str, *, wrong_hash_of: str | None = None, missing: str | None = None) -> None:
        archive = self.add_tar("micromamba-2.9.0-0.tar.bz2", {"bin/micromamba": micromamba}, "w:bz2")
        package = self.files / "a-package-1.0-0.conda"
        package.write_text("a package")
        wheels = (self.add_wheel("clang_format-22.1.8.whl", provision.CLANG_FORMAT.relative_to("wheels").as_posix()),
                  self.add_wheel("clang_tidy-22.1.8.whl", provision.CLANG_TIDY.relative_to("wheels").as_posix()))
        crates = (self.add_tar("sdl3-src-3.4.18.crate", {"sdl3-src-3.4.18/SDL/include/a.h": "sdl"}, "w:gz"),
                  self.add_tar("dear-imgui-sys-0.22.0.crate",
                               {"dear-imgui-sys-0.22.0/third-party/cimgui/imgui/imgui.h": "imgui"}, "w:gz"))
        lines = []
        for kind, paths in (("micromamba", [archive]), ("conda", [package]), ("wheel", wheels), ("crate", crates)):
            for path in paths:
                digest = "0" * 64 if path.name == wrong_hash_of else digest_of(path)
                url = (path.with_name("absent") if path.name == missing else path).as_uri()
                lines.append(f"{kind} {digest} {url}")
        self.lock.write_text("# a comment\n\n" + "\n".join(lines) + "\n", encoding="utf-8")

    def provisioned(self) -> None:
        with contextlib.redirect_stdout(io.StringIO()):
            provision.provision(self.target, self.lock)

    def assert_refused_leaving_the_previous(self, pattern: str) -> None:
        marker = self.target / "previous.marker"
        marker.write_text("previous")
        stamp = (self.target / provision.STAMP_NAME).read_text(encoding="utf-8")
        with self.assertRaisesRegex(Refusal, pattern):
            self.provisioned()
        self.assertEqual(marker.read_text(), "previous")
        self.assertEqual((self.target / provision.STAMP_NAME).read_text(encoding="utf-8"), stamp)
        self.assertEqual([path.name for path in self.target.parent.iterdir()], [self.target.name])

    def test_a_fresh_target_holds_the_tools_the_sources_the_links_and_the_stamp(self):
        self.provisioned()
        self.assertEqual((self.target / provision.STAMP_NAME).read_text(encoding="utf-8").strip(), digest_of(self.lock))
        for tool in (provision.CLANG_FORMAT, provision.CLANG_TIDY):
            self.assertTrue((self.target / tool).stat().st_mode & stat.S_IXUSR, tool)
        self.assertEqual((self.target / provision.SDL_SOURCE / "include" / "a.h").read_text(), "sdl")
        self.assertEqual((self.target / provision.IMGUI_SOURCE / "imgui.h").read_text(), "imgui")
        self.assertEqual((self.target / "bin" / "g++").readlink(), Path("x86_64-conda-linux-gnu-g++"))
        self.assertEqual((self.target / "bin" / "gcc").readlink(), Path("x86_64-conda-linux-gnu-gcc"))
        self.assertEqual((self.target / "bin" / "clang++").readlink(), Path("clang++-22"))
        self.assertEqual((self.target / "bin" / "llvm-ar").readlink(), Path("llvm-ar-22"))
        self.assertEqual((self.target / "bin" / "llvm-symbolizer").readlink(), Path("llvm-symbolizer-22"))

    def test_the_folder_beside_the_target_is_left_empty_of_work(self):
        self.provisioned()
        self.assertEqual([path.name for path in self.target.parent.iterdir()], [self.target.name])

    def test_a_matching_stamp_confirms_and_changes_nothing(self):
        self.provisioned()
        marker = self.target / "marker"
        marker.write_text("kept")
        stamp = self.target / provision.STAMP_NAME
        written = stamp.stat().st_mtime_ns
        with mock.patch.object(provision, "fetch", side_effect=AssertionError("fetched")), \
                mock.patch.object(provision, "install", side_effect=AssertionError("installed")):
            self.provisioned()
        self.assertEqual(marker.read_text(), "kept")
        self.assertEqual(stamp.stat().st_mtime_ns, written)

    def test_a_changed_lock_replaces_the_whole_target(self):
        self.provisioned()
        marker = self.target / "marker"
        marker.write_text("stale")
        self.lock.write_text(self.lock.read_text(encoding="utf-8") + "# changed\n", encoding="utf-8")
        self.provisioned()
        self.assertFalse(marker.exists())
        self.assertEqual((self.target / provision.STAMP_NAME).read_text(encoding="utf-8").strip(), digest_of(self.lock))

    def test_a_failed_hash_leaves_the_previous_toolchain_and_installs_nothing(self):
        self.provisioned()
        self.write_lock("#!/bin/sh\nexit 0\n", wrong_hash_of="clang_tidy-22.1.8.whl")
        with mock.patch.object(provision, "install", side_effect=AssertionError("installed")):
            self.assert_refused_leaving_the_previous("clang_tidy-22.1.8.whl hashes as")

    def test_a_failed_transfer_leaves_the_previous_toolchain(self):
        self.provisioned()
        self.write_lock("#!/bin/sh\nexit 0\n", missing="a-package-1.0-0.conda")
        self.assert_refused_leaving_the_previous("could not fetch")

    def test_a_failed_install_brings_the_previous_toolchain_back(self):
        self.provisioned()
        self.write_lock(FAILING_MICROMAMBA)
        self.assert_refused_leaving_the_previous("micromamba failed: no solution")

    def test_a_failed_install_with_no_previous_toolchain_leaves_none(self):
        self.write_lock(FAILING_MICROMAMBA)
        with self.assertRaisesRegex(Refusal, "micromamba failed"):
            self.provisioned()
        self.assertFalse(self.target.exists())

    def test_packages_that_give_no_link_target_fail_the_install(self):
        self.write_lock(FAKE_MICROMAMBA.format(commands="true"))
        with self.assertRaisesRegex(Refusal, "the conda packages gave no bin/"):
            self.provisioned()
        self.assertFalse(self.target.exists())

    def test_the_stamp_comes_only_after_everything_else(self):
        real = provision.install
        seen = []

        def install(*arguments):
            real(*arguments)
            seen.append((self.target / provision.STAMP_NAME).exists())

        with mock.patch.object(provision, "install", install):
            self.provisioned()
        self.assertEqual(seen, [False])
        self.assertTrue((self.target / provision.STAMP_NAME).exists())

    def test_a_toolchain_an_interrupted_run_left_aside_comes_back_before_the_next_run(self):
        self.provisioned()
        aside = self.target.with_name(self.target.name + provision.ASIDE_SUFFIX)
        self.target.rename(aside)
        (aside / "previous.marker").write_text("previous")
        self.target.mkdir()
        (self.target / "partial").write_text("no stamp")
        self.write_lock(FAILING_MICROMAMBA)
        with self.assertRaises(Refusal):
            self.provisioned()
        self.assertEqual((self.target / "previous.marker").read_text(), "previous")
        self.assertFalse(aside.exists())

    def test_a_missing_or_other_stamp_is_refused_by_name_and_says_to_provision(self):
        pattern = r"matches linux_toolchain.lock: run python Scripts/dev.py provision"
        with self.assertRaisesRegex(Refusal, pattern):
            provision.require_current(self.target, self.lock)
        self.target.mkdir(parents=True)
        (self.target / provision.STAMP_NAME).write_text("another digest\n", encoding="utf-8")
        with self.assertRaisesRegex(Refusal, pattern):
            provision.require_current(self.target, self.lock)

    def test_a_matching_stamp_is_accepted(self):
        self.provisioned()
        provision.require_current(self.target, self.lock)


class LockTest(ScratchDirectory):
    def read(self, text: str) -> list[provision.Download]:
        return provision.read_lock(self.write("a.lock", text))

    def test_a_line_that_is_no_download_is_refused(self):
        digest = "0" * 64
        for line in (f"conda {digest}", f"tarball {digest} https://a/b", "conda abc https://a/b",
                     f"conda {digest} https://a/b extra"):
            with self.subTest(line=line), self.assertRaisesRegex(Refusal, "a line that is no download"):
                self.read(line + "\n")

    def test_a_lock_missing_a_kind_is_refused(self):
        with self.assertRaisesRegex(Refusal, "names no crate or wheel"):
            self.read(f"micromamba {'0' * 64} https://a/m\nconda {'0' * 64} https://a/c\n")

    def test_a_lock_that_cannot_be_read_is_refused(self):
        with self.assertRaisesRegex(Refusal, "the toolchain lock cannot be read"):
            provision.lock_digest(self.root / "absent.lock")

    def test_the_lock_holds_the_spec_s_versions_by_https_url_and_hash(self):
        downloads = provision.read_lock(provision.LOCK)
        names = {each.name for each in downloads}
        for wanted in ("micromamba-2.9.0-", "gcc_impl_linux-64-15.2.0-", "gxx_impl_linux-64-15.2.0-",
                       "gcc_impl_linux-aarch64-15.2.0-", "gxx_impl_linux-aarch64-15.2.0-", "clang-22.1.5-",
                       "clang-22-22.1.5-", "compiler-rt-22.1.5-", "llvm-tools-22-22.1.6-", "lld-22.1.6-",
                       "clang_format-22.1.8-", "clang_tidy-22.1.8-", "sdl3-src-3.4.18.crate",
                       "dear-imgui-sys-0.22.0.crate", "xorg-libx11-", "xorg-xorgproto-"):
            with self.subTest(wanted=wanted):
                self.assertTrue([name for name in names if name.startswith(wanted)], wanted)
        self.assertTrue(all(each.url.startswith("https://") for each in downloads))
        self.assertEqual(len(names), len(downloads))


if __name__ == "__main__":
    unittest.main()
