# "Page fault" while it opens the stick

**Now:** ✅ Fixed  
**How hard:** 🔴 Hard

## What you see

The desktop comes up, but the small window keeps saying `Looking for the USB stick...`. The debug text has `Page fault` and `EIP : 8002B7A2`.

## Why

KolibriOS found the stick and set memory aside for reading it. Something else then freed that memory, and the next read crashed.

We found one place in KolibriOS that can free memory twice: one program opens a shared library while another closes it. We haven't proven it's the one that hit us.

## Solution

Both are in `kernel/ryzen.patch`:

1. That place now counts the new user first, so it can't be freed twice.
2. The kernel refuses to free the memory of a disk that's in use. If that happens, the Debug Board says `KEPT disk memory`.

**Proof:** freeing that memory early on purpose gave the same crash as the real PC, and the patched kernel survived it. After the patch, the real PC opened the stick, and `status` said `started from: the USB stick`.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](05-cant-read-the-stick.md)
