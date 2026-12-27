# The loader stops with a list of screen sizes

**Now:** ↪️ Way around it  
**How hard:** 🟢 Easy

## What you see

A list of sizes, and no KolibriOS.

## Why

The graphics card doesn't offer the exact size KolibriOS asks for, 1024 x 768. This did not happen on our PC.

## Solution

Pick a size from the list, and put it in `EFI/KOLIBRIOS/KOLIBRI.INI` on the stick, on the `resolution=` line.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](08-stick-stops-answering.md)
