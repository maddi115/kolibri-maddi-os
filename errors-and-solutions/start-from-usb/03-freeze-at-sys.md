# It freezes at "Initialize system directory /sys"

**Now:** ✅ Fixed  
**How hard:** 🔴 Hard

## What you see

White text on black, and nothing moves. With debug text on, the last line is `AHCI: no usable IRQ (line = 255)`.

## Why

KolibriOS counts time with an old-style clock chip. On a newer PC those ticks may never arrive. The SATA part is just the first one that has to wait, so its wait never ends.

## Solution

A file called `DEVICES.DAT` in `EFI/KOLIBRIOS` on the stick. With it there, KolibriOS uses the clock inside the CPU. Even an "empty" one works: 16 bytes of `FF`. `stick.sh` makes it for you.

**What did not help:** turning off "SATA Port Enable" in the BIOS. It turns off the ports, not the chip. You can turn it back on.

**Proof:** a test PC with no old clock froze at the same spot, and started with the file. Then the real PC got past it too.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](04-page-fault-opening-the-stick.md)
