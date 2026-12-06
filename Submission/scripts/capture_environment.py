#!/usr/bin/env python3
"""Write a reproducible environment/build manifest to results/environment.txt.

The review proposal asks for an environment lock and build log alongside the
result artifacts. This script records what the current host actually provides;
it does not install or pin anything.
"""
from __future__ import annotations

import platform
import shutil
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "results" / "environment.txt"
TOOLS = ("cmake", "ninja", "g++", "clang++", "make", "ctest")


def run(command: list[str]) -> str:
    try:
        completed = subprocess.run(
            command,
            cwd=ROOT,
            text=True,
            capture_output=True,
            timeout=30,
            check=False,
        )
    except (OSError, subprocess.TimeoutExpired) as exc:
        return f"<failed: {exc}>"
    text = (completed.stdout + completed.stderr).strip()
    return text if text else f"<exit {completed.returncode}, no output>"


def main() -> int:
    lines = [
        "PGM-index Track 2 — environment manifest",
        f"Generated (UTC): {datetime.now(timezone.utc).isoformat(timespec='seconds')}",
        f"Working directory: {ROOT}",
        "",
        "## Host",
        f"platform: {platform.platform()}",
        f"machine: {platform.machine()}",
        f"processor: {platform.processor()}",
        f"python: {sys.version.replace(chr(10), ' ')}",
        f"python executable: {sys.executable}",
        "",
        "## Toolchain",
    ]
    for tool in TOOLS:
        path = shutil.which(tool)
        lines.append(f"### {tool}")
        lines.append(f"path: {path or '<not on PATH>'}")
        if path:
            flag = "--version"
            lines.append(run([tool, flag]))
        lines.append("")
    lines.extend(
        [
            "## Python packages",
            run([sys.executable, "-m", "pip", "freeze"]),
            "",
            "## Source revision",
            run(["git", "rev-parse", "HEAD"]),
            run(["git", "status", "--short"]),
            "",
            "## Build command used for the archived results",
            "cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release",
            "cmake --build build",
            "/c/msys64/ucrt64/bin/ctest.exe --test-dir build --output-on-failure",
            "",
            "## Notes",
            "- Absolute latencies are host-specific; do not compare them with the paper.",
            "- The data/ key files are generated or downloaded; see data/README.md.",
            "- The SOSD raw file is not committed; see results/sosd_data.md.",
        ]
    )
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Wrote {OUT}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
