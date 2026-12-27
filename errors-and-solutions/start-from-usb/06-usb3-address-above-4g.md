# No keyboard, mouse or stick (XHCI BAR above 4G)

**Now:** ↪️ Way around it  
**How hard:** 🟢 Easy

## What you see

The debug text says `XHCI BAR above 4G, cannot serve this controller`.

## Why

KolibriOS is a 32-bit system, so it can only reach the first 4 GB. Some BIOS settings put the USB chip above that. This did not happen on our PC.

## Solution

Turn off **Above 4G Decoding** in the BIOS. `stick.sh` checks for it.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](07-screen-size-not-offered.md)
