# "Can't read the stick"

**Now:** ↪️ Way around it  
**How hard:** 🟡 Medium

## What you see

After 90 seconds the small window gives up.

## Why

The stick crashed while opening, or KolibriOS has no driver for that USB port. Unplugging it and plugging it back in did not help us.

## Solution

Since v7.1, KolibriOS keeps a small copy of maddis-os in memory. If the stick won't open in 25 seconds, that copy opens instead.

`status` then says `started from: memory`. Settings and bookmarks only last until you turn the PC off.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](06-usb3-address-above-4g.md)
