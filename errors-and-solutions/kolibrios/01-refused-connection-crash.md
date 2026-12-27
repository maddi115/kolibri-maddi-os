# maddis-os closes when a site refuses the connection

**Now:** ✅ Fixed  
**How hard:** 🔴 Hard

## What you see

maddis-os disappears. The debug text says `Page fault`, inside `tcp_connect`.

## Why

A KolibriOS bug. When the other side says no right away, KolibriOS throws the connection away while the app is still waiting on it. The part of KolibriOS that waits then looks at memory that is gone.

## Solution

In `kernel/ryzen.patch`. The app is told first, and the memory is freed when the app closes the connection. A page now just says `Can't connect`.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](02-keyboard-turns-russian.md)
