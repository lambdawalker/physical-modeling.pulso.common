#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
import urllib.request as web, json, zipfile, hashlib, io, pathlib
for f in json.load(web.urlopen('https://pypi.org/pypi/pysdl2-dll/2.32.10/json'))['urls']:
    for suffix,target in [('universal2','mac'),('2_28_x86_64','linux'),('win_amd64','win')]:
        if not f['filename'].endswith(suffix+'.whl'):continue
        data=web.urlopen(f['url']).read()
        assert hashlib.sha256(data).hexdigest()==f['digests']['sha256']
        z=zipfile.ZipFile(io.BytesIO(data))
        for n in z.namelist():
            if n.endswith(("/SDL2","/SDL2.dll","/libSDL2-2.0.so")):
                print(n)
                p=pathlib.Path(target)/pathlib.Path(n).name
                p.parent.mkdir(exist_ok=True)
                p.write_bytes(z.read(n))
