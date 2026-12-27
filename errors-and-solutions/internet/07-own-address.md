# KolibriOS can't visit its own network address

**Now:** ↪️ Way around it  
**How hard:** 🟢 Easy

## What you see

Opening its own address, like `192.168.1.5:8080`, never loads.

## Why

The request goes out the network card, and nobody out there answers it.

## Solution

Use `localhost:8080` or `127.0.0.1:8080`.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](08-accept-gives-garbage.md)
