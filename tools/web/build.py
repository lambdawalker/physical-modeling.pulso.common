#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Build the existing stereo DPF instrument as a self-contained WAM and playground."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
from editor import build_editor

COMMON = Path(__file__).resolve().parents[2]
EXPORTS = ['init','destroy','count','name','symbol','unit','flags','min','max','get','set','midi','transport','output','render','state','snapshot']

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('product_root',type=Path)
    p.add_argument('--product',required=True)
    p.add_argument('--sdk',type=Path,required=True,help='WAM SDK checkout (pinned by CI)')
    p.add_argument('--output',type=Path)
    a=p.parse_args()
    root=a.product_root.resolve(); source=root/'Source'
    if not a.product.isidentifier() or not (source/(a.product+'.cpp')).is_file():
        p.error('Product must name an existing Source/<Product>.cpp')
    out=(a.output or root/'dist/web'/a.product).resolve();out.mkdir(parents=True,exist_ok=True)
    version=(root/'VERSION').read_text().strip()
    subprocess.run([os.environ.get('EMXX','em++'),'-std=c++20','-O2','-fno-rtti',
        '-DDGL_USE_FILE_BROWSER','-DDISTRHO_PLUGIN_TARGET_STATIC','-I'+str(source),'-I'+str(source/'DPF/distrho'),
        '-I'+str(source/'vendor/pulso/common/include'),str(source/(a.product+'.cpp')),
        str(COMMON/'web/bridge.cpp'),'-o',str(out/'engine.js'),
        '-sMODULARIZE=1','-sEXPORT_ES6=1','-sEXPORT_NAME=createPulsoEngine',
        '-sENVIRONMENT=web,worker','-sWASM_ASYNC_COMPILATION=1','-sFILESYSTEM=1',
        '-sINITIAL_MEMORY=67108864','-sALLOW_MEMORY_GROWTH=0','-sSTACK_SIZE=1048576',
        '-sEXPORTED_FUNCTIONS='+json.dumps(['_pulso_'+x for x in EXPORTS]),
        '-sEXPORTED_RUNTIME_METHODS=["UTF8ToString","HEAPF32","FS","ccall"]'],check=True)
    for f in list((COMMON/'web').glob('*.js'))+list((COMMON/'web').glob('*.css')):
        shutil.copy2(f,out/f.name)
    shutil.copy2(COMMON/'web/index.html',out/'wam.html')
    sdk=out/'sdk';sdk.mkdir(exist_ok=True)
    for f in (a.sdk/'src').glob('*.js'):
        if f.name!='prebuild.js':shutil.copy2(f,sdk/f.name)
    for f in (a.sdk/'src').glob('*LICENSE*'):shutil.copy2(f,sdk/f.name)
    shutil.copy2(a.sdk/'package.json',sdk/'package.json')
    descriptor=dict(identifier='music.pulso.'+a.product.lower()+'.web.v'+version,
        name=a.product,vendor='Pulso',version=version,apiVersion='2.0.0',
        description='Physical modeling percussion',isInstrument=True,
        hasAudioInput=False,hasAudioOutput=True,hasMidiInput=True,hasMidiOutput=False,
        hasAutomationInput=True,hasAutomationOutput=False,hasMpeInput=False,hasMpeOutput=False,
        hasOscInput=False,hasOscOutput=False,hasSysexInput=False,hasSysexOutput=False)
    (out/'descriptor.json').write_text(json.dumps(descriptor,indent=2)+'\n')
    (out/'config.js').write_text('export default '+json.dumps(descriptor)+';\n')
    notices=[root/'LICENSE',source/'DPF/LICENSE',source/'vendor/pulso/common/LICENSE',source/'vendor/pulso/art/LICENSE',
             source/'vendor/bgfx/3rdparty/stb/LICENSE',
             COMMON/'third_party/bgfx-LICENSE',COMMON/'third_party/SDL2-LICENSE',Path('/usr/share/doc/fonts-dejavu-core/copyright'),a.sdk/'package.json']
    (out/'LICENSES.txt').write_text('\n\n'.join(f.name+'\n'+f.read_text() for f in notices))
    build_editor(root,a.product,out)
    print(out)
if __name__=='__main__':main()
