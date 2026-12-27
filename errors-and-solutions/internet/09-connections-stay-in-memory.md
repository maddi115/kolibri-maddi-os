# The network stops after many visits

**Now:** ✅ Fixed  
**How hard:** 🔴 Hard

## What you see

After KolibriOS visited itself about 235 times, the network stopped.

## Why

A KolibriOS bug in `tcp_input.inc`. If KolibriOS hangs up first, the other side's goodbye is dropped, and the connection stays in memory.

## Solution

Let the other side hang up first. `speed` sends all its pages down one connection.

**To be fair:** 700 normal pages in a row were fine with and without this.

---
[Table of contents](README.md) | [All errors](../README.md)
