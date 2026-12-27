# `status` said yes, but there was no internet

**Now:** ✅ Fixed  
**How hard:** 🟢 Easy

## What you see

`internet: yes, address 169.254.194.23`, and no page opens.

## Why

`status` took any address as a yes. Addresses that start with `169.254` are made up by KolibriOS when the router does not answer.

## Solution

`status` now says `no, the router didn't answer`.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](04-https-pages.md)
