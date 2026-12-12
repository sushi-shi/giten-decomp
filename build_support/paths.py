"""Paths for the standalone build and its user-supplied toolchain."""
from __future__ import annotations

import os
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
BUILD = REPO / "build"
RETAIL = REPO
CONFIG = REPO


def msvc_dir() -> Path:
    return Path(os.environ["MSVC_DIR"])


def dxsdk_dir() -> Path:
    return Path(os.environ["DXSDK_DIR"])


def retail_exe() -> Path:
    return Path(os.environ["GITEN_RETAIL_EXE"])
