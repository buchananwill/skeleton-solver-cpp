"""`python Scripts/dev.py provision`: the Linux workspace's toolchain, rebuilt from the lock alone (Linux workspace
decisions 6 to 11).

Every download is named by URL and SHA-256 in `linux_toolchain.lock`, and checked before anything uses it. The toolchain
is the conda prefix, with the wheels' tools and the crates' sources added. A conda prefix cannot be moved once
installed, so the previous toolchain stands aside while the new one is installed in place, and comes back if that fails.
"""

from __future__ import annotations

import contextlib
import hashlib
import http.client
import re
import shutil
import stat
import tarfile
import tempfile
import urllib.error
import urllib.request
import zipfile
from collections.abc import Callable, Iterator, Mapping, Sequence
from pathlib import Path, PurePosixPath
from typing import NamedTuple, TypeVar

import hosts
import programs
from programs import Refusal
from toolchain_layout import IMGUI_SOURCE, SDL_SOURCE, SOURCES, WHEELS, X64_TARGET, conda_triple
from toolchain_provisioned import LOCK, STAMP_NAME, is_current, lock_digest, lock_file

ASIDE_SUFFIX = ".previous"
WORK_SUFFIX = ".new-"  # after the target's name, so that each target beside another sweeps only its own work
# Each crate's name, where its source lies in the unpacked crate, and where it goes.
CRATE_SOURCES = {"sdl3-src": (Path("SDL"), SDL_SOURCE),
                 "dear-imgui-sys": (Path("third-party") / "cimgui" / "imgui", IMGUI_SOURCE)}
# What CMake searches a clang preset's directory for by these names and what a sanitised suite runs, which the
# `llvm-tools-22` package gives only under versioned names (SSC.D520).
LLVM_TOOLS = ("llvm-addr2line", "llvm-ar", "llvm-dlltool", "llvm-nm", "llvm-objcopy", "llvm-objdump", "llvm-ranlib",
              "llvm-readelf", "llvm-strip", "llvm-symbolizer")
# The names one preset spells, each linked to the file the conda packages give (decision 16).
LINKS = {"clang++": "clang++-22", "g++": f"{conda_triple(X64_TARGET)}-g++", "gcc": f"{conda_triple(X64_TARGET)}-gcc",
         **{name: f"{name}-22" for name in LLVM_TOOLS}}
MICROMAMBA = Path("bin") / "micromamba"
KINDS = ("micromamba", "conda", "wheel", "crate")
TRANSFER_SECONDS = 300  # without a byte
INSTALL_SECONDS = 1800
CHUNK_BYTES = 1 << 20


class Download(NamedTuple):
    kind: str
    digest: str  # SHA-256
    url: str

    @property
    def name(self) -> str:
        return PurePosixPath(self.url).name


def is_sha256(word: str) -> bool:
    """Whether a lock's word is a SHA-256 as `hexdigest` spells it."""
    return re.fullmatch(r"[0-9a-f]{64}", word) is not None


def require_digest(source: str, written: str, digest: str) -> None:
    """`source`'s bytes, hashed as `written`, are those the lock names by `digest`."""
    if written != digest:
        raise Refusal(f"{source} hashes as {written}, and the lock says {digest}")


def read_lock(lock: Path) -> list[Download]:
    """Each download the lock names, in its order; every kind has at least one."""
    lines = [line for line in lock.read_text(encoding="utf-8").splitlines() if line and not line.startswith("#")]
    downloads = []
    for line in lines:
        words = line.split()
        if len(words) != 3 or words[0] not in KINDS or not is_sha256(words[1]):
            raise Refusal(f"{lock.name} has a line that is no download: {line}")
        downloads.append(Download(*words))
    missing = set(KINDS) - {each.kind for each in downloads}
    if missing:
        raise Refusal(f"{lock.name} names no {' or '.join(sorted(missing))}")
    return downloads


def fetch(download: Download, folder: Path) -> Path:
    """The file at its URL, kept only if it hashes as the lock says."""
    path = folder / download.name
    hasher = hashlib.sha256()
    try:
        with urllib.request.urlopen(download.url, timeout=TRANSFER_SECONDS) as source, path.open("wb") as sink:
            while chunk := source.read(CHUNK_BYTES):
                hasher.update(chunk)
                sink.write(chunk)
    except (OSError, urllib.error.URLError, http.client.HTTPException) as error:
        raise Refusal(f"could not fetch {download.url}: {error}") from error
    require_digest(download.url, hasher.hexdigest(), download.digest)
    return path


def unpack_wheel(path: Path, into: Path) -> None:
    """A wheel holds its tools' modes in each entry, which `ZipFile` does not apply."""
    with zipfile.ZipFile(path) as wheel:
        for entry in wheel.infolist():
            unpacked = Path(wheel.extract(entry, into))
            mode = stat.S_IMODE(entry.external_attr >> 16)
            if mode and not entry.is_dir():
                unpacked.chmod(mode)


def unpack_archive(path: Path, into: Path) -> None:
    with tarfile.open(path) as archive:
        archive.extractall(into, filter="data")


def unpack_crate(path: Path, sources: Path) -> None:
    """The one directory of the crate that the viewer builds, at the name its preset reads."""
    name, _, _ = path.stem.rpartition("-")
    if name not in CRATE_SOURCES:
        raise Refusal(f"no source is known of the crate {path.name}")
    within, destination = CRATE_SOURCES[name]
    unpack_archive(path, sources)
    (sources / destination).parent.mkdir(parents=True, exist_ok=True)
    (sources / path.stem / within).rename(sources / destination)


def explicit_list(packages: Sequence[Path], path: Path) -> None:
    path.write_text("\n".join(["@EXPLICIT", *(each.as_uri() for each in packages)]) + "\n", encoding="utf-8")


def micromamba_environment(work: Path) -> Mapping[str, str]:
    """Micromamba's home, caches and state all inside the work folder: it writes nothing outside the toolchain, and no
    package it cached earlier can stand in for one whose hash was checked (decisions 6 and 10)."""
    home = work / "home"
    home.mkdir()
    return programs.bare_environment() | {"HOME": str(home), "XDG_CACHE_HOME": str(home / "cache"),
                                          "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"),
                                          "CONDA_PKGS_DIRS": str(work / "packages")}


def install_packages(micromamba: Path, packages: Sequence[Path], work: Path, root: Path) -> None:
    """Everything is already held and checked, so the install reads no network."""
    explicit = work / "explicit.txt"
    explicit_list(packages, explicit)
    command = [micromamba, "create", "--no-rc", "--channel", "conda-forge", "--override-channels", "--offline", "--yes",
               "--root-prefix", work / "mamba-root", "--prefix", root, "--file", explicit]
    done = programs.run(command, micromamba_environment(work), seconds=INSTALL_SECONDS, kill_on_close=True)
    programs.require_succeeded("micromamba", done)


def link_compilers(root: Path) -> None:
    for name, target in LINKS.items():
        if not (root / "bin" / target).is_file():
            raise Refusal(f"the conda packages gave no bin/{target}")
        (root / "bin" / name).symlink_to(target)


def install(downloaded: Sequence[tuple[Download, Path]], work: Path, root: Path) -> None:
    """What the checked downloads build at `root`, the stamp not yet among it."""
    of_kind = {kind: [path for download, path in downloaded if download.kind == kind] for kind in KINDS}
    unpack_archive(of_kind["micromamba"][0], work / "micromamba")
    wheels, sources = work / "unpacked-wheels", work / "unpacked-sources"
    for wheel in of_kind["wheel"]:
        unpack_wheel(wheel, wheels)
    for crate in of_kind["crate"]:
        unpack_crate(crate, sources)
    install_packages(work / "micromamba" / MICROMAMBA, of_kind["conda"], work, root)
    wheels.rename(root / WHEELS)
    (sources / SOURCES).rename(root / SOURCES)
    link_compilers(root)


def remove(path: Path) -> None:
    if path.is_dir() and not path.is_symlink():
        shutil.rmtree(path)
    else:
        path.unlink(missing_ok=True)


def settle_interrupted_run(root: Path, aside: Path) -> None:
    """The stamp is written last, so a stamped target is whole and what stands aside is only a leftover, while an
    unstamped one is what an interrupted install left, and the previous toolchain comes back."""
    if not aside.exists():
        return
    if (root / STAMP_NAME).is_file():
        remove(aside)
    else:
        remove(root)
        aside.rename(root)


def bring_back(root: Path, aside: Path) -> None:
    """The previous toolchain in place again; where that cannot be done, the next run does it, and what stopped the
    install stays what the caller hears."""
    try:
        remove(root)
        if aside.exists():
            aside.rename(root)
    except OSError as error:
        print(f"what stood at {root} before stays at {aside} until the next provision brings it back: {error}")


@contextlib.contextmanager
def replacing(root: Path) -> Iterator[None]:
    """The target free for the block, and the previous toolchain back if the block leaves by an exception."""
    aside = root.with_name(root.name + ASIDE_SUFFIX)
    settle_interrupted_run(root, aside)
    if root.exists():
        root.rename(aside)
    try:
        yield
    except BaseException:
        bring_back(root, aside)
        raise
    try:
        remove(aside)
    except OSError as error:
        print(f"what stood at {root} before stays at {aside} until the next provision removes it: {error}")


@contextlib.contextmanager
def alone(root: Path) -> Iterator[None]:
    """The one provision of this account, with no operation holding the toolchain (`held_for_use`)."""
    with lock_file(root).open("a+b") as handle:
        try:
            hosts.host_api.take_lock(handle)
        except OSError as error:
            raise Refusal(f"{root} is in use, by another provision or a running operation: {error}") from error
        yield


def work_prefix(root: Path) -> str:
    return root.name + WORK_SUFFIX


def sweep_interrupted_work(root: Path) -> None:
    """What a killed run left beside the target: taken alone, so that no run still uses it."""
    for work in root.parent.glob(f"{work_prefix(root)}*"):
        remove(work)


Entry = TypeVar("Entry")  # a lock's record of one download


def provide(root: Path, lock: Path, what: str, entries: Sequence[tuple[Entry, Download]],
            installer: Callable[[Sequence[tuple[Entry, Path]], Path, Path], None]) -> None:
    """Confirm what stands at `root`, or build it from `lock`: `installer` builds the target from each entry with its
    checked download, in the lock's order, a work folder and the target. A refusal leaves the previous one in place
    (decision 10)."""
    if is_current(root, lock):
        print(f"{what} current at {root}")
        return
    digest = lock_digest(lock)
    root.parent.mkdir(parents=True, exist_ok=True)
    with alone(root):
        sweep_interrupted_work(root)
        work = Path(tempfile.mkdtemp(prefix=work_prefix(root), dir=root.parent))
        try:
            folder = work / "downloads"
            folder.mkdir()
            print(f"fetching {len(entries)} downloads")
            paths = programs.parallel_map(lambda entry: fetch(entry[1], folder), entries)
            print(f"installing at {root}")
            with replacing(root):
                installer([(entry, path) for (entry, _download), path in zip(entries, paths, strict=True)], work, root)
                (root / STAMP_NAME).write_text(digest + "\n", encoding="utf-8")
        finally:
            shutil.rmtree(work)
    print(f"{what} built at {root}")


def provision(root: Path, lock: Path = LOCK) -> None:
    """Confirm the toolchain at `root`, or build it."""
    provide(root, lock, "toolchain", [(download, download) for download in read_lock(lock)], install)


def run() -> None:
    provision(hosts.PROVISIONED_ROOT)
