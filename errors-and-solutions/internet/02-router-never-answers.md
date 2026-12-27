# No internet: the router never answers

**Now:** ✅ Fixed  
**How hard:** 🔴 Hard

## What you see

`http://example.com` won't open. The Debug Board says `Link is up`, then `DHCP failed`, and an address that starts with `169.254`. KolibriOS makes that one up when nobody answers.

## Why

The chip (Realtek 8168h) has a gate for everything that comes in. It gets closed when the chip is shut down. Linux opens it at every start. The KolibriOS driver knows this chip's name, but never opens the gate. So it can ask the router, but never hears the answer.

It also switched the chip on before telling it where to put the data.

## Solution

`kernel/rtl8168h.patch` does what Linux does for this chip:

1. Leave the low power mode.
2. Set everything up.
3. Open the gate.
4. Only then switch the chip on.

**Proof:** on a pretend 8168h, the old driver sent fine and received nothing, with the same messages as the real PC. The new one received 73 of 73 answers. Then the real PC got its address from the router, `192.168.1.57`, and NetSurf opened an https page.

In the Debug Board, a good start looks like this: `packet sent`, then `packet received`.

`DRIVER=old bash xubuntu/stick.sh` puts the old driver back.

---
[Table of contents](README.md) | [All errors](../README.md) | [Next](03-status-said-yes.md)
