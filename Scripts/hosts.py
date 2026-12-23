"""Which host this is, and the answer to everything that differs by it (Linux workspace decision 1).

The one module that asks. Each name below is a record or module that another module reads, so that it need not ask:
`host_api` is the operating system's twin, `ROSTER` the presets and refusals, `LINUX_SIDE` where a Linux preset's tools
are, `LINT` what lint reads, and `TOOLCHAIN_RESOLVER` the module whose `resolve` finds this host's toolchain.
"""

from __future__ import annotations

import sys

import host_roster
import lint_host
import linux_side
from toolchain_layout import TOOLCHAIN_FOLDER

IS_WINDOWS = sys.platform == "win32"

if IS_WINDOWS:
    import windows_api as host_api

    ROSTER = host_roster.WINDOWS
    LINUX_SIDE = linux_side.THROUGH_WSL
    LINT = lint_host.WINDOWS
    TOOLCHAIN_RESOLVER = "toolchain_windows"
else:
    import posix_api as host_api

    PROVISIONED_ROOT = host_api.profile_directory() / TOOLCHAIN_FOLDER
    ROSTER = host_roster.WORKSPACE
    LINUX_SIDE = linux_side.provisioned(PROVISIONED_ROOT)
    LINT = lint_host.provisioned(PROVISIONED_ROOT)
    TOOLCHAIN_RESOLVER = "toolchain_provisioned"
