# I thought maddis-os was the whole system

**Now:** ✅ Fixed  
**How hard:** 🟢 Easy

## What you see

NetSurf can search the web, but the chat in maddis-os says offline.

## Why

maddis-os is an app. KolibriOS is the operating system under it. NetSurf and the games are other apps.

```
Your PC
  KolibriOS        the operating system
    maddis-os      our app
    NetSurf        another app
    games          more apps
```

Apps share the screen, the keyboard, the stick and the internet. They do not share the secure part (`https`). NetSurf had its own, maddis-os did not.

## Solution

Two things in v8:

1. maddis-os has its own secure part now.
2. The PC opens straight into maddis-os, full screen, so it feels like one thing. **F11** shows the KolibriOS desktop.

NetSurf is in the maddis-os menu, for bigger sites.

---
[Table of contents](README.md) | [All errors](../README.md)
