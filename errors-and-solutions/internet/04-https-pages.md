# Google, Hacker News and the chat won't open from the stick

**Now:** ✅ Fixed  
**How hard:** 🔴 Hard

## What you see

Pages that start with `https://` do not open, and the chat says offline.

## Why

KolibriOS gives an app a plain connection. Each app has to add the secure part itself. In the Xubuntu window, Xubuntu did that for maddis-os. From the stick there is no Xubuntu.

## Solution

Since v8, maddis-os has its own secure part. It is Mbed TLS, the same one that comes with KolibriOS.

1. `connector/tls.c` connects it to KolibriOS.
2. `connector/web.h` opens pages and talks to the AI.
3. `cacert.pem` on the stick is the list of who to trust. A site that is not on it, or uses another name, or is out of date, gets refused.

**Proof:** Hacker News, a web search and a MiniMax chat, all from the stick on the real PC.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](05-site-cant-prove-who-it-is.md)
