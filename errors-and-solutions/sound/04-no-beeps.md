# I typed beep and heard nothing

**Now:** ↪️ Way around it  
**How hard:** 🟡 Medium

## What you see

`beep` finishes, but the monitor is silent, or it says something did not work.

## Why

There are many small steps between the program and the monitor, and any of them can fail.

## Solution

Turn the monitor up first, and check it is not muted. Then look at `apps/sound.txt` on the stick. The last lines say how far it got:

- `place` and `later` are the same: the card is not reading our sound.
- `there` starts with 0: the sound part does not see the monitor.
- Both look fine: the sound leaves the card, but the monitor does not take it.

If the screen goes black, hold the power button. The settings are gone when the power is off.

---
[Table of contents](README.md) | [All errors](../README.md)
