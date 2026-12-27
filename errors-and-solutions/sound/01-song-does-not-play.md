# The startup song doesn't play from the stick

**Now:** ✅ Fixed  
**How hard:** 🔴 Hard

## What you see

maddis-os opens, but there is no song.

## Why

Three things were missing:

1. In the Xubuntu window, Xubuntu plays the song. From the stick there is no Xubuntu.
2. The sound comes out of the monitor, through the NVIDIA card. The KolibriOS sound driver does not know that card.
3. The card has to be told to send sound next to the picture. In Xubuntu, NVIDIA's own driver does that.

## Solution

Since v9, `server/sound.c` and a small driver, `monsound.sys`, do all three. Type `beep` to test it.

The settings for the card come from nouveau, the open source driver in Linux.

**Proof:** three beeps and the whole song, heard on the real monitor.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](02-first-beeps-silent.md)
