# The window title goes missing

**Now:** ✅ Fixed  
**How hard:** 🟢 Easy

## What you see

The title bar is empty.

## Why

If a program starts without a window frame, KolibriOS throws its title away.

## Solution

`host.c` sets the title again when it draws the window.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](05-split-screen-too-wide.md)
