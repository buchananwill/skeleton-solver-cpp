"""Foundation decision 34's check of the vendored framework: its files and their build file, held to a digest."""

from __future__ import annotations

import hashlib
from collections.abc import Sequence
from pathlib import Path

import programs
from lint_files import SOURCE_CHECK_PREFIX, VENDORED, Finding

VENDORED_DIGEST_CHECK = f"{SOURCE_CHECK_PREFIX}vendored-digest"
VENDOR_BUILD = "tests/third_party/CMakeLists.txt"


def digest_of(root: Path, listed: Sequence[str]) -> str:
    """One SHA-256 over the vendored files and the file that builds them, each framed by its length and its bytes'."""
    digest = hashlib.sha256()
    for name in sorted(each for each in listed if each.startswith(VENDORED) or each == VENDOR_BUILD):
        for part in (name.encode(), (root / name).read_bytes()):
            digest.update(len(part).to_bytes(8, "big") + part)
    return digest.hexdigest()


def ignored_vendored(root: Path) -> list[str]:
    """Files beneath the vendored tree that git ignores, which the listing, and so the digest, never sees."""
    ignored = programs.git(root, "ls-files", "-z", "--others", "--ignored", "--exclude-standard", "--", VENDORED)
    return sorted(name for name in ignored.split("\0") if name and (root / name).is_file())


def digest_findings(root: Path, listed: Sequence[str], recorded: str) -> list[Finding]:
    found = [Finding(name, 1, VENDORED_DIGEST_CHECK, "is git-ignored inside the vendored tree, out of the digest")
             for name in ignored_vendored(root)]
    actual = digest_of(root, listed)
    if actual != recorded:
        found.append(Finding(VENDORED.rstrip("/"), 1, VENDORED_DIGEST_CHECK,
                             f"the vendored files and {VENDOR_BUILD} hash to {actual}, not the recorded {recorded}"))
    return found
