# `update` says "no update found"

**Now:** ✅ Fixed  
**How hard:** 🟢 Easy

## What you see

It stopped working when the program grew.

## Why

The download space in `host.c` was only 64 KB.

## Solution

It is 400 KB now (`file_`). If the program ever gets bigger than that, this will come back.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](05-qemu-stick-error-11.md)
