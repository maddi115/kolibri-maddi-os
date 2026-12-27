# Reading the stick fails with error 11 (QEMU only)

**Now:** ↪️ Way around it  
**How hard:** 🟡 Medium

## What you see

Only in tests with a pretend USB 3 stick.

## Why

QEMU can lose a reply when KolibriOS answers very fast.

## Solution

Our tests use a slightly slowed USB driver. The real stick gets the normal driver.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](06-stick-locks-itself.md)
