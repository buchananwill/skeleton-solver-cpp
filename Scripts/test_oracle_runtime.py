"""Tests for the oracle's runtime, its lock and its upstream tree, which reach no network: every package is a local file
and every repository a scratch one. `python Scripts/dev.py tooling` runs them."""

from __future__ import annotations

import contextlib
import io
import re
import unittest
from pathlib import Path
from unittest import mock

import oracle_runtime
import programs
import test_support
import toolchain_provisioned
from programs import Refusal
from test_support import ScratchDirectory, digest_of, posix_only, write_tar
from toolchain_provisioned import STAMP_NAME
from toolchains import REPOSITORY

NODE_TEXT = "#!/bin/sh\necho a node\n"
COMPILER_TEXT = "// a compiler\n"


def pinned_compiler_digest() -> str:
    """COMPILER's hash, read from pins.mjs apart from `oracle_runtime.pinned`, which reads only top-level strings."""
    text = oracle_runtime.PINS.read_text(encoding="utf-8")
    found = re.search(r"export const COMPILER = \{\s*version: '([^']+)',\s*sha256: '([0-9a-f]{64})'", text)
    assert found is not None
    return found[2]


class LockTest(ScratchDirectory):
    def read(self, text: str) -> oracle_runtime.RuntimeLock:
        return oracle_runtime.read_lock(self.write("a.lock", text))

    def test_the_lock_holds_node_24_6_0_and_typescript_5_9_3_by_https_url_with_their_files_checked(self):
        runtime = oracle_runtime.read_lock(oracle_runtime.LOCK)
        urls = {package.folder: package.download.url for package in runtime.packages}
        self.assertEqual(urls, {"node": "https://registry.npmjs.org/node-linux-x64/-/node-linux-x64-24.6.0.tgz",
                                "typescript": "https://registry.npmjs.org/typescript/-/typescript-5.9.3.tgz"})
        files = {file.path.as_posix(): file.digest for file in runtime.files}
        self.assertEqual(set(files), {"node/bin/node", "typescript/lib/typescript.js"})

    def test_the_lock_holds_typescript_to_the_hash_the_oracle_pins(self):
        files = {file.path.as_posix(): file.digest for file in oracle_runtime.read_lock(oracle_runtime.LOCK).files}
        self.assertEqual(files["typescript/lib/typescript.js"], pinned_compiler_digest())

    def test_a_line_that_is_neither_a_package_nor_a_checked_file_is_refused(self):
        digest = "0" * 64
        for line in (f"npm node {digest}", f"npm node {digest} sha512-abc https://a/b",
                     f"npm a/b {digest} https://a/b", f"npm .. {digest} https://a/b", "npm node abc https://a/b",
                     f"npm node {'A' * 64} https://a/b", f"file {digest}", f"file {digest} ../escape",
                     f"file {digest} /absolute", f"wheel {digest} https://a/b", "   "):
            with self.subTest(line=line), self.assertRaisesRegex(Refusal, "neither a package nor a checked file"):
                self.read(f"file {digest} a\nnpm a {digest} https://a/b\n{line}\n")

    def test_each_line_is_read_as_its_kind_in_the_lock_s_order(self):
        digest = "0" * 64
        runtime = self.read(f"npm b {digest} https://a/b\nfile {digest} b/x\nnpm a {digest} https://a/a\n")
        self.assertEqual([package.folder for package in runtime.packages], ["b", "a"])
        self.assertEqual([package.download.url for package in runtime.packages], ["https://a/b", "https://a/a"])
        self.assertEqual([file.path.as_posix() for file in runtime.files], ["b/x"])

    def test_a_lock_with_no_package_or_no_checked_file_is_refused(self):
        digest = "0" * 64
        with self.assertRaisesRegex(Refusal, "names no package"):
            self.read(f"file {digest} a\n")
        with self.assertRaisesRegex(Refusal, "names no checked file"):
            self.read(f"npm a {digest} https://a/b\n")


class PinsTest(ScratchDirectory):
    def test_the_pinned_commit_is_read_from_the_oracle_s_pins(self):
        text = oracle_runtime.PINS.read_text(encoding="utf-8")
        self.assertIn(f"'{oracle_runtime.pinned('UPSTREAM_COMMIT')}'", text)
        self.assertRegex(oracle_runtime.pinned("UPSTREAM_COMMIT"), "^[0-9a-f]{40}$")

    def test_a_name_the_pins_do_not_export_is_refused(self):
        pins = self.write("pins.mjs", "export const OTHER = 'abc';\n// export const UPSTREAM_COMMIT = 'abc';\n")
        with self.assertRaisesRegex(Refusal, "pins.mjs exports no UPSTREAM_COMMIT"):
            oracle_runtime.pinned("UPSTREAM_COMMIT", pins)

    def test_the_default_upstream_is_the_exporter_s_sibling_directory(self):
        self.assertEqual(oracle_runtime.default_upstream(), REPOSITORY.parent / "procedural-geometry-ideas")

    def test_a_checkout_module_with_no_sibling_default_is_refused(self):
        for text in ("export const OTHER = 1;\n", "export const DEFAULT_UPSTREAM = resolve(REPOSITORY, '..', 'a/b');\n",
                     "// export const DEFAULT_UPSTREAM = resolve(REPOSITORY, '..', 'a');\n"):
            checkout = self.write("upstream_checkout.mjs", text)
            with self.subTest(text=text), self.assertRaisesRegex(Refusal, "exports no DEFAULT_UPSTREAM"):
                oracle_runtime.default_upstream(checkout)


@posix_only("the oracle's runtime is provisioned only on the Linux workspace")
class ProvisionRuntimeTest(ScratchDirectory):
    def setUp(self):
        super().setUp()
        self.files = self.root / "files"
        self.files.mkdir()
        self.target = self.root / "share" / "oracle-runtime"
        self.lock = self.root / "oracle_runtime.lock"
        self.write_lock()

    def write_lock(self, *, node_top: str = "package", wrong_node_digest: bool = False,
                   compiler_digest: str | None = None, checked: tuple[str, ...] = ("node/bin/node",)) -> None:
        node = write_tar(self.files / "node-linux-x64-24.6.0.tgz", {f"{node_top}/bin/node": NODE_TEXT}, "w:gz")
        compiler = write_tar(self.files / "typescript-5.9.3.tgz", {"package/lib/typescript.js": COMPILER_TEXT,
                                                                    "package/package.json": '{"version": "5.9.3"}'},
                             "w:gz")
        lines = []
        for folder, path in (("node", node), ("typescript", compiler)):
            digest = "0" * 64 if wrong_node_digest and folder == "node" else digest_of(path.read_bytes())
            lines.append(f"npm {folder} {digest} {path.as_uri()}")
        texts = {"node/bin/node": NODE_TEXT, "typescript/lib/absent.js": ""}
        lines.extend(f"file {digest_of(texts[path].encode())} {path}" for path in checked)
        lines.append(f"file {compiler_digest or digest_of(COMPILER_TEXT.encode())} typescript/lib/typescript.js")
        self.lock.write_text("# a comment\n\n" + "\n".join(lines) + "\n", encoding="utf-8")

    def provisioned(self) -> None:
        with contextlib.redirect_stdout(io.StringIO()):
            oracle_runtime.provision_runtime(self.target, self.lock)

    def test_a_fresh_target_holds_each_package_at_its_folder_and_the_stamp(self):
        self.provisioned()
        self.assertEqual((self.target / oracle_runtime.NODE).read_text(), NODE_TEXT)
        self.assertTrue((self.target / oracle_runtime.NODE).stat().st_mode & 0o100)
        self.assertEqual((self.target / "typescript" / "lib" / "typescript.js").read_text(), COMPILER_TEXT)
        self.assertTrue(toolchain_provisioned.is_current(self.target, self.lock))

    def test_a_matching_stamp_confirms_and_fetches_nothing(self):
        self.provisioned()
        with mock.patch("provision.fetch", side_effect=AssertionError("fetched")):
            self.provisioned()

    def test_an_archive_of_other_bytes_is_refused_and_installs_nothing(self):
        self.write_lock(wrong_node_digest=True)
        with self.assertRaisesRegex(Refusal, r"node-linux-x64-24\.6\.0\.tgz hashes as"):
            self.provisioned()
        self.assertFalse(self.target.exists())

    def test_a_checked_file_the_packages_do_not_hold_is_refused_and_installs_nothing(self):
        self.write_lock(checked=("node/bin/node", "typescript/lib/absent.js"))
        with self.assertRaisesRegex(Refusal, "the runtime holds no typescript/lib/absent.js"):
            self.provisioned()
        self.assertFalse(self.target.exists())

    def test_a_checked_file_of_other_bytes_is_refused_and_leaves_the_previous_runtime(self):
        self.provisioned()
        stamp = (self.target / STAMP_NAME).read_text(encoding="utf-8")
        self.write_lock(compiler_digest="0" * 64)
        with self.assertRaisesRegex(Refusal, r"typescript\.js hashes as"):
            self.provisioned()
        self.assertEqual((self.target / STAMP_NAME).read_text(encoding="utf-8"), stamp)

    def test_a_package_with_no_package_folder_is_refused(self):
        self.write_lock(node_top="node-v24.6.0")
        with self.assertRaisesRegex(Refusal, "node-linux-x64-24.6.0.tgz holds no package folder"):
            self.provisioned()
        self.assertFalse(self.target.exists())

    def test_the_provisioned_node_is_given_while_its_bytes_are_the_lock_s(self):
        self.provisioned()
        self.assertEqual(oracle_runtime.provisioned_node(self.target, self.lock), self.target / oracle_runtime.NODE)

    def test_a_node_altered_after_provision_is_refused_though_its_stamp_matches(self):
        self.provisioned()
        (self.target / oracle_runtime.NODE).write_text(NODE_TEXT + "# altered\n")
        with mock.patch.object(programs, "require_tool", side_effect=AssertionError("given")), \
                self.assertRaisesRegex(Refusal, r"node/bin/node hashes as"):
            oracle_runtime.provisioned_node(self.target, self.lock)

    def test_a_lock_that_checks_no_node_gives_no_node(self):
        self.write_lock(checked=())
        self.provisioned()
        with self.assertRaisesRegex(Refusal, "checks no node/bin/node"):
            oracle_runtime.provisioned_node(self.target, self.lock)

    def test_the_toolchain_beside_it_keeps_its_stamp_and_files(self):
        toolchain = self.target.with_name("toolchain")
        toolchain.mkdir(parents=True)
        (toolchain / STAMP_NAME).write_text("a digest\n", encoding="utf-8")
        (toolchain / "marker").write_text("kept")
        self.provisioned()
        self.assertEqual((toolchain / STAMP_NAME).read_text(encoding="utf-8"), "a digest\n")
        self.assertEqual((toolchain / "marker").read_text(), "kept")


@posix_only("the upstream tree is built only on the Linux workspace")
class UpstreamTreeTest(ScratchDirectory):
    def setUp(self):
        super().setUp()
        self.upstream = self.root / "upstream"
        self.upstream.mkdir()
        programs.git(self.upstream, "init", "-q")
        (self.upstream / ".gitignore").write_text("node_modules\n")
        (self.upstream / "a.txt").write_text("pinned")
        test_support.commit_all(self.upstream)
        self.pinned = programs.git(self.upstream, "rev-parse", "HEAD").strip()
        (self.upstream / "a.txt").write_text("later")
        test_support.commit_all(self.upstream)
        (self.upstream / "a.txt").write_text("uncommitted")
        self.runtime = self.root / "runtime"
        (self.runtime / "typescript" / "lib").mkdir(parents=True)
        (self.runtime / "typescript" / "lib" / "typescript.js").write_text(COMPILER_TEXT)
        self.tree = self.root / "build" / "oracle-upstream"

    def state_of_upstream(self) -> dict[str, bytes]:
        return {path.relative_to(self.upstream).as_posix(): path.read_bytes()
                for path in sorted(self.upstream.rglob("*")) if path.is_file()}

    def test_the_tree_is_the_pinned_commit_clean_with_the_provisioned_typescript(self):
        tree = oracle_runtime.upstream_tree(self.upstream, self.pinned, self.runtime, self.tree)
        self.assertEqual(tree, self.tree)
        self.assertEqual(programs.git(tree, "rev-parse", "HEAD").strip(), self.pinned)
        self.assertEqual((tree / "a.txt").read_text(), "pinned")
        self.assertEqual(programs.git(tree, "status", "--porcelain", "--untracked-files=all"), "")
        self.assertEqual((tree / oracle_runtime.COMPILER_PACKAGE / "lib" / "typescript.js").read_text(), COMPILER_TEXT)

    def test_the_upstream_checkout_and_its_repository_are_left_as_they_were(self):
        before = self.state_of_upstream()
        oracle_runtime.upstream_tree(self.upstream, self.pinned, self.runtime, self.tree)
        self.assertEqual(self.state_of_upstream(), before)

    def test_a_previous_tree_is_replaced_whole(self):
        self.tree.mkdir(parents=True)
        (self.tree / "stale").write_text("stale")
        oracle_runtime.upstream_tree(self.upstream, self.pinned, self.runtime, self.tree)
        self.assertFalse((self.tree / "stale").exists())

    def test_a_commit_upstream_lacks_is_refused(self):
        with self.assertRaisesRegex(Refusal, "git -c advice.detachedHead=false checkout"):
            oracle_runtime.upstream_tree(self.upstream, "0" * 40, self.runtime, self.tree)


@posix_only("the provisioned Node is this host's")
class PrepareTest(ScratchDirectory):
    def setUp(self):
        super().setUp()
        self.runtime = self.root / "oracle-runtime"
        lock = self.write("oracle_runtime.lock", f"npm node {'0' * 64} https://a/b\n"
                                                 f"file {digest_of(NODE_TEXT.encode())} node/bin/node\n")
        for patch in (mock.patch.object(oracle_runtime.hosts, "ORACLE_RUNTIME_ROOT", self.runtime),
                      mock.patch.object(oracle_runtime, "LOCK", lock)):
            patch.start()
            self.addCleanup(patch.stop)

    def test_a_runtime_whose_stamp_does_not_match_the_lock_is_refused_and_says_to_provision(self):
        with mock.patch.object(oracle_runtime, "upstream_tree", side_effect=AssertionError("built")), \
                self.assertRaisesRegex(Refusal, "matches oracle_runtime.lock: run python Scripts/dev.py provision"):
            oracle_runtime.prepare([])

    def stamped_node(self, text: str) -> None:
        (self.runtime / "node" / "bin").mkdir(parents=True)
        (self.runtime / oracle_runtime.NODE).write_text(text)
        (self.runtime / STAMP_NAME).write_text(toolchain_provisioned.lock_digest(oracle_runtime.LOCK) + "\n")

    def test_a_node_whose_bytes_are_not_the_lock_s_is_refused_before_any_tree_is_built(self):
        self.stamped_node(NODE_TEXT + "# altered\n")
        with mock.patch.object(oracle_runtime, "upstream_tree", side_effect=AssertionError("built")), \
                self.assertRaisesRegex(Refusal, "node/bin/node hashes as"):
            oracle_runtime.prepare([])

    def test_it_gives_the_provisioned_node_and_the_tree_of_the_root_given_or_else_of_the_exporter_s_default(self):
        self.stamped_node(NODE_TEXT)
        tree = self.root / "tree"
        for roots, upstream in (([str(self.root)], self.root), ([], oracle_runtime.default_upstream())):
            with self.subTest(roots=roots), \
                    mock.patch.object(oracle_runtime, "upstream_tree", return_value=tree) as built:
                self.assertEqual(oracle_runtime.prepare(roots), (self.runtime / oracle_runtime.NODE, [str(tree)]))
                self.assertEqual(built.call_args.args,
                                 (upstream, oracle_runtime.pinned("UPSTREAM_COMMIT"), self.runtime))


if __name__ == "__main__":
    unittest.main()
