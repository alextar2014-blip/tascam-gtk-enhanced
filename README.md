# Tascam GTK Enhanced

[Download Debian 13 amd64 (.deb)](https://github.com/alextar2014-blip/tascam-gtk-enhanced/releases/download/v0.1.0-beta.1/tascam-gtk-enhanced_0.1.0.beta1_amd64.deb) · [Release notes and source](https://github.com/alextar2014-blip/tascam-gtk-enhanced/releases/tag/v0.1.0-beta.1) · [SHA-256 checksums](https://github.com/alextar2014-blip/tascam-gtk-enhanced/releases/download/v0.1.0-beta.1/SHA256SUMS.txt)

**A Linux control panel for the TASCAM US-16x08** · 0.1.0 beta 1 · [Русская версия](README.ru.md)

Select an input to see its EQ and compressor alongside all sixteen channel strips. Adjust the hardware mixer, monitor levels and route the eight outputs from one window. The application uses ALSA mixer controls. Audio stays in the interface and your recording software.

![Compact mixer in offline demo mode at 100%, with Analog 1 selected](docs/demo-en-100.png)

The project started when **Aleksandr Tarasov** moved a studio workstation to Linux. He wanted controls that felt familiar and labels he could read from his usual seat. He specified the changes and tried the first 150% prototype on his own US-16x08. **Detlef Urban** wrote the original [Tascam GTK](https://github.com/onkelDead/tascam-gtk). The changes to code and interface were implemented with **OpenAI Codex**. See [credits and provenance](NOTICE.md).

## Try it without hardware

On Debian 13, open a terminal in the extracted source directory. Use your regular account for the build and the mixer.

~~~sh
sudo apt install build-essential pkg-config python3 libgtkmm-3.0-dev libasound2-dev libxml++2.6-dev libglib2.0-bin alsa-utils librsvg2-common
make -j2
./tascam-gtk-enhanced --demo --scale 100 --language en
~~~

Demo mode has simulated meters and no ALSA device access. Click **Analog 1** through **Analog 16** in Compact view to select a channel. Try the EQ and compressor. The plots illustrate the settings. The EQ curve is approximate and the static compressor curve excludes attack and release.

## Install

Choose one method. A personal installation takes precedence over a system shortcut with the same name.

| Method | Install | Remove |
| --- | --- | --- |
| Current user, after building | `make install` | `make uninstall` from the source directory |
| Debian 13 amd64, local package | `sudo apt install ./tascam-gtk-enhanced_0.1.0.beta1_amd64.deb` | `sudo apt remove tascam-gtk-enhanced` |

To produce the Debian package yourself, run `python3 -I -B packaging/debian.py` after building on Debian 13 amd64. The file appears in `build/`. To install a locally built package, run `sudo apt install ./tascam-gtk-enhanced_0.1.0~beta1_amd64.deb` from that directory. GitHub changes the tilde in the download name to a dot.

Look for **Tascam GTK Enhanced** in your applications menu. The shortcut includes Demo and Read-only actions on desktops that support them. The per-user executable is at `~/.local/share/tascam-gtk-enhanced/tascam-gtk-enhanced` by default. The Debian package installs `/usr/bin/tascam-gtk-enhanced`.

## Connect your interface

1. Close other hardware mixer editors. Check for `US16x08` in `cat /proc/asound/cards`. The launcher expects that ALSA ID and USB ID `0644:8047`.
2. Run `./tascam-gtk-enhanced --read-only` from the build directory to inspect levels without sending control edits. For a Debian package installation, omit `./`.
3. Lower your monitoring level. Start the regular launcher with no options. Edits, scene loading and resets can change the hardware immediately. Use only trusted XML scenes saved for this mixer. Save your current scene before loading another.
4. Choose **View → Scale and language…** to save preferences for the next launch. Command-line options override the saved choices for one run. Try 100% or 125% on Full HD and 150% (default) or 200% on 4K. On smaller screens the mixer scrolls.

Before the first editable launch each day, the launcher uses `alsactl store US16x08` to save a private snapshot in `${XDG_STATE_HOME:-$HOME/.local/state}/tascam-gtk-enhanced/`. If the snapshot fails, the launcher stops. Check the alsa-utils installation and device access. A snapshot is an ALSA state file, separate from XML mixer scenes. Snapshots stay on disk until you remove them. There is no automatic restore. Use the launcher for all modes.

## Beta status

The earlier 150% prototype was tested on a physical US-16x08. This public beta was built on Debian 13 amd64 and checked with a virtual X11 display. We tested the offline UI, both languages, four scales, local installation and simulated backup handling. A hardware test of this specific beta is still pending. OSC is disabled. Other interfaces and distributions are untested.

Run `make test` as a regular user for the offline checks. When reporting an issue, include distribution, desktop, kernel version, launch mode, scale and steps to reproduce it. Please redact paths and personal data from screenshots.

[MIT license](LICENSE) · [Credits and notices](NOTICE.md) · Independent community project, unaffiliated with TASCAM or TEAC.
