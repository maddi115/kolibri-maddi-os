# Resizing the window freezes it

**Now:** ↪️ Way around it  
**How hard:** 🟡 Medium

## What you see

The window stops when you resize it.

## Why

A resize waits for the wallpaper. If no wallpaper was ever drawn, it waits forever. It only froze our small test system.

## Solution

The normal desktop always draws one, so there is nothing to do.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](04-window-title-missing.md)
