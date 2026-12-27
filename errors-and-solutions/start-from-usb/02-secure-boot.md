# Secure Boot is on

**Now:** ✅ Fixed  
**How hard:** 🟢 Easy

## What you see

`stick.sh` says `FIX  Secure Boot is on`.

## Why

Secure Boot only starts systems it has a signature for. KolibriOS has none.

## Solution

1. Restart and tap **F2** for the BIOS.
2. Open **Security**, then **Secure Boot**, and turn it off.
3. Press **F10** to save.

`stick.sh` should then say `ok   Secure Boot is off`.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](03-freeze-at-sys.md)
