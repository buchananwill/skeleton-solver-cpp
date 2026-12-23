"""This host's toolchain, found by the module `hosts` names. It stands above that module and above what both resolves
share in `toolchains`, and naming the module keeps a Windows-only one unimported elsewhere (Linux workspace decision 2).
"""

from __future__ import annotations

import importlib

import hosts
import programs
from toolchains import Toolchain


def resolve() -> Toolchain:
    toolchain = importlib.import_module(hosts.TOOLCHAIN_RESOLVER).resolve()
    programs.require_tool(hosts.host_api.GIT, [hosts.host_api.GIT_ROOT])
    return toolchain
