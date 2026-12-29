#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Inspect existing VST3 bundles. Only --load executes trusted plug-in code."""
from __future__ import annotations

import argparse
import ctypes as ct
import re
from pathlib import Path
import subprocess
import sys

PLATFORMS = {
    "win32": ("x86_64-win", ".vst3", "InitDll", "ExitDll"),
    "darwin": ("MacOS", "", "bundleEntry", "bundleExit"),
    "linux": ("x86_64-linux", ".so", "ModuleEntry", "ModuleExit"),
}


def product_bundles(repo, folder):
    """Use the product's release version for both output configurations."""
    version = (repo / "VERSION").read_text().strip()
    source = (repo / "Source/Makefile").read_text()
    product = re.search(r"^PRODUCT\s*:=\s*(\w+)", source, re.MULTILINE).group(1)
    return [folder / f"{product}{suffix}-{version}.vst3" for suffix in ("", "Multi")]


def module_path(bundle, platform):
    directory, suffix, _, _ = PLATFORMS[platform]
    if bundle.suffix != ".vst3" or not bundle.is_dir():
        raise ValueError(f"Expected a .vst3 bundle directory, got {bundle}")
    binary = bundle / "Contents" / directory / (bundle.stem + suffix)
    if not binary.is_file() or binary.stat().st_size == 0:
        raise ValueError(f"Missing or empty module {binary}")
    return binary


def check_identity(factory, stem):
    """Read the same class name and identity that the host sees at scan time."""
    match = re.fullmatch(r"([A-Za-z]+?)(Multi)?-(\d+)\.(\d+)\.(\d+)", stem)
    if not match:
        return
    product, multi, major, minor, patch = match.groups()
    class Info(ct.Structure):
        _fields_ = [("cid", ct.c_uint32 * 4), ("count", ct.c_int32),
                    ("category", ct.c_char * 32), ("name", ct.c_char * 64)]
    read = ct.CFUNCTYPE(ct.c_int32, ct.c_void_p, ct.c_int32, ct.POINTER(Info))(factory[0][5])
    info = Info()
    if read(factory, 0, ct.byref(info)) != 0:
        raise RuntimeError("Could not read VST3 class information")
    version = f"{major}.{minor}.{patch}"
    expected = product + (" Multi " if multi else " ") + version
    word = int.from_bytes(bytes([0x81 if multi else 0x80, int(major), int(minor), int(patch)]), "big")
    if info.name.decode() != expected or info.cid[2] != word or not info.cid[3]:
        raise ValueError(f"Unexpected class for {stem}: {info.name!r} {bytes(info.cid).hex()}")
    print(expected, bytes(info.cid).hex())


def load_module(binary):
    # Same FUnknown.release and IPluginFactory.countClasses slots as the
    # original platform smoke tests. Run in a separate process per bundle.
    _, _, start, stop = PLATFORMS[sys.platform]
    module = ct.CDLL(str(binary.resolve()))
    enter, leave = getattr(module, start), getattr(module, stop)
    enter.restype = leave.restype = ct.c_bool
    enter.argtypes = [] if sys.platform == "win32" else [ct.c_void_p]
    leave.argtypes = []
    if not (enter() if sys.platform == "win32" else enter(None)):
        raise RuntimeError(f"Cannot initialize {binary}")
    try:
        factory_fn = module.GetPluginFactory
        factory_fn.restype = ct.POINTER(ct.POINTER(ct.c_void_p))
        factory = factory_fn()
        if not factory:
            raise RuntimeError("GetPluginFactory returned null")
        call = ct.CFUNCTYPE(ct.c_int32, ct.c_void_p)
        try:
            count = call(factory[0][4])(factory)
            if count < 1:
                raise RuntimeError("Factory has no classes")
            check_identity(factory, binary.parents[2].stem)
            print(f"{binary}    {count} classes")
        finally:
            call(factory[0][2])(factory)
    finally:
        leave()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bundles", type=Path, nargs="*")
    parser.add_argument("--product-dir", type=Path, nargs=2, metavar=("REPO", "BIN"),
                        help="Check both versioned bundles in a build directory")
    parser.add_argument("--platform", choices=PLATFORMS, default=sys.platform)
    parser.add_argument("--load", action="store_true", help="Load trusted native modules in child processes")
    parser.add_argument("--worker", action="store_true", help=argparse.SUPPRESS)
    args = parser.parse_args()
    if args.platform not in PLATFORMS or (args.load and args.platform != sys.platform):
        parser.error("Loading requires a matching native platform")
    if args.product_dir:
        if args.bundles:
            parser.error("Pass either bundles or --product-dir")
        args.bundles = product_bundles(*args.product_dir)
    if not args.bundles:
        parser.error("Expected VST3 bundles")
    for bundle in args.bundles:
        try:
            path = module_path(bundle, args.platform)
            if not args.load:
                print(path)
            elif args.worker:
                load_module(path)
            else:
                subprocess.run([sys.executable, __file__, "--load", "--worker", "--", str(bundle)],
                               check=True, timeout=30)
        except (AttributeError, OSError, ValueError, RuntimeError, subprocess.SubprocessError) as exc:
            parser.error(str(exc))


if __name__ == "__main__":
    main()
