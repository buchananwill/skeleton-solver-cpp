"""The oracle's runtime: the Node that runs `tools/oracle` and the TypeScript it compiles upstream with, and the
upstream tree it reads (SSC.D528, SSC.D633, SSC.D634).

On Windows the host installs Node, and the exporter reads the upstream checkout it is given, with upstream's own
TypeScript. On the Linux workspace `provision` builds Node and TypeScript from `oracle_runtime.lock`, beside the
toolchain and under a stamp of their own, so that neither lock's change rebuilds the other. The exporter there reads a
clone of the upstream checkout at the pinned commit under `build/`, with the provisioned TypeScript where upstream
installs its own, and writes nothing into the checkout.
"""

from __future__ import annotations

import re
import shutil
from collections.abc import Sequence
from pathlib import Path, PurePosixPath
from typing import NamedTuple

import hosts
import programs
import provision
import toolchain_provisioned
from programs import Refusal
from provision import Download
from toolchains import REPOSITORY

LOCK = Path(__file__).resolve().with_name("oracle_runtime.lock")
NODE = PurePosixPath("node") / "bin" / "node"
TYPESCRIPT = Path("typescript")
NPM_TOP = "package"  # the one folder an npm package's archive holds
PINS = REPOSITORY / "tools" / "oracle" / "pins.mjs"
UPSTREAM_CHECKOUT = REPOSITORY / "tools" / "oracle" / "upstream_checkout.mjs"
UPSTREAM_TREE = REPOSITORY / "build" / "oracle-upstream"
COMPILER_PACKAGE = Path("packages") / "core" / "node_modules" / "typescript"  # where upstream installs its TypeScript


class Package(NamedTuple):
    folder: str  # what it unpacks to in the runtime
    download: Download


class CheckedFile(NamedTuple):
    digest: str  # SHA-256
    path: PurePosixPath  # in the runtime


class RuntimeLock(NamedTuple):
    packages: tuple[Package, ...]
    files: tuple[CheckedFile, ...]


def is_plain_path(path: PurePosixPath) -> bool:
    return not path.is_absolute() and ".." not in path.parts and path.parts != ()


def package_of(words: Sequence[str]) -> Package | None:
    if len(words) != 4 or not provision.is_sha256(words[2]):
        return None
    folder = PurePosixPath(words[1])
    if not is_plain_path(folder) or len(folder.parts) != 1:
        return None
    return Package(folder=words[1], download=Download("npm", words[2], words[3]))


def checked_file_of(words: Sequence[str]) -> CheckedFile | None:
    if len(words) != 3 or not provision.is_sha256(words[1]) or not is_plain_path(PurePosixPath(words[2])):
        return None
    return CheckedFile(digest=words[1], path=PurePosixPath(words[2]))


def read_lock(lock: Path) -> RuntimeLock:
    """Each package and checked file the lock names, in its order; there is at least one of each."""
    packages = []
    files = []
    for line in lock.read_text(encoding="utf-8").splitlines():
        if not line or line.startswith("#"):
            continue
        words = line.split()
        if words[:1] == ["npm"] and (package := package_of(words)) is not None:
            packages.append(package)
        elif words[:1] == ["file"] and (file := checked_file_of(words)) is not None:
            files.append(file)
        else:
            raise Refusal(f"{lock.name} has a line that is neither a package nor a checked file: {line}")
    if not packages or not files:
        raise Refusal(f"{lock.name} names no {'package' if not packages else 'checked file'}")
    return RuntimeLock(packages=tuple(packages), files=tuple(files))


def require_checked(root: Path, file: CheckedFile) -> None:
    path = root / file.path
    if not path.is_file():
        raise Refusal(f"the runtime holds no {file.path}")
    provision.require_digest(str(path), toolchain_provisioned.file_digest(path), file.digest)


def install(packages: Sequence[tuple[Package, Path]], files: Sequence[CheckedFile], work: Path, root: Path) -> None:
    """Each package's one folder at its name in `root`, then every checked file held to its hash."""
    root.mkdir()
    for package, path in packages:
        unpacked = work / f"unpacked-{package.folder}"
        provision.unpack_archive(path, unpacked)
        if not (unpacked / NPM_TOP).is_dir():
            raise Refusal(f"{path.name} holds no {NPM_TOP} folder")
        (unpacked / NPM_TOP).rename(root / package.folder)
    for file in files:
        require_checked(root, file)


def provision_runtime(root: Path, lock: Path = LOCK) -> None:
    """Confirm the oracle's runtime at `root`, or build it."""
    runtime = read_lock(lock)
    provision.provide(root, lock, "oracle runtime", [(package, package.download) for package in runtime.packages],
                      lambda packages, work, target: install(packages, runtime.files, work, target))


def run() -> None:
    provision_runtime(hosts.ORACLE_RUNTIME_ROOT)


def pinned(name: str, pins: Path = PINS) -> str:
    """A commit or digest that `pins.mjs` exports as a quoted string of hexadecimal digits."""
    found = re.search(rf"^export const {name} = '([0-9a-f]+)';$", pins.read_text(encoding="utf-8"), re.MULTILINE)
    if found is None:
        raise Refusal(f"{pins.name} exports no {name}")
    return found[1]


def default_upstream(checkout: Path = UPSTREAM_CHECKOUT) -> Path:
    """The sibling directory the exporter reads when it is given no upstream root (oracle decision 38), as
    `upstream_checkout.mjs` names it."""
    text = checkout.read_text(encoding="utf-8")
    found = re.search(r"^export const DEFAULT_UPSTREAM = resolve\(REPOSITORY, '\.\.', '([^'/\\]+)'\);$", text,
                      re.MULTILINE)
    if found is None:
        raise Refusal(f"{checkout.name} exports no DEFAULT_UPSTREAM beside the repository")
    return REPOSITORY.parent / found[1]


def node_entry(lock: Path) -> CheckedFile:
    for file in read_lock(lock).files:
        if file.path == NODE:
            return file
    raise Refusal(f"{lock.name} checks no {NODE}")


def provisioned_node(root: Path, lock: Path) -> Path:
    """Node, held for this process and refused unless its stamp matches the lock and its bytes the lock's hash: the
    repack is vouched for by that hash alone (SSC.F200, SSC.D650)."""
    toolchain_provisioned.use_current(root, lock)
    require_checked(root, node_entry(lock))
    return programs.require_tool(root / NODE, [root])


def upstream_tree(upstream: Path, commit: str, runtime: Path, tree: Path = UPSTREAM_TREE) -> Path:
    """A clone of `upstream` at `commit`, with the provisioned TypeScript where upstream installs its own. A clone reads
    the checkout and its repository and writes nothing there (SSC.D634)."""
    provision.remove(tree)
    tree.parent.mkdir(parents=True, exist_ok=True)
    programs.git(tree.parent, "clone", "--quiet", "--no-hardlinks", "--no-checkout", str(upstream), tree.name)
    programs.git(tree, "-c", "advice.detachedHead=false", "checkout", "--quiet", "--detach", commit)
    shutil.copytree(runtime / TYPESCRIPT, tree / COMPILER_PACKAGE, symlinks=True)
    return tree


def prepare(roots: Sequence[str]) -> tuple[Path, list[str]]:
    """The Node the exporter runs by, and the upstream roots it is given: on Windows the host's Node and the roots as
    given, and on the Linux workspace the provisioned Node and a clone of the checkout at the pin."""
    if hosts.IS_WINDOWS:
        return programs.require_tool(hosts.host_api.NODE, [hosts.host_api.NODE_ROOT]), list(roots)
    runtime = hosts.ORACLE_RUNTIME_ROOT
    node = provisioned_node(runtime, LOCK)
    upstream = Path(roots[0]) if roots else default_upstream()
    return node, [str(upstream_tree(upstream, pinned("UPSTREAM_COMMIT"), runtime))]
