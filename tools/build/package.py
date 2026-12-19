#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
import os, struct, sys, shutil, subprocess, plistlib, zipfile, tarfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from check_macos import check

product, identifier, *resources = sys.argv[1:]
d=Path(os.environ.get("DEPS","/tmp/stand"))
version=Path('../../VERSION').read_text().strip()
Path('../../Downloads').mkdir(exist_ok=True)
app=Path(f'out/{product}.app/Contents')
fw=app/'Frameworks/SDL2.framework'
for folder in [app/'MacOS',app/'Resources',fw/'Versions/A/Resources']:
    folder.mkdir(parents=True,exist_ok=True)
def plist(p,name,identifier,kind,version):
    p.write_bytes(plistlib.dumps(dict(CFBundleExecutable=name,CFBundleIdentifier=identifier,
        CFBundleName=name,CFBundlePackageType=kind,CFBundleVersion=version,
        CFBundleShortVersionString=version,LSMinimumSystemVersion='11.0',NSHighResolutionCapable=True)))
plist(app/'Info.plist',product,identifier,'APPL',version)
plist(fw/'Versions/A/Resources/Info.plist','SDL2','org.libsdl.SDL2','FMWK','2.32.10')
lib=fw/'Versions/A/SDL2'
shutil.copyfile(d/'mac/SDL2',lib)
lib.chmod(0o755)
for name,dest in [('Versions/Current','A'),('Resources','Versions/Current/Resources'),('SDL2','Versions/Current/SDL2')]:
    if not (fw/name).is_symlink():(fw/name).symlink_to(dest)
# FAT Mach-O with both slices on 16 KiB boundaries.
exe=app/f'MacOS/{product}'
with exe.open('wb') as f:
    f.write(struct.pack('>II',0xcafebabe,2))
    offset=16384
    for i,arch in enumerate(['x86_64','aarch64']):
        data=Path(f'out/{product}-'+arch).read_bytes()
        cpu,sub=struct.unpack_from('<II',data,4)
        f.seek(8+i*20)
        f.write(struct.pack('>IIIII',cpu,sub,offset,len(data),14))
        f.seek(offset);f.write(data)
        offset=(f.tell()+16383)&~16383
exe.chmod(0o755)
licenses=app/'Resources/Notices.txt'
licenses.write_text('\n\n'.join(p.read_text() for p in (
    Path('../../LICENSE'), Path('../vendor/pulso/art/LICENSE'),
    Path('../vendor/pulso/common/LICENSE'), Path('../vendor/pulso/common/third_party/bgfx-LICENSE'), d/'SDL/LICENSE.txt', Path('../vendor/bgfx/3rdparty/stb/LICENSE'),
    Path('/usr/share/doc/fonts-dejavu-core/copyright'))))
shutil.copyfile('PLAY.txt',app/'Resources/PLAY.txt')
signer=next(d.glob('apple-codesign-*/rcodesign'))
subprocess.run([signer,'sign',app.parent],check=True)
for p in (lib,exe):check(p)
with zipfile.ZipFile(f'../../Downloads/{product}-macOS-universal.zip','w',zipfile.ZIP_DEFLATED) as z:
    for f in app.parent.rglob('*'):
        name=str(f.relative_to('out'))
        if f.is_symlink():
            info=zipfile.ZipInfo(name);info.create_system=3;info.external_attr=0o120777<<16
            z.writestr(info,os.readlink(f))
        else:z.write(f,name)
    z.write('PLAY.txt')
    for item in resources: z.write(Path('..')/item, item)
with zipfile.ZipFile(f'../../Downloads/{product}-Windows-x64.zip','w',zipfile.ZIP_DEFLATED) as z:
    for item in resources: z.write(Path('..')/item, f'{product}/{item}')
    for p in [Path(f'out/{product}.exe'),d/'win/SDL2.dll',licenses,Path('PLAY.txt')]:z.write(p,f'{product}/'+p.name)
with tarfile.open(f'../../Downloads/{product}-Linux-x64.tar.gz','w:gz') as z:
    for p in [Path(f'out/{product}'),licenses,Path('PLAY.txt')]:z.add(p,f'{product}/'+p.name)
    z.add(d/'linux/libSDL2-2.0.so',f'{product}/libSDL2-2.0.so.0')
