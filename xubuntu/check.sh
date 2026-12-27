#!/bin/bash
# Looks for damage in the KOLIBRI stick's file list. It only looks, and changes nothing.
# To repair:  bash check.sh repair   (it copies the whole stick to your home folder first)
stop(){ echo "STOP: $1"; exit 1; }
D="${DEV:-$(readlink -f /dev/disk/by-label/KOLIBRI)}"; [ -b "$D" ] || [ -n "$DEV" ] || stop "can't find the KOLIBRI stick. Plug it in first."
command -v fsck.fat >/dev/null || sudo apt install -y dosfstools || stop "couldn't install dosfstools"
S=sudo; [ -n "$DEV" ] && S=""
where(){ findmnt -nro TARGET "$D" | head -1; }
shut(){ sync; [ -z "$(where)" ] || udisksctl unmount -b "$D" >/dev/null || stop "close anything that uses the stick, then try again"; }
open(){ [ -n "$DEV" ] || [ -n "$(where)" ] || udisksctl mount -b "$D" >/dev/null || stop "can't open the stick"; }
if [ "$1" = repair ]; then
  open; U="${FILES:-$(where)}"; B="$HOME/kolibri-stick-backup-$(date +%Y-%m-%d-%H%M%S)"
  mkdir -m 700 "$B" && cp -r "$U/." "$B/" || stop "couldn't copy everything, so I repaired nothing"
  echo "ok   a copy is in $B (it has your key in it, keep it private)"; shut; $S fsck.fat -a "$D"
fi
shut; $S fsck.fat -n "$D"; R=$?; open
[ $R = 0 ] && { echo "GOOD: no damage on the stick"; exit 0; }
echo "DAMAGED. To repair it: bash ~/kolibri-maddi-os/xubuntu/check.sh repair"; exit 1
