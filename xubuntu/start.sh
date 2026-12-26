#!/bin/bash
cd "$(dirname "$0")"
python3 serve.py & HELPER=$!          # web pages, update, copy and paste, ask. Stops when the window closes.
trap 'kill $HELPER 2>/dev/null' EXIT
qemu-system-i386 -name maddis-os -accel kvm -accel tcg -m 512 -drive file=kolibri.raw,format=raw,index=0 -drive file=fat:apps,format=raw,index=1 -snapshot -rtc base=localtime -nic user,model=rtl8139,hostfwd=tcp::8080-:80
