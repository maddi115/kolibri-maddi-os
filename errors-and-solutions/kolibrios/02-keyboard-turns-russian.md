# Ctrl+Shift changes the keyboard to Russian

**Now:** ✅ Fixed  
**How hard:** 🟢 Easy

## What you see

You type English and get Russian letters.

## Why

Ctrl+Shift switches the language in KolibriOS.

## Solution

`host.c` reads which key was pressed, not which letter KolibriOS thinks it is. So maddis-os is always US English.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](03-resize-waits-forever.md)
