#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Compile the native portable editor and Art models for the browser."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

COMMON = Path(__file__).resolve().parents[2]
COMPACT = {'Chispa', 'Semilla', 'Surco'}

def build_editor(root, product, out):
    source = root / 'Source'
    if not (source/'vendor/bgfx/3rdparty/stb/stb_truetype.h').is_file():
        raise RuntimeError('Initialize Source/vendor/bgfx (the editor needs its pinned font rasterizer)')
    with tempfile.TemporaryDirectory(prefix='pulso-editor-') as directory:
        temp = Path(directory)
        # Compact renderers include standalone/font.inc relative to the source
        # root; the other renderers include font.inc directly.
        fonts = temp/'standalone'; fonts.mkdir()
        args = ['uv', 'run', str(COMMON/'tools/generate_includes.py'), str(root), '--out', str(fonts)]
        if product in COMPACT:
            args.append('--fonts-only')
        subprocess.run(args, check=True)
        # Use the native source unchanged except for platform includes. Relative
        # product includes are resolved explicitly from this temporary adapter.
        code = (source/'standalone/main.cpp').read_text()
        code = code.replace('#include "../', '#include "')
        if product not in COMPACT:
            if code.count('else running=false;')!=1:
                raise RuntimeError('Native Escape handling changed; review the browser adapter')
            code=code.replace('else running=false;','else pulso_web::panic=true;')
            code = code.replace('#include "midi.hpp"',
                'void openMidi(){} void closeMidi(){} void pollMidi(){}\n'
                'void postNote(int,int){}')
        if product in COMPACT:
            marker='a.read=end;'
            replacement='a.read=end; pulso_web::drain(events,n,capacity);'
        else:
            marker='float* out=(float*)data;'
            replacement='pulso_web::drain(queue,queued,128); float* out=(float*)data;'
        if code.count(marker)!=1:
            raise RuntimeError('Native audio callback changed; review the web MIDI adapter')
        code=code.replace(marker,replacement)
        if product in COMPACT:
            marker='while (running) {'
            if code.count(marker)!=1:
                raise RuntimeError('Native event loop changed; review browser persistence')
            code=code.replace(marker,'pulso_web::save=[&]{layout.save(p.book());};\n'+marker)
        (temp/'main.cpp').write_text(code)
        subprocess.run([os.environ.get('EMXX','em++'), '-std=c++20', '-O2', '-fno-rtti',
            '-I'+str(source), '-I'+str(source/'vendor/pulso/common/include'), '-I'+str(temp), '-I'+str(fonts),
            '-include', str(COMMON/'web/editor_platform.hpp'),
            str(temp/'main.cpp'), str(COMMON/'web/editor_files.cpp'),
            '-sUSE_SDL=2', '-sASYNCIFY=1', '-sASYNCIFY_STACK_SIZE=131072',
            '-sALLOW_MEMORY_GROWTH=1', '-sINITIAL_MEMORY=67108864', '-sSTACK_SIZE=2097152',
            '-sMODULARIZE=1', '-sEXPORT_ES6=1', '-sEXPORT_NAME=createPulsoEditor',
            '-sENVIRONMENT=web', '-sEXIT_RUNTIME=0', '-lidbfs.js',
            '-sEXPORTED_RUNTIME_METHODS=["FS","callMain","ccall","ENV","addRunDependency","removeRunDependency"]', '-sINVOKE_RUN=0',
            '-o', str(out/'editor.js')], check=True)
    shutil.copy2(COMMON/'web/editor.html',out/'index.html')

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('product_root',type=Path)
    parser.add_argument('--product',required=True)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args()
    args.output.mkdir(parents=True,exist_ok=True)
    build_editor(args.product_root.resolve(),args.product,args.output.resolve())

if __name__=='__main__': main()
