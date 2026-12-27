# The web server sees visitors that aren't there

**Now:** ✅ Fixed  
**How hard:** 🟡 Medium

## What you see

`accept` gives a strange number when nobody is waiting.

## Why

A KolibriOS bug in `socket.inc`. It writes its answer 8 bytes off, and one of the program's registers is damaged.

## Solution

`hello.c` protects that register, and checks if a real visitor's address arrived.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](09-connections-stay-in-memory.md)
