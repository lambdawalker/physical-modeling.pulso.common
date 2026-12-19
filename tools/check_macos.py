#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Offline page checksum check for the family's ad hoc signed universal binaries."""
import argparse
import hashlib
from pathlib import Path
import struct

CPU = {0x01000007: "x86_64", 0x0100000c: "arm64"}


def require(test, message):
    if not test:
        raise ValueError(message)


def region(data, offset, size):
    require(offset + size <= len(data), "Truncated Mach-O data")
    return data[offset:offset + size]


def code_pages(data, offset, size):
    signature = region(data, offset, size)
    magic, length, count = struct.unpack_from(">3I", signature)
    require(magic == 0xfade0cc0 and length <= size, "Bad signature header")
    require(12 + count * 8 <= length, "Bad signature index")
    for i in range(count):
        slot, start = struct.unpack_from(">II", signature, 12 + i*8)
        if slot != 0:
            continue
        cd = signature[start:length]
        magic, length_cd, _, flags, hashes, _, _, pages, limit = struct.unpack_from(">9I", cd)
        require(magic == 0xfade0c02 and 40 <= length_cd <= len(cd), "Bad CodeDirectory")
        require(flags & 2 and limit == offset, "Expected ad hoc signature and full page coverage")
        digest = {1: hashlib.sha1, 2: hashlib.sha256}.get(cd[37])
        require(digest and digest().digest_size == cd[36], "Unsupported page hash")
        require(0 < cd[39] < 32, "Unsupported page size")
        step = 1 << cd[39]
        require(pages == (limit+step-1)//step and hashes+pages*cd[36] <= length_cd,
                "Bad page table")
        for page in range(pages):
            pos = hashes + page*cd[36]
            part = data[page*step:min(limit, (page+1)*step)]
            require(digest(part).digest() == cd[pos:pos+cd[36]], f"Corrupt page {page}")
        return pages
    raise ValueError("No primary CodeDirectory")


def check(binary):
    raw = binary.read_bytes()
    require(struct.unpack_from(">II", raw) == (0xcafebabe, 2), "Expected a two-slice universal file")
    result = {}
    for i in range(2):
        cpu, _, offset, size, _ = struct.unpack_from(">5I", raw, 8 + i*20)
        require(cpu in CPU and CPU[cpu] not in result, "Missing or duplicate architecture")
        data = region(raw, offset, size)
        require(struct.unpack_from("<II", data) == (0xfeedfacf, cpu), "Mismatched Mach-O header")
        commands, cmd_size = struct.unpack_from("<II", data, 16)
        pos = 32
        for _ in range(commands):
            kind, n = struct.unpack_from("<II", data, pos)
            require(n >= 8 and pos+n <= min(len(data), 32+cmd_size), "Invalid load command")
            if kind == 0x1d:
                require(n >= 16, "Truncated LC_CODE_SIGNATURE")
                result[CPU[cpu]] = code_pages(data, *struct.unpack_from("<II", data, pos+8))
                break
            pos += n
        else:
            raise ValueError("Missing LC_CODE_SIGNATURE")
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", type=Path, nargs="+", help="Mach-O binaries inside .app or .framework")
    for path in parser.parse_args().files:
        try:
            print(path, check(path))
        except (OSError, ValueError, struct.error) as exc:
            parser.error(f"{path}  {exc}")
