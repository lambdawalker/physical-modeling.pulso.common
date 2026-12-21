#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Package stereo and Multi CLAP binaries without including unrelated build files."""
import argparse
from pathlib import Path
import zipfile

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('root',type=Path);p.add_argument('--product',required=True)
    p.add_argument('--platform',choices=['linux','windows','macos'],required=True)
    p.add_argument('--directory',type=Path)
    a=p.parse_args();root=a.root.resolve()
    folder=a.directory or root/'bin'/('windows' if a.platform=='windows' else '')
    version=(root/'VERSION').read_text().strip()
    files=[folder/(a.product+suffix+'-'+version+'.clap') for suffix in ('','Multi')]
    for f in files:
        if not f.exists():raise SystemExit('Missing CLAP: '+str(f))
    platform={'linux':'Linux','windows':'Windows','macos':'macOS'}[a.platform]
    out=root/'dist';out.mkdir(exist_ok=True)
    with zipfile.ZipFile(out/f'{a.product}-{version}-{platform}-CLAP.zip','w',zipfile.ZIP_DEFLATED) as z:
        for f in files:
            for item in sorted(f.rglob('*')) if f.is_dir() else [f]:
                z.write(item,item.relative_to(folder))
        notices=(folder/(a.product+'.app/Contents/Resources/Notices.txt') if a.platform=='macos' else root/('Source/standalone/out/'+a.product+'.app/Contents/Resources/Notices.txt'))
        z.write(notices,'Notices.txt')
        z.write(root/'LICENSE','LICENSE.txt')
        z.write(root/'Source/DPF/LICENSE','DPF-LICENSE.txt')
        z.write(root/'Source/vendor/pulso/common/LICENSE','Common-LICENSE.txt')
        z.write(root/'Source/vendor/pulso/art/LICENSE','Art-LICENSE.txt')
if __name__=='__main__':main()
