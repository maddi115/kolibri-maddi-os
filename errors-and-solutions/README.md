# Errors and solutions

Every problem we hit, why it happened, and what fixed it.

- ✅ Fixed
- 🧪 Fixed in tests, but not proven on the real PC
- ↪️ Way around it: the cause is still there
- ❌ Not fixed yet

**How hard** is how hard it was to find and solve: 🟢 Easy, 🟡 Medium, 🔴 Hard.

## Table of contents

### [What is what](what-is-what/README.md)

| Problem | How hard | Now |
|---|---|---|
| [I thought maddis-os was the whole system](what-is-what/01-is-maddis-os-the-whole-system.md) | 🟢 Easy | ✅ Fixed |

### [Starting the PC from the USB stick](start-from-usb/README.md)

| Problem | How hard | Now |
|---|---|---|
| [The stick isn't in the boot menu](start-from-usb/01-stick-not-in-boot-menu.md) | 🟢 Easy | ✅ Fixed |
| [Secure Boot is on](start-from-usb/02-secure-boot.md) | 🟢 Easy | ✅ Fixed |
| [It freezes at "Initialize system directory /sys"](start-from-usb/03-freeze-at-sys.md) | 🔴 Hard | ✅ Fixed |
| ["Page fault" while it opens the stick](start-from-usb/04-page-fault-opening-the-stick.md) | 🔴 Hard | ✅ Fixed |
| ["Can't read the stick"](start-from-usb/05-cant-read-the-stick.md) | 🟡 Medium | ↪️ Way around it |
| [No keyboard, mouse or stick (XHCI BAR above 4G)](start-from-usb/06-usb3-address-above-4g.md) | 🟢 Easy | ↪️ Way around it |
| [The loader stops with a list of screen sizes](start-from-usb/07-screen-size-not-offered.md) | 🟢 Easy | ↪️ Way around it |
| [Reopening waits 25 seconds, then `sound needs the stick`](start-from-usb/08-stick-stops-answering.md) | 🔴 Hard | ✅ Fixed |
| [How to see the error text](start-from-usb/09-see-the-error-text.md) | 🟢 Easy | ✅ Fixed |

### [Internet when started from the stick](internet/README.md)

| Problem | How hard | Now |
|---|---|---|
| [No internet: the network chip could not be heard](internet/01-no-internet-on-the-real-pc.md) | 🔴 Hard | ✅ Fixed |
| [No internet: the router never answers](internet/02-router-never-answers.md) | 🔴 Hard | ✅ Fixed |
| [`status` said yes, but there was no internet](internet/03-status-said-yes.md) | 🟢 Easy | ✅ Fixed |
| [Google, Hacker News and the chat won't open from the stick](internet/04-https-pages.md) | 🔴 Hard | ✅ Fixed |
| ["That site can't prove who it is"](internet/05-site-cant-prove-who-it-is.md) | 🟢 Easy | ↪️ Way around it |
| [Some secure sites fail, others work](internet/06-older-sites-refused.md) | 🟡 Medium | ✅ Fixed |
| [KolibriOS can't visit its own network address](internet/07-own-address.md) | 🟢 Easy | ↪️ Way around it |
| [The web server sees visitors that aren't there](internet/08-accept-gives-garbage.md) | 🟡 Medium | ✅ Fixed |
| [The network stops after many visits](internet/09-connections-stay-in-memory.md) | 🔴 Hard | ✅ Fixed |

### [Sound when started from the stick](sound/README.md)

| Problem | How hard | Now |
|---|---|---|
| [The startup song doesn't play from the stick](sound/01-song-does-not-play.md) | 🔴 Hard | ✅ Fixed |
| [The first beeps are silent, later ones are fine](sound/02-first-beeps-silent.md) | 🟢 Easy | ✅ Fixed |
| [Keys do nothing until you click](sound/03-song-takes-the-keyboard.md) | 🟢 Easy | ✅ Fixed |
| [I typed beep and heard nothing](sound/04-no-beeps.md) | 🟡 Medium | ↪️ Way around it |

### [Other KolibriOS surprises](kolibrios/README.md)

| Problem | How hard | Now |
|---|---|---|
| [maddis-os closes when a site refuses the connection](kolibrios/01-refused-connection-crash.md) | 🔴 Hard | ✅ Fixed |
| [Ctrl+Shift changes the keyboard to Russian](kolibrios/02-keyboard-turns-russian.md) | 🟢 Easy | ✅ Fixed |
| [Resizing the window freezes it](kolibrios/03-resize-waits-forever.md) | 🟡 Medium | ↪️ Way around it |
| [The window title goes missing](kolibrios/04-window-title-missing.md) | 🟢 Easy | ✅ Fixed |
| [Split screen is wider than the screen](kolibrios/05-split-screen-too-wide.md) | 🟢 Easy | ✅ Fixed |
| [A speed test says 0 or 10 ms](kolibrios/06-clock-is-slow.md) | 🟢 Easy | ✅ Fixed |

### [Installing from Xubuntu](setup/README.md)

| Problem | How hard | Now |
|---|---|---|
| ["can't find KolibriOS" or "can't find the KOLIBRI stick"](setup/01-cant-find-kolibri.md) | 🟢 Easy | ✅ Fixed |
| ["Failed to open directory KOLIBRI: Permission denied"](setup/02-permission-denied-popup.md) | 🟢 Easy | ✅ Fixed |
| ["no room inside KolibriOS"](setup/03-no-room-inside-kolibrios.md) | 🟡 Medium | ✅ Fixed |
| [`update` says "no update found"](setup/04-update-says-nothing-found.md) | 🟢 Easy | ✅ Fixed |
| [Reading the stick fails with error 11 (QEMU only)](setup/05-qemu-stick-error-11.md) | 🟡 Medium | ↪️ Way around it |
| ["Read-only file system": the file list on the stick is damaged](setup/06-stick-locks-itself.md) | 🔴 Hard | 🧪 Fixed in tests |

## Adding a new one

Copy any page, change the text, and add a line to the table in that folder and in this one.
