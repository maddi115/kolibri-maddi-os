#!/bin/bash
# Puts maddis-os on the KOLIBRI USB stick. Deletes nothing of yours. Safe to run again.
USB="${1:-/run/media/$USER/KOLIBRI}"; DIR="$(cd "$(dirname "$0")" && pwd)"; RAW="$USB/kolibri.raw"
stop(){ echo "STOP: $1"; exit 1; }
[ -f "$RAW" ] || stop "can't find KolibriOS at $USB. Plug in the stick and open it first."
need=""; command -v mcopy >/dev/null || need="$need mtools"; command -v xclip >/dev/null || need="$need xclip"; command -v qemu-system-i386 >/dev/null || need="$need qemu-system-x86"
for p in mpv ffplay mpg123 cvlc gst-play-1.0 none; do command -v $p >/dev/null && break; done; [ $p != none ] || need="$need mpg123"   # plays the startup song
[ -z "$need" ] || sudo apt install -y $need || stop "couldn't install$need"
for E in "$DIR/errors-and-solutions" "$USB/errors-and-solutions"; do   # old numbers of pages that moved
  for O in start-from-usb/08-see-the-error-text sound/02-no-beeps internet/{02-https-pages,03-own-address,04-accept-gives-garbage,05-connections-stay-in-memory,05-own-address,06-accept-gives-garbage,07-connections-stay-in-memory} kolibrios/{01-keyboard-turns-russian,02-resize-waits-forever,03-window-title-missing,04-split-screen-too-wide,05-clock-is-slow}; do rm -f "$E/$O.md"; done; done
mkdir -p "$USB/apps" && cp "$DIR/bin/maddis" "$DIR/bin/hello" "$DIR/bin/sound" "$DIR/bin/monsound.sys" "$DIR/connector/cacert.pem" "$USB/apps/" && cp "$DIR/xubuntu/start.sh" "$DIR/xubuntu/serve.py" "$USB/" && cp -r "$DIR/errors-and-solutions" "$USB/" || stop "couldn't copy to the stick"
# The startup song: SONG="/path/to/song.mp3" bash install.sh. It only goes on your stick, never on GitHub.
if [ -n "$SONG" ]; then [ -f "$SONG" ] && cp "$SONG" "$USB/song.mp3" && echo "Startup song: $(basename "$SONG")" || echo "Couldn't find that song, so I left it out."; fi
# From the stick there is nothing that understands mp3, so make a plain copy of the song too. It is about 11 MB a minute.
if [ -f "$USB/song.mp3" ] && [ "$USB/song.mp3" -nt "$USB/song.pcm" ]; then
  command -v ffmpeg >/dev/null || command -v mpg123 >/dev/null || sudo apt install -y mpg123
  T=$(mktemp); if command -v ffmpeg >/dev/null; then ffmpeg -v error -y -i "$USB/song.mp3" -f s16le -ac 2 -ar 48000 "$T" </dev/null; else mpg123 -q -s -r 48000 --stereo -e s16 "$USB/song.mp3" > "$T"; fi
  if [ ! -s "$T" ]; then echo "Couldn't turn the song into a plain copy, so it won't play from the stick yet"
  elif [ $(($(stat -c %s "$T")/1024+20000)) -gt "$(df --output=avail -k "$USB" | tail -1)" ]; then echo "The stick is too full for the plain copy of the song"
  else cp "$T" "$USB/song.pcm" && cmp -s "$T" "$USB/song.pcm" && echo "Song for the stick: ready" || { rm -f "$USB/song.pcm"; echo "Couldn't copy the song to the stick"; }; fi; rm -f "$T"
fi
# KolibriOS keeps its settings in a small file inside kolibri.raw. Add maddis-os to startup and the desktop, once.
export MTOOLS_SKIP_CHECK=1
T=$(mktemp -d); P="$RAW@@1M"
mcopy -n -i "$P" ::KOLIBRI.IMG "$T/k.img" && mcopy -n -i "$T/k.img" ::SETTINGS/AUTORUN.DAT "$T/a" && mcopy -n -i "$T/k.img" ::SETTINGS/ICON.INI "$T/i" || stop "couldn't read the KolibriOS settings. The app itself is on the stick."
if ! grep -q '/hd1/1/maddis' "$T/a" || ! grep -q '/hd1/1/maddis' "$T/i"; then
  pgrep -f 'qemu-system-i386.*kolibri.raw' >/dev/null && stop "close the KolibriOS window, then run this again."
  [ -f "$USB/kolibri-original.img" ] || cp "$T/k.img" "$USB/kolibri-original.img" || stop "couldn't make a backup"
  python3 - "$T/a" "$T/i" <<'PY' || stop "couldn't edit the settings"
import re, sys
def add(path, text):
    d = open(path, 'rb').read(); nl = b'\r\n' if b'\r\n' in d else b'\n'
    if b'/hd1/1/maddis' in d: return
    if not d.endswith(b'\n'): d += nl
    open(path, 'wb').write(d + text.encode().replace(b'\n', nl))
add(sys.argv[1], '/hd1/1/maddis           ""   0\t# maddis-os\n')
n = max([int(x) for x in re.findall(rb'^\[(\d+)\]', open(sys.argv[2], 'rb').read(), re.M)] or [0]) + 1
add(sys.argv[2], f'[{n:02d}]\nname=MADDIS-OS\npath=/hd1/1/maddis\nparam=\nico=1\nx=272\ny=0\n')
PY
  mcopy -o -i "$T/k.img" "$T/a" ::SETTINGS/AUTORUN.DAT && mcopy -o -i "$T/k.img" "$T/i" ::SETTINGS/ICON.INI \
    && mcopy -n -i "$T/k.img" ::SETTINGS/AUTORUN.DAT "$T/check" && cmp -s "$T/a" "$T/check" || stop "no room in the KolibriOS settings. Nothing in KolibriOS was changed."
  if ! mcopy -o -i "$P" "$T/k.img" ::KOLIBRI.IMG; then mcopy -o -i "$P" "$USB/kolibri-original.img" ::KOLIBRI.IMG; stop "couldn't save, so I put the original back."; fi
  mcopy -o -i "$P" "$T/k.img" ::EFI/KOLIBRIOS/KOLIBRI.IMG 2>/dev/null
fi

# The icon on your Xubuntu desktop and in the menu
D="$(xdg-user-dir DESKTOP 2>/dev/null)"; [ -d "$D" ] || D="$HOME/Desktop"
mkdir -p "$D" "$HOME/.local/share/applications"
for F in "$D/maddis-os.desktop" "$HOME/.local/share/applications/maddis-os.desktop"; do
  printf '[Desktop Entry]\nType=Application\nName=maddis-os\nComment=Open maddis-os in a window\nExec=bash "%s/xubuntu/open.sh"\nIcon=utilities-terminal\nTerminal=false\nCategories=System;\n' "$DIR" > "$F"; chmod +x "$F"
done
gio set -t string "$D/maddis-os.desktop" metadata::xfce-exe-checksum "$(sha256sum "$D/maddis-os.desktop" | cut -d' ' -f1)" 2>/dev/null
sync; cmp -s "$DIR/bin/maddis" "$USB/apps/maddis" && echo "READY: maddis-os v9.3, 2026-12-26"
[ -d "$USB/EFI/KOLIBRIOS" ] || echo "To start your PC from the stick: bash $DIR/xubuntu/stick.sh"
[ -f "$USB/keys.txt" ] || echo "For the chat: bash $DIR/xubuntu/key.sh   (once, to add your key)"
