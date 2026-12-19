#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Compare isolated C++ primitives from trusted source checkouts. No VST targets."""
import argparse
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from audit import discover, shared_blocks  # noqa: E402
from generate_includes import generate_source  # noqa: E402


def fragments(src):
    """Keep DPF, product headers and the complete processor out of this test."""
    code = ['constexpr double pi = 3.141592653589793;']
    for filename in ("EditorLayout.hpp", "Engine.hpp", "Membrane.hpp"):
        path = src / filename
        if not path.is_file():
            continue
        for key, body in shared_blocks("Source/" + filename, path.read_text(encoding="utf-8")):
            if key.endswith("#Painter"):
                continue
            code.append(body)
    midi = (src / "MidiOrder.hpp").read_text(encoding="utf-8")
    order = re.search(r'^template<class Event> struct MidiOrder \{.*?^\};', midi, re.M | re.S)
    if not order:
        raise ValueError(f"Unsupported MIDI implementation in {src}")
    code.append(order[0])
    return "\n".join(code)


def compare(root, tmp):
    src = root / "Source"
    if not (src / "MidiOrder.hpp").exists():
        if not (src / "EditorLayout.hpp").exists():
            print(root.name, "skipped (no legacy editor comparison fixture)")
            return
        # After migration compare against the last independent implementation,
        # never against a second copy of the library under test.
        git = ["git", "-C", str(root)]
        migration = subprocess.check_output(
            git + ["log", "-1", "--diff-filter=D", "--format=%H", "--", "Source/MidiOrder.hpp"],
            text=True).strip()
        if not migration:
            raise ValueError(f"Need pre-migration history for {root}. Use a full checkout.")
        src = tmp / root.name / "Source"
        src.mkdir(parents=True)
        for file in ("EditorLayout.hpp", "Engine.hpp", "Membrane.hpp", "MidiOrder.hpp"):
            if file == "Membrane.hpp" and not (root / "Source" / file).exists():
                continue
            (src / file).write_bytes(subprocess.check_output(
                git + ["show", f"{migration}^:Source/{file}"]))
    blocks = fragments(src)
    tag = None
    if "struct ContactBand {" in blocks:
        tag = "CONTACT"
    elif "struct Mode {" in blocks and "struct Space {" in blocks:
        tag = "BOUNDED" if "double rate,double hand)" in blocks else "MEMBRANE"
    if not tag:
        raise ValueError(f"No recognized primitive set in {root}")
    (tmp / "original.inc").write_text(blocks, encoding="utf-8")
    exe = tmp / ("pm-parity.exe" if os.name == "nt" else "pm-parity")
    subprocess.run([os.environ.get("CXX", "c++"), "-O2", "-std=c++20", "-ffp-contract=off", "-UNDEBUG",
                    "-I", str(ROOT / "include"), "-iquote", str(tmp), "-DREF_"+tag,
                    str(ROOT / "tests/compare.cpp"), "-o", str(exe)], check=True, cwd=tmp)
    subprocess.run([str(exe)], check=True, cwd=tmp)
    checked = []
    for name, data in generate_source(root).items():
        old = root / "Source/standalone" / name
        if old.is_file():
            if data.encode() != old.read_bytes():
                raise ValueError(f"Generated include differs from {old}")
            checked.append(name)
    print(root.name, "passed", tag, "MIDI, geometry and DSP", *checked, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    args = parser.parse_args()
    projects = discover(args.root.resolve())
    if not projects:
        parser.error("No DPF projects found")
    with tempfile.TemporaryDirectory() as work:
        for project in projects:
            compare(project, Path(work))
