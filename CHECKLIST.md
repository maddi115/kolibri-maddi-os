# Checklist

## v8.1 (this version)

- [x] F12 saves a screenshot, from any program
- [x] Search results: no long list of countries, and a gap between results
- [x] Links next to each other don't stick together
- [ ] Try F12 on the real PC

## v8

**What is what**
- [x] README: maddis-os is an app, KolibriOS is the operating system

**https from the stick**
- [x] Secure pages open, old style (TLS 1.2) and new (TLS 1.3)
- [x] A site that can't prove who it is gets refused
- [x] Hacker News and web search on the real PC

**Chat from the stick**
- [x] Works with a pretend MiniMax, and remembers the talk
- [x] The key only goes to its own AI, over https
- [x] A real answer on the real PC

**Feels like its own OS**
- [x] Opens full screen, F11 shows the desktop
- [x] NetSurf in the menu

**Fixed on the way**
- [x] KolibriOS crashed when a site refused the connection

## v7.2

**Internet from the stick**
- [x] The signal line works on the real PC (35)
- [x] A driver that opens the gate on the Realtek 8168h
- [x] `status` no longer says yes when the router didn't answer
- [x] The real PC got its address from the router

## v7.1

**First start on a real PC** (Ryzen 5 1400, ASRock A320)
- [x] Picture, mouse, keyboard and KolibriOS desktop
- [x] maddis-os opens and you can type in it
- [x] The freeze at "/sys": use the clock inside the CPU
- [x] The crash while opening the stick
- [x] If the stick won't open, maddis-os opens from memory
- [x] Every error and its solution written down
- [x] The real PC opens the stick, and saves on it

## v7

**Start the PC from the stick**
- [x] Works on a test PC with UEFI and only USB 3
- [x] `stick.sh` gets the stick ready and erases nothing
- [x] It checks the PC for problems first
- [x] maddis-os opens by itself and saves to the stick
- [x] `status` and `restart`
- [x] A real PC: it starts, see v7.1

**README**
- [x] The stick is the main way, QEMU is the second

## v6

**Chat**
- [x] `chat`, `ask ...` and the menu open it, in the same window
- [x] MiniMax first, Tab switches to Claude
- [x] Remembers until you close maddis-os
- [x] Keys stay on the stick
- [x] Real answers on the real PC (MiniMax)

**New look**
- [x] Top bar, thin lines, soft corners, calmer colors
- [x] Moving dots, answers type themselves out, code in its own box

## v5.2

**Full screen**
- [x] F11 turns it on and off, and pages re-fit
- [x] Split screen works in it
- [x] A setting to start in full screen

**Startup song**
- [x] Plays once at start, stops when the window closes
- [x] On or off in Settings, plus `music` and `music stop`
- [x] Never goes on GitHub
- [x] Hear it on the real PC

**Docs**
- [x] Short README, with the speed test
- [x] HOW-IT-WORKS.md

## v5.1

**Nothing opens outside**
- [x] Firefox only opens with Ctrl+O
- [x] Google: results show inside, from DuckDuckGo
- [x] Claude: a real chat that remembers
- [ ] Try them with the real internet and the real Claude

**Split screen**
- [x] F2 splits, F3 or a click switches sides
- [x] Each side can be a terminal, a web page or Claude

**See localhost inside**
- [x] Type `localhost:8080` and see the page
- [x] Each visit shows up in the terminal
- [x] `serve`, `speed` and `stop`
- [x] Open it in Firefox on the PC
- [ ] Open it on a phone

## v5
- [x] Smart search boxes, READY TO SEARCH
- [x] Accounts line
- [x] Address bar, find, bookmarks, history
- [x] Tiny web server and speed test
- [x] README and this checklist

## Next: no Xubuntu at all
- [x] Network card has a driver (Realtek 8168)
- [ ] The song from the stick (needs a sound driver for AMD 1022:1457)

## Later
- [ ] Serve the geofence project
- [ ] ChatGPT and other big sites inside (Firefox as a picture, VNC)
- [ ] Small tool-picking model
