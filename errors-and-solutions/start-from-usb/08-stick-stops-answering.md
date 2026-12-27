# Reopening waits 25 seconds, then `sound needs the stick`

**Now:** ✅ Fixed  
**How hard:** 🔴 Hard

## What you see

You play `music`, press X, and click the icon. It says `Looking for the USB stick...` for 25 seconds, like the PC is starting all over. Then a weaker copy opens, with no chat history and no music.

## Why

**X closed the whole program.** Clicking the icon had to load it from the stick again. After a song that load failed, so it waited and then opened the small spare copy.

Why the load failed is not proven. The most likely reason is a damaged file list on the stick. Linux found that damage the same evening, in the program files. See [the stick locks itself](../setup/06-stick-locks-itself.md).

## Solution

What fixed it, in v9.2:

1. **X hides instead of closing.** `hide()` in `connector/host.c` minimizes the window (KolibriOS call 18.22). The program keeps running, so the chat stays.
2. **The icon shows it again.** `server/starter.c` looks for a running maddis-os first. If it finds one, it brings that window back and loads nothing.
3. **The whole program is in memory.** At the first start, `starter.c` makes a memory disk called `/tmp5/1` and copies the program, the sound part and the settings there. After `quit`, it opens from that copy.
4. **The song is kept in memory too**, once it has played to the end.

**Proof:** closed and reopened 10 times on the real PC, with the chat still there. On a test PC it also worked with the stick pulled out: back in less than a tenth of a second.

**Why it was hard:** it never went wrong on the test PC, the debug text showed no stick error, and closing it 5 times without music looked fine. An earlier fix, in v9.1, went after the stick driver. The real fix was to stop needing the stick.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](09-see-the-error-text.md)
