#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Read the DPF percussion projects in a workspace without loading or building them."""
from __future__ import annotations

import argparse
from collections import defaultdict
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess

INFO = Path("Source/DistrhoPluginInfo.h")
# Deliberately exclude vendor trees, builds, demos, captures and generated includes.
PATTERNS = ("Source/*.hpp", "Source/*.cpp", "Source/*.h", "Source/*.mk", "Source/Makefile",
            "Source/standalone/*.py", "Source/standalone/*.hpp", "Source/standalone/*.cpp",
            "Source/standalone/*.sh", "scripts/*.sh", "scripts/*.py", "packaging/*.sh",
            "packaging/*.swift", "packaging/*.nsi", "packaging/debian/*", ".github/workflows/*.yml")
BLOCKS = {"Source/Scene.hpp": ("Renderer",),
          "Source/EditorLayout.hpp": ("Canvas", "Rect", "Track", "Painter"),
          "Source/Engine.hpp": ("Resonator", "ContactBand", "Space"),
          "Source/Membrane.hpp": ("Mode",)}


def discover(root: Path) -> list[Path]:
    if (root / INFO).is_file():
        return [root]
    return sorted(d for d in root.iterdir() if d.is_dir() and (d / INFO).is_file())


def pins(root):
    if not (root / ".git").exists() or not shutil.which("git"):
        return {}
    cmd = ["git", "--no-optional-locks", "-C", str(root), "ls-files", "-s",
           "--", "Source/DPF", "Source/vendor"]
    result = subprocess.run(cmd, capture_output=True, text=True)
    return {path: sha for sha, path in re.findall(r"^160000 (\w+) 0\t(.+)$", result.stdout, re.M)}


def source(path):
    return path.read_text(encoding="utf-8") if path.is_file() else ""


def inspect_project(root):
    """Parse literal declarations in the current family, not arbitrary C++."""
    info = source(root / INFO)
    issues = []
    def definitions(key):
        return re.findall(r'^#define\s+DISTRHO_PLUGIN_' + key + r'\s+"?([^"\n]+?)"?[ \t]*$', info, re.M)
    ids, uris, counts = (definitions(k) for k in ("UNIQUE_ID", "URI", "NUM_OUTPUTS"))
    brands = definitions("BRAND")
    name = brands[0] if brands else root.name
    src = root / "Source"
    entry = source(src / f"{name}.cpp")
    engine = source(src / "Engine.hpp")
    slots = re.search(r"\bmaxSlots\s*=\s*(\d+)", source(src / "Controls.hpp") + source(src / "Studio.hpp"))
    groups = re.search(r'initPortGroup\b.*?\bnames\s*\[\s*\]\s*=\s*\{([^}]+)\}', entry, re.S)
    buses = re.findall(r'"([^"]+)"', groups[1]) if groups else []
    outputs = [int(n) for n in counts if n.isdigit()]
    channels = max(outputs, default=0)
    room = buses.index("Room") if "Room" in buses else None
    if not entry or not engine:
        issues.append("Cannot find product entry point or Engine.hpp")
    if len(ids) != 2 or len(uris) != 2 or len(outputs) != 2 or min(outputs, default=0) != 2:
        issues.append("Expected literal plug-in IDs, URIs and stereo/Multi channel counts")
    if any(len(value) != 4 for value in ids):
        issues.append("A DPF plug-in ID must have four characters")
    if len(buses)*2 != channels or room is None:
        issues.append("Check Multi port names, room placement and declared output count")
    if slots and (int(slots[1])+1)*2 != channels:
        issues.append("Voice count plus room disagrees with Multi channel count")
    if not slots:
        issues.append("Could not infer maxSlots")
    for value in re.findall(r'DISTRHO_PLUGIN_NUM_OUTPUTS\s*==\s*(\d+)', entry):
        if int(value) != channels:
            issues.append(f"Processor expects {value} Multi channels, declaration has {channels}")
    for value in re.findall(r'if\s*\(multi\)\s*for\s*\([^;]*;\s*\w+\s*<\s*(\d+)[^)]*\)\s*std::fill_n', engine):
        if int(value) != channels:
            issues.append(f"Engine clears {value} channels, declaration has {channels}")
    # Literal array indices and the older out[multi ? 8 : 0] convention.
    indices = [int(n) for n in re.findall(r'\bout\s*\[\s*(?:multi\s*\?\s*)?(\d+)\s*[:\]]', engine)]
    if indices and max(indices) >= channels:
        issues.append(f"Engine addresses out[{max(indices)}] with {channels} declared channels")
    if room is not None and indices and not {room*2, room*2+1}.issubset(indices):
        issues.append("Literal room indices differ from the port group order, review manually")
    version = source(root / "VERSION").strip()
    code_version = re.search(r'd_version\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\)', entry)
    if not code_version or ".".join(code_version.groups()) != version:
        issues.append("VERSION and the processor version disagree or are missing")
    return dict(directory=root.name, name=name, version=version, ids=ids, uris=uris,
                voices=int(slots[1]) if slots else None, multi_channels=channels,
                groups=buses, room_pair=room + 1 if room is not None else None,
                pins=pins(root), issues=issues)


def shared_blocks(path, text):
    # These declarations terminate with an unindented closing brace in the
    # current sources. A formatting change simply removes the match.
    for name in BLOCKS.get(path, ()):
        match = re.search(r'^(?:class|struct) ' + name + r' \{.*?^\};', text, re.M | re.S)
        if match:
            yield path + "#" + name, match[0]


def audit(root):
    projects = []
    owners = {}
    groups = defaultdict(list)
    issues = []
    for directory in discover(root):
        p = inspect_project(directory)
        projects.append(p)
        if (directory / ".git").exists() and shutil.which("git"):
            modules = source(directory / ".gitmodules")
            for path in re.findall(r'^\s*path\s*=\s*(Source/(?:DPF|vendor/[^\s]+))\s*$', modules, re.M):
                if path not in p["pins"]:
                    p["issues"].append(f"Missing Git link for declared submodule {path}")
        pin = p["pins"].get("Source/vendor/pulso/common")
        release = directory / ".github/workflows/release.yml"
        if pin and release.exists():
            caller = source(release)
            match = re.search(r"physical-modeling\.pulso\.common/\.github/workflows/build-vst\.yml@([^\s]+)", caller)
            if match and match[1] != pin:
                p["issues"].append("Shared build workflow differs from the Common Git link")
        for field in ("ids", "uris"):
            for value in p[field]:
                key = (field, value)
                if key in owners:
                    issues.append(f"{directory.name} and {owners[key]} share {value}")
                owners[key] = directory.name
        for pattern in PATTERNS:
            for file in sorted(directory.glob(pattern)):
                if file.is_symlink() or not file.is_file():
                    continue
                rel = file.relative_to(directory).as_posix()
                data = file.read_bytes()
                groups[rel, hashlib.sha256(data).hexdigest()].append(directory.name)
                if rel in BLOCKS:
                    for label, block in shared_blocks(rel, data.decode("utf-8")):
                        groups[label, hashlib.sha256(block.encode()).hexdigest()].append(directory.name)
    for path in sorted({path for project in projects for path in project["pins"]}):
        # Only compare a dependency across consumers that declare it. A Cairo-only
        # project, for example, does not require the bgfx, bimg or bx modules.
        # Art and Common support staggered upgrades. Check the actual workflow
        # revision of each consumer instead of requiring lockstep releases.
        if path in ("Source/vendor/pulso/art", "Source/vendor/pulso/common"):
            continue
        versions = {p["pins"][path] for p in projects if path in p["pins"]}
        if len(versions) > 1:
            issues.append(f"Different submodule pins for {path}")
    duplicates = [dict(source=path, projects=names, sha256=digest)
                  for (path, digest), names in sorted(groups.items()) if len(names) > 1]
    return dict(projects=projects, shared=duplicates, issues=issues)


def describe(report):
    for p in report["projects"]:
        print(f"{p['directory']} {p['version']}    {p['voices']} voices    "
              f"{p['multi_channels']} outputs    room pair {p['room_pair']}    {' '.join(p['ids'])}")
        for issue in p["issues"]:
            print(f"  ! {issue}")
    for issue in report["issues"]:
        print(f"! {issue}")
    for item in report["shared"]:
        print(f"{item['source']:42s} {', '.join(item['projects'])}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="Workspace or individual instrument root")
    parser.add_argument("--json", action="store_true")
    parser.add_argument("--strict", action="store_true", help="Exit 1 on detected inconsistencies")
    args = parser.parse_args()
    if not args.root.is_dir():
        parser.error("Expected a directory")
    report = audit(args.root)
    if not report["projects"]:
        parser.error("No Source/DistrhoPluginInfo.h found")
    if args.json:
        print(json.dumps(report, indent=2))
    else:
        describe(report)
    if args.strict and (report["issues"] or any(p["issues"] for p in report["projects"])):
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
