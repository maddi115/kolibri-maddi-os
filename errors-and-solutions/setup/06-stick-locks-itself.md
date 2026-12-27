# "Read-only file system" while installing

**Now:** ↪️ Way around it  
**How hard:** 🟡 Medium

## What you see

The first file copies, and then every file says `Read-only file system`.

## Why

The list of where each file's pieces are was damaged. Linux saw it while replacing a file, and locked the stick to protect it. `sudo dmesg` said `fat_free_clusters: deleting FAT entry beyond EOF`.

What damaged it is not known. It could be a PC that was turned off while writing, or a bug in how KolibriOS writes. A test stick stayed clean after songs, screenshots and sudden power-offs.

## Solution

1. Copy everything off the stick first.
2. Unmount it, and repair the list with `sudo fsck.fat -a`. No files were lost.
3. Install again.

Use `restart` in maddis-os instead of the power button.

If `dmesg` says `I/O error`, that is different. Then the stick itself may be dying.

---
[Table of contents](README.md) | [All errors](../README.md)
