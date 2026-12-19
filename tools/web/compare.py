#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Compare the worklet-harness performance with the same native DPF adapter."""
import argparse
import array
import ctypes as c
import math
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__);p.add_argument('native');p.add_argument('wasm',type=Path);p.add_argument('--note',type=int,default=60);a=p.parse_args()
e=c.CDLL(str(Path(a.native).resolve()))
e.pulso_init.argtypes=[c.c_double];e.pulso_get.restype=c.c_float;e.pulso_set.argtypes=[c.c_uint,c.c_float]
e.pulso_output.restype=c.POINTER(c.c_float)
assert e.pulso_init(48000)
for i in range(e.pulso_count()):
    if not e.pulso_flags(i)&16 and e.pulso_set(i,e.pulso_get(i))!=1:raise AssertionError(i)
e.pulso_midi(176,120,0)
rendered=array.array('f')
def render(n):
    assert e.pulso_render(n)
    left,right=e.pulso_output(0),e.pulso_output(1)
    for i in range(n):rendered.extend((left[i],right[i]))
render(32);e.pulso_midi(144,a.note,110);render(96)
for _ in range(199):render(128)
web=array.array('f');web.frombytes(a.wasm.read_bytes());assert len(web)==len(rendered)
assert all(math.isfinite(x) for x in web)
error=max(abs(x-y) for x,y in zip(web,rendered));assert error<2e-5,error
print(f'Native/Wasm max absolute sample difference: {error:.9g} ({len(web)//2} stereo frames)')
e.pulso_destroy()
