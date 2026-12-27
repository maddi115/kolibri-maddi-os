# Some secure sites fail, others work

**Now:** ✅ Fixed  
**How hard:** 🟡 Medium

## What you see

Sites with an RSA certificate and the older TLS 1.2 said `Can't connect`.

## Why

The library offers a newer signature style, and then refuses it when an older site picks it.

## Solution

`connector/tls.patch` accepts what we offered, and `tls.c` asks for the older style first. The signature is still checked.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](07-own-address.md)
