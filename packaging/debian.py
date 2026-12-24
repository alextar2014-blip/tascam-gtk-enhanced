#!/usr/bin/python3 -I
"""Produce a local Debian 13 amd64 package, after make."""
from pathlib import Path
import runpy
import subprocess as sp
import tempfile
import os

os.umask(0o022)
root = Path(__file__).resolve().parents[1]
os.chdir(root)
tools = runpy.run_path(str(root / 'install.py'))
if sp.check_output(['dpkg','--print-architecture'], text=True).strip() != "amd64":
    raise SystemExit("The Debian package is for amd64. Use make install on other platforms.")
name = tools["NAME"]
version = "0.1.0~beta1"
out = root / "build" / f"{name}_{version}_amd64.deb"
with tempfile.TemporaryDirectory() as tmp:
    tree = Path(tmp) / 'pkg'
    lib = tree/'usr/lib'/name
    tools['copy_files'](lib)
    sp.run(['strip', '--strip-unneeded', lib/'build/mixer'], check=True)
    binary = tree/'usr/bin'/name
    binary.parent.mkdir(parents=True)
    binary.symlink_to(f"../lib/{name}/{name}")
    icon = tree/'usr/share/icons/hicolor/scalable/apps'/f'{name}.svg'
    icon.parent.mkdir(parents=True)
    icon.write_bytes((root/'data/icon.svg').read_bytes())
    entry = tree/'usr/share/applications'/tools['LAUNCHER']
    entry.parent.mkdir(parents=True)
    entry.write_text(tools['desktop']('/usr/bin/'+name, name))
    doc = tree/'usr/share/doc'/name
    doc.mkdir(parents=True)
    (doc/'copyright').write_text((root/'LICENSE').read_text() + '\n' + (root/'NOTICE.md').read_text()
                                 + '\n' + (root/'src/OMainWnd.cpp').read_text().split('/*',1)[1].split('*/',1)[0])
    for f in ('README.md','README.ru.md'):
        (doc/f).write_bytes((root/f).read_bytes())
    ctrl = tree/'DEBIAN/control'
    ctrl.parent.mkdir()
    ctrl.write_text(f"""Package: {name}
Version: {version}
Architecture: amd64
Section: sound
Priority: optional
Maintainer: Tascam GTK Enhanced <322527355+alextar2014-blip@users.noreply.github.com>
Depends: python3, alsa-utils, libgtkmm-3.0-1t64, libxml++2.6-2v5, libasound2t64, librsvg2-common, libc6, libstdc++6
Description: Independent US-16x08 DSP mixer for Linux
 GTK 3 controls, routing and monitoring, with an offline demo.
""")
    sp.run(['dpkg-deb','--build','--root-owner-group',tree,out], check=True)

