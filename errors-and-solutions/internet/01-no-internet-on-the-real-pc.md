# No internet: the network chip could not be heard

**Now:** ✅ Fixed  
**How hard:** 🔴 Hard

## What you see

The Debug Board says `Attach Interrupt 255` and `RTL8169: Could not attach int handler!`.

## Why

The network chip taps KolibriOS on the shoulder through a signal line. On this PC the chip says its line is `255`, which means none. The real one is only in the board's own tables, and the board needs one setting changed before it works. KolibriOS reads neither.

## Solution

1. The line is written in `DEVICES.DAT`. On an ASRock A320 it is **35**.
2. The patched kernel changes the setting (`kernel/ryzen.patch`).

**Proof:** on the real PC the Debug Board then said `Attach Interrupt 35`, and right after it `RTL8169: Link change detected`. That line is only printed when the signal arrives.

This was only the first half. See the next page.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](02-router-never-answers.md)
