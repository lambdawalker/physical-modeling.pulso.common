#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["fonttools==4.69.1", "pillow==13.0.0"]
# ///
"""Generate portable editor includes into an explicit output directory."""
from __future__ import annotations

import argparse
from io import BytesIO
import logging
from pathlib import Path
import re
import tempfile


def generate_source(root: Path, alias: str | None = None, namespace: str | None = None):
    src = root / "Source"
    if alias is None:
        info = (src / "DistrhoPluginInfo.h").read_text(encoding="utf-8")
        brand = re.search(r'^#define\s+DISTRHO_PLUGIN_BRAND\s+"(\w+)"', info, re.M)
        if not brand:
            raise ValueError("Cannot infer the C++ instrument alias, provide --alias")
        alias = brand[1]
    namespace = namespace or alias.lower()
    for ident in (alias, namespace):
        if not re.fullmatch(r"[a-zA-Z_][a-zA-Z_0-9]*", ident):
            raise ValueError(f"Expected a C++ identifier, got {ident!r}")
    result = {
        "voice.inc": 'struct MidiEvent {unsigned frame,size; unsigned char data[3];};\n'
                     '#include "Engine.hpp"\n' + f'using {alias}=Engine;\n',
    }
    # Pulso editors include Art.hpp directly in both rendering paths.
    # Earlier releases still embed geometry in Scene.hpp for extraction.
    if (src / "Art.hpp").is_file():
        return result
    scene = (src / "Scene.hpp").read_text(encoding="utf-8")
    start = re.search(r"^namespace " + namespace + r"\s*\{", scene, re.M)
    stop = re.search(r"^// One offscreen\b", scene, re.M)
    if not start or not stop or stop.start() <= start.start():
        raise ValueError("Expected the instrument namespace followed by the offscreen renderer marker")
    result["mesh.inc"] = scene[start.start():stop.start()] + '}\n'
    return result


def fonts():
    # The optional packages are never imported during audit or core tests.
    from PIL import ImageFont
    from fontTools import subset
    logging.getLogger("fontTools.subset").setLevel(logging.ERROR)
    result = []
    for name, style in (("regularFont", ""), ("heavyFont", "-Bold"), ("monoFont", "Mono-Bold")):
        font = ImageFont.truetype("DejaVuSans" + style + ".ttf", 16)
        opts = subset.Options()
        opts.hinting = False
        face = subset.load_font(font.path, opts)
        try:
            sub = subset.Subsetter(options=opts)
            sub.populate(unicodes=[*range(32, 127), 0xe1, 0xb7, 0x2033, 0x2212, 0xb1])
            sub.subset(face)
            buf = BytesIO()
            face.save(buf)
            data = ",".join(map(str, buf.getvalue()))
            result.append("static const unsigned char " + name + "[]={" + data + "};\n")
        finally:
            face.close()
    return "".join(result)


def write_files(directory, files):
    directory.mkdir(parents=True, exist_ok=True)
    # Stage complete files next to their destination before atomic replacement.
    with tempfile.TemporaryDirectory(dir=directory) as work:
        for name, content in files.items():
            (Path(work) / name).write_bytes(content.encode("utf-8"))
        for name in files:
            tmp = Path(work) / name
            dst = directory / name
            if not dst.is_file() or dst.read_bytes() != tmp.read_bytes():
                tmp.replace(dst)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("project", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--alias")
    parser.add_argument("--namespace")
    selection = parser.add_mutually_exclusive_group()
    selection.add_argument("--no-fonts", action="store_true")
    selection.add_argument("--fonts-only", action="store_true",
                           help="For products which directly include their engine headers")
    args = parser.parse_args()
    try:
        files = {} if args.fonts_only else generate_source(args.project, args.alias, args.namespace)
        if not args.no_fonts:
            files["font.inc"] = fonts()
        write_files(args.out, files)
    except (ImportError, OSError, ValueError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
