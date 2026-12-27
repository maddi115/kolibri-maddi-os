# How to see the error text

**Now:** ✅ Fixed  
**How hard:** 🟢 Easy

## What you see

It freezes and shows nothing useful.

## Why

KolibriOS hides its debug text unless you ask for it.

## Solution

**While it starts:** in `EFI/KOLIBRIOS/KOLIBRI.INI` on the stick, change `debug_print=0` to `debug_print=1`. Running `stick.sh` again turns it back off.

**On the desktop:** menu, **Development**, **Debug Board**. Every mouse move can add lines, so keep still before you take a photo.

---
[Table of contents](README.md) | [All errors](../README.md)
