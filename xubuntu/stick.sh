#!/bin/bash
# Lets your PC start straight from the KOLIBRI stick, without Xubuntu. It only adds files to the stick and erases nothing.
# The QEMU window keeps working like before. Safe to run again.
USB="${1:-/run/media/$USER/KOLIBRI}"; DIR="$(cd "$(dirname "$0")/.." && pwd)"; RAW="$USB/kolibri.raw"; P="$RAW@@1M"
stop(){ echo "STOP: $1"; exit 1; }
[ -f "$RAW" ] || stop "can't find the KOLIBRI stick. Plug it in and open it first."
[ -f "$USB/apps/maddis" ] || stop "run install.sh first."
FS=$(findmnt -nro FSTYPE -T "$USB"); case "$FS" in vfat|msdos) ;; *) [ -n "$SYSROOT$TESTING" ] || stop "the stick is formatted as $FS. PCs can only start from FAT32.";; esac
command -v mcopy >/dev/null || sudo apt install -y mtools || stop "couldn't install mtools"
export MTOOLS_SKIP_CHECK=1; T=$(mktemp -d) && mkdir -p "$T/EFI/BOOT" "$T/EFI/KOLIBRIOS" || stop "your PC has no free space left"

# 1. Take the start-up files out of kolibri.raw, into a folder on this PC
for F in BOOT/BOOTX64.EFI KOLIBRIOS/KOLIBRI.KRN KOLIBRIOS/KOLIBRI.INI; do mcopy -n -i "$P" "::EFI/$F" "$T/EFI/$F" || stop "this KolibriOS has no $F, so it can't start a PC this way"; done
mcopy -n -i "$P" ::KOLIBRI.IMG "$T/k.img" && mcopy -n -i "$T/k.img" ::SETTINGS/AUTORUN.DAT "$T/a" && mcopy -n -i "$T/k.img" ::SETTINGS/ICON.INI "$T/i" || stop "couldn't read KolibriOS"
mdir -i "$T/k.img" ::DRIVERS | grep -qi '^xhci' || stop "this KolibriOS has no USB 3 driver, so your keyboard wouldn't work. Get a newer KolibriOS first."

# 2. In this copy, maddis-os is opened by the small starter program, which waits for the stick
sed -i 's#^/hd1/1/maddis\([^\r]*\)#/SYS/STARTER             ""   0\t\# maddis-os#' "$T/a"; sed -i 's#/hd1/1/maddis#/SYS/STARTER#' "$T/i"
grep -q '^/SYS/STARTER' "$T/a" || stop "maddis-os isn't in the KolibriOS startup list. Run install.sh first."
mcopy -o -i "$T/k.img" "$T/a" ::SETTINGS/AUTORUN.DAT && mcopy -o -i "$T/k.img" "$T/i" ::SETTINGS/ICON.INI && mcopy -o -i "$T/k.img" "$DIR/bin/starter" ::STARTER \
  && mcopy -n -i "$T/k.img" ::STARTER "$T/check" && cmp -s "$DIR/bin/starter" "$T/check" || stop "no room inside KolibriOS for the starter. Nothing on the stick was changed."
# A network driver that also works on the newer Realtek 8168g and 8168h, see kernel/rtl8168h.patch. DRIVER=old keeps the old one.
if [ "$DRIVER" != old ]; then
  mcopy -o -i "$T/k.img" "$DIR/kernel/RTL8169.SYS" ::DRIVERS/RTL8169.SYS && mcopy -n -i "$T/k.img" ::DRIVERS/RTL8169.SYS "$T/check3" && cmp -s "$DIR/kernel/RTL8169.SYS" "$T/check3" || stop "no room inside KolibriOS for the network driver. Nothing on the stick was changed."
fi
# The newest USB drivers, with a stick driver that resets the stick and tries again after a hiccup, see kernel/usbstor.patch.
# They need our kernel. DRIVER=old or KERNEL=old keeps the ones from kolibri.raw.
if [ "$DRIVER" != old ] && [ "$KERNEL" != old ]; then
  for F in USBSTOR XHCI USBHID; do
    for G in "" 3D/FREE3D04 3D/VIEW3DS 3D/GEARS DEMOS/UNVWATER DEMOS/FIREWORK; do   # if it's full, an old demo makes room
      [ -z "$G" ] || mdel -i "$T/k.img" "::$G" 2>/dev/null; rm -f "$T/check4"
      mcopy -o -i "$T/k.img" "$DIR/kernel/$F.SYS" "::DRIVERS/$F.SYS" 2>/dev/null && mcopy -n -i "$T/k.img" "::DRIVERS/$F.SYS" "$T/check4" 2>/dev/null && cmp -s "$DIR/kernel/$F.SYS" "$T/check4" && continue 2
    done; stop "no room inside KolibriOS for the USB drivers. Nothing on the stick was changed."
  done; echo "ok   newest USB drivers"
fi
# A spare copy of maddis-os goes inside KolibriOS too, so it opens even if the stick won't. Old demos make room if needed.
room(){ mcopy -o -i "$T/k.img" "$DIR/bin/maddis.packed" ::MADDIS 2>/dev/null && mcopy -n -i "$T/k.img" ::MADDIS "$T/check2" 2>/dev/null && cmp -s "$DIR/bin/maddis.packed" "$T/check2"; }
gone=""; for F in "" 3D/FREE3D04 3D/VIEW3DS 3D/HOUSE.3DS 3D/CROWNSCR 3D/3DWAV 3D/GEARS 3D/RAY DEMOS/UNVWATER DEMOS/FIREWORK DEMOS/TINYFRAC DEMOS/BUDHBROT DEMOS/MOVBACK DEMOS/TRANTEST DEMOS/PLASMA DEMOS/WEB DEMOS/TUBE GAMES/RFORCES GAMES/KOSILKA GAMES/SW GAMES/LINES GAMES/TANKS; do
  rm -f "$T/check2"; [ -z "$F" ] || { mdel -i "$T/k.img" "::$F" 2>/dev/null && gone="$gone $F"; }
  room && { spare=1; break; }; mdel -i "$T/k.img" ::MADDIS 2>/dev/null
done
[ -n "$spare" ] || stop "no room inside KolibriOS for maddis-os. Nothing on the stick was changed."
[ -z "$gone" ] || echo "Left these demos out of the stick version to make room:$gone"
mv "$T/k.img" "$T/EFI/KOLIBRIOS/KOLIBRI.IMG"

# KolibriOS with our fixes, see kernel/ryzen.patch. KERNEL=old uses the one from kolibri.raw.
[ "$KERNEL" = old ] || cp "$DIR/kernel/KOLIBRI.KRN" "$T/EFI/KOLIBRIOS/"
# This file makes KolibriOS use the clock inside the CPU. Newer PCs freeze at "/sys" without it. Each line is 16 bytes:
# where a part is, what it is, and its signal line. The one line here is the network chip on an ASRock A320 (line 35).
# KolibriOS skips a line if that part isn't there. The FF bytes mean the end. NET=off leaves the network line out.
{ [ "$NET" = off ] || printf '\000\006\000\000\354\020\150\201\043\000\000\000\000\000\000\000'; printf '\377%.0s' $(seq 16); } > "$T/EFI/KOLIBRIOS/DEVICES.DAT"

# 3. Put the folder on the stick, and check every file
if [ -f "$USB/EFI/BOOT/BOOTX64.EFI" ] && [ ! -d "$USB/EFI/KOLIBRIOS" ]; then stop "another system already starts from this stick. I won't touch it."; fi
[ "$(df --output=avail -k "$USB" | tail -1)" -gt 8000 ] || stop "the stick is almost full"
mkdir -p "$USB/EFI/BOOT" "$USB/EFI/KOLIBRIOS" && cp "$T/EFI/BOOT/"* "$USB/EFI/BOOT/" && cp "$T/EFI/KOLIBRIOS/"* "$USB/EFI/KOLIBRIOS/" && sync || stop "couldn't copy to the stick"
(cd "$T/EFI" && find . -type f) | while read -r F; do cmp -s "$T/EFI/$F" "$USB/EFI/$F" || { echo "STOP: $F didn't copy right. Run this again."; exit 1; }; done || exit 1
echo "READY: your PC can try to start from this stick. Nothing was erased."

# 4. Look at this PC for things that would get in the way. Only looks.
echo; echo "Your PC:"; SYS="${SYSROOT:-/sys}"
[ -d "$SYS/firmware/efi" ] && echo "  ok   starts with UEFI" || echo "  FIX  it starts the old way (BIOS). Turn on UEFI in the BIOS."
S=$(cat "$SYS"/firmware/efi/efivars/SecureBoot-* 2>/dev/null | tail -c1 | od -An -tu1 | tr -d ' ')
[ "$S" = 1 ] && echo "  FIX  Secure Boot is on. Turn it off in the BIOS." || echo "  ok   Secure Boot is off"
high=""; for D in "$SYS"/bus/pci/devices/*; do C=$(cat "$D/class" 2>/dev/null); case "$C" in 0x0c0330|0x0300*) while read -r a b f; do [ $((a)) -gt 4294967295 ] && high=1; done < "$D/resource";; esac; done
[ -n "$high" ] && echo "  FIX  Above 4G Decoding is probably on. KolibriOS can't use the USB ports or screen like that. Turn it off in the BIOS." || echo "  ok   USB and screen addresses are low enough"
case "$(cat "$SYS/class/dmi/id/board_vendor" 2>/dev/null)" in *[Aa][Ss][Rr]ock*) K=F11;; *[Gg]iga*) K=F12;; *[Mm]icro-[Ss]tar*|*MSI*) K=F11;; *ASUS*) K=F8;; *) K="F8, F11 or F12";; esac
echo; echo "To start it: restart, tap $K, and pick the USB stick (the one that says UEFI)."
echo "To come back: type restart in maddis-os, and take the stick out."
