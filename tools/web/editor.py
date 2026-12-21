#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Compile the native plug-in UI without a DSP engine or SDL audio backend."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

COMMON=Path(__file__).resolve().parents[2]

def build_editor(root,product,out):
    source=root/'Source'
    with tempfile.TemporaryDirectory(prefix='pulso-ui-') as directory:
        temp=Path(directory)
        metadata=temp/'knob-metadata'
        subprocess.run([os.environ.get('HOST_CXX','c++'),'-std=c++20','-O0',
            '-DPULSO_'+product.upper(),'-I'+str(source),
            '-I'+str(source/'vendor/pulso/common/include'),
            str(COMMON/'tools/web/knob-metadata.cpp'),'-o',str(metadata)],check=True)
        (out/'knob-pairs.js').write_text(subprocess.check_output([str(metadata)],text=True))
        subprocess.run(['uv','run',str(COMMON/'tools/generate_includes.py'),str(root),
            '--out',str(temp/'standalone'),'--fonts-only'],check=True)
        subprocess.run([os.environ.get('EMXX','em++'),'-std=c++20','-O2','-fno-rtti',
            '-DPULSO_BROWSER_UI','-D'+product.upper()+'_PORTABLE_UI','-I'+str(COMMON/'web/ui'),
            '-I'+str(source),'-I'+str(source/'vendor/pulso/common/include'),'-I'+str(temp),
            str(source/'Editor.cpp'),str(COMMON/'web/ui/bridge.cpp'),str(COMMON/'web/editor_files.cpp'),
            '-sALLOW_MEMORY_GROWTH=1','-sINITIAL_MEMORY=33554432','-sSTACK_SIZE=2097152',
            '-sMODULARIZE=1','-sEXPORT_ES6=1','-sEXPORT_NAME=createPulsoEditor',
            '-sENVIRONMENT=web','-lidbfs.js','--no-entry',
            '-sEXPORTED_RUNTIME_METHODS=["FS","ENV","HEAPU8","addRunDependency","removeRunDependency"]',
            '-o',str(out/'editor.js')],check=True)
    shutil.copy2(COMMON/'web/editor.html',out/'index.html')
    shutil.copy2(COMMON/'web/editor.css',out/'editor.css')
    for asset in (COMMON/'web').glob('*.css'):
        shutil.copy2(asset,out/asset.name)
    # Product layouts reuse shared widgets while keeping parameter policy and
    # branding in the instrument repository. Other products keep the default UI.
    (out/'product-editor.js').write_text('export default null;\n')
    for asset in (root/'web').glob('product-*'):
        if asset.suffix in ('.js','.css','.html'):
            shutil.copy2(asset,out/asset.name)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('product_root',type=Path);parser.add_argument('--product',required=True)
    parser.add_argument('--output',type=Path,required=True);args=parser.parse_args()
    args.output.mkdir(parents=True,exist_ok=True)
    build_editor(args.product_root.resolve(),args.product,args.output.resolve())
if __name__=='__main__':main()
