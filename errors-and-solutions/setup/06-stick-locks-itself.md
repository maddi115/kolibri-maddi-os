# "Read-only file system": the file list on the stick is damaged

**Now:** 🧪 Fixed in tests  
**How hard:** 🔴 Hard

## What you see

While installing, the first file copies, and then every file says `Read-only file system`. `sudo dmesg` says `fat_free_clusters: deleting FAT entry beyond EOF`.

## Why

A FAT32 stick keeps a list of where the pieces of each file are. Two copies of it. If the power goes off, or the PC freezes, while KolibriOS changes that list, it is left half done.

maddis-os made that more likely by writing too much: a sound report each time you played music, and all your settings and history from scratch after every change.

**How we know:** on a test PC that wrote nonstop, we cut the power 14 times. Several cuts left the same kind of damage, with the same message: `FATs differ but appear to be intact`. It is the best match for the real stick, but nobody saw the moment it happened there.

## Solution

**Repair:** in Xubuntu, `bash ~/kolibri-maddi-os/xubuntu/check.sh repair`. It copies the stick first. Without `repair` it only looks.

**So it does not come back**, since v9.3:

1. Settings and bookmarks always keep the same size, and are written over the old ones. The list does not change. See `over()` in `connector/host.c`.
2. Nothing new means nothing gets written.
3. The sound report stays in memory, unless something went wrong.
4. `restart` stops the sound and waits before it restarts.

**Proof:** 20 power cuts while writing the new way, and no damage at all.

Screenshots, `beep` and `update` still make new files. Do not turn the PC off during those.

If `dmesg` says `I/O error`, that is different. Then the stick itself may be dying.

---
[Table of contents](README.md) | [All errors](../README.md)
