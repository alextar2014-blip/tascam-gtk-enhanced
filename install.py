#!/usr/bin/python3 -I
"""Install into the user's XDG data directory or remove the installed files."""
import argparse
import os
from pathlib import Path
import tempfile
import shutil

SOURCE = Path(__file__).resolve().parent
NAME = 'tascam-gtk-enhanced'
LAUNCHER = 'org.tascamgtk.Enhanced.desktop'
FILES = [NAME, 'build/mixer', 'LICENSE', 'NOTICE.md', 'data/icon.svg',
         'data/gschemas.compiled', 'data/org.tascamgtk.Enhanced.gschema.xml',
         *(f'data/style-{n}.css' for n in (100,125,150,200))]


def copy_files(dest):
    for name in FILES:
        path = dest / name
        path.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(SOURCE/name, path)
        path.chmod(0o755 if name in (NAME, "build/mixer") else 0o644)


def desktop(command, icon):
    if any(c in str(command) for c in '"$' + chr(96) + '\\\n\r'):
        raise SystemExit("Unsupported character in the install path")
    template = (SOURCE / "packaging/app.desktop.in").read_text()
    return template.replace("@EXEC@", '"' + str(command).replace("%","%%") + '"').replace("@ICON@", str(icon))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--remove", action="store_true")
    args = parser.parse_args()
    if os.getuid() == 0:
        raise SystemExit("Run as a regular desktop user, without sudo.")
    data = Path(os.getenv("XDG_DATA_HOME") or Path.home()/".local/share").absolute()
    app = data / NAME
    entry = data / "applications" / LAUNCHER
    marker = ".enhanced-install"
    if app.is_symlink() or (app.exists() and not (app/marker).is_file()):
        raise SystemExit(f"Unmanaged installation at {app}")
    if entry.is_symlink() or (entry.exists() and f'Icon={app}/data/icon.svg\n' not in entry.read_text()):
        raise SystemExit(f"Existing shortcut belongs to another installation at {entry}")
    if args.remove:
        entry.unlink(missing_ok=True)
        if app.is_dir():
            for child in ("data", "build"):
                if (app/child).is_symlink():
                    raise SystemExit("Unexpected symlink in the app directory")
            for name in FILES + [marker]:
                (app/name).unlink(missing_ok=True)
            for path in (app/"data", app/"build", app):
                if path.is_dir() and not any(path.iterdir()):
                    path.rmdir()
        print("Removed app files. Mixer snapshots and settings retained.")
        return
    if not (SOURCE / "build/mixer").exists():
        raise SystemExit("Run make first.")
    if app.is_dir():
        allowed = set(FILES + [marker, "data", "build"])
        for f in app.rglob("*"):
            if f.is_symlink() or str(f.relative_to(app)) not in allowed:
                raise SystemExit(f"Unexpected file in installation, preserving {f}")
    text = desktop(app/NAME, app/"data/icon.svg")
    entry.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=data) as tmp:
        stage = Path(tmp)/"new"
        old = Path(tmp)/"old"
        copy_files(stage)
        (stage/marker).touch()
        with tempfile.NamedTemporaryFile(mode="w", dir=entry.parent, delete=False) as handle:
            handle.write(text)
        temp_entry = Path(handle.name)
        try:
            if app.exists():
                app.rename(old)
            try:
                stage.rename(app)
                temp_entry.replace(entry)
            except BaseException:
                if app.exists():
                    app.rename(stage)
                if old.exists():
                    old.rename(app)
                raise
        finally:
            temp_entry.unlink(missing_ok=True)
    print("Installed", app/NAME)


if __name__ == "__main__":
    main()

