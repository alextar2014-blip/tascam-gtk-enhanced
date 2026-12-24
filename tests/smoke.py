"""Offline checks. No GUI, audio device or existing profile needed."""
from pathlib import Path
import tempfile
import runpy
import subprocess as sp
import os
import shutil

ROOT = Path(__file__).resolve().parents[1]
os.chdir(ROOT)
launcher = ROOT / "tascam-gtk-enhanced"
app = runpy.run_path(str(launcher))
with tempfile.TemporaryDirectory() as work:
    private = Path(work)
    data = private / "data with spaces"
    env = dict(os.environ, HOME=work, XDG_DATA_HOME=str(data), XDG_STATE_HOME=str(private/"state"),
               GSETTINGS_SCHEMA_DIR=str(ROOT/"data"), GSETTINGS_BACKEND="memory")
    env.pop("DISPLAY", None)
    env.pop("WAYLAND_DISPLAY", None)
    def run(*cmd):
        return sp.check_output(cmd, env=env, text=True, timeout=20)
    assert app["VERSION"] in run(launcher, "--version")
    assert sp.run([launcher, "--scale", "137"], env=env, stderr=sp.PIPE).returncode == 2
    assert sp.run([launcher, "--read-only", "--demo"], env=env, stderr=sp.PIPE).returncode == 2
    assert run("gsettings","get","org.tascamgtk.Enhanced","scale").strip()=="150"
    snap = app["snapshot"]
    fake = private/"alsactl"
    def stub(text):
        fake.write_text('#!/bin/sh\n[ "$1 $2 $3 $5 $6" = "-L -U -f store US16x08" ] || exit 1\n'
                        + "echo '" + text + "' > \"$4\"\n")
        fake.chmod(0o700)
    stub("incomplete")
    try:
        snap(private/"snap", fake)
        raise AssertionError("incomplete backup accepted")
    except ValueError:
        pass
    stub(" ".join(app["CONTROLS"]))
    first=snap(private/"snap", fake)
    fake.unlink()
    assert snap(private/"snap", fake) == first
    assert len(list(first.parent.glob("*.state"))) == 1
    for _ in range(2):
        run("python3","-I","-B","install.py")
    target=data / launcher.name / launcher.name
    assert app["VERSION"] in run(target,"--version")
    entry = data/"applications/org.tascamgtk.Enhanced.desktop"
    assert str(target) in entry.read_text()
    if shutil.which("desktop-file-validate"):
        run("desktop-file-validate",entry)
    run("python3","-I","-B","install.py","--remove")
    assert not entry.exists() and not target.exists() and first.exists()
print("PASS · schema, launch options, simulated backup, install, update and removal")

