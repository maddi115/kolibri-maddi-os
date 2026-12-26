#!/bin/bash
# The desktop icon runs this: opens the KOLIBRI stick and starts maddis-os.
say(){ notify-send maddis-os "$1" 2>/dev/null; echo "$1"; }
pgrep -f 'qemu-system-i386 -name maddis-os' >/dev/null && { say "maddis-os is already open."; exit; }
DEV=/dev/disk/by-label/KOLIBRI
[ -e "$DEV" ] || { say "Plug in the KOLIBRI stick first."; exit 1; }
AT(){ findmnt -nro TARGET "$(readlink -f "$DEV")" | head -1; }
[ -n "$(AT)" ] || udisksctl mount -b "$(readlink -f "$DEV")" >/dev/null
exec bash "$(AT)/start.sh"
