# Errors and solutions

Every problem we hit, why it happened, and what fixed it.

- ✅ Fixed
- 🧪 Fixed in tests, but not proven on the real PC
- ↪️ Way around it: the cause is still there
- ❌ Not fixed yet

## Table of contents

### [What is what](what-is-what/README.md)

| Problem | Now |
|---|---|
| [I thought maddis-os was the whole system](what-is-what/01-is-maddis-os-the-whole-system.md) | ✅ Fixed |

### [Starting the PC from the USB stick](start-from-usb/README.md)

| Problem | Now |
|---|---|
| [The stick isn't in the boot menu](start-from-usb/01-stick-not-in-boot-menu.md) | ✅ Fixed |
| [Secure Boot is on](start-from-usb/02-secure-boot.md) | ✅ Fixed |
| [It freezes at "Initialize system directory /sys"](start-from-usb/03-freeze-at-sys.md) | ✅ Fixed |
| ["Page fault" while it opens the stick](start-from-usb/04-page-fault-opening-the-stick.md) | ✅ Fixed |
| ["Can't read the stick"](start-from-usb/05-cant-read-the-stick.md) | ↪️ Way around it |
| [No keyboard, mouse or stick (XHCI BAR above 4G)](start-from-usb/06-usb3-address-above-4g.md) | ↪️ Way around it |
| [The loader stops with a list of screen sizes](start-from-usb/07-screen-size-not-offered.md) | ↪️ Way around it |
| [How to see the error text](start-from-usb/08-see-the-error-text.md) | ✅ Fixed |

### [Internet when started from the stick](internet/README.md)

| Problem | Now |
|---|---|
| [No internet: the network chip could not be heard](internet/01-no-internet-on-the-real-pc.md) | ✅ Fixed |
| [No internet: the router never answers](internet/02-router-never-answers.md) | ✅ Fixed |
| [`status` said yes, but there was no internet](internet/03-status-said-yes.md) | ✅ Fixed |
| [Google, Hacker News and the chat won't open from the stick](internet/04-https-pages.md) | ✅ Fixed |
| ["That site can't prove who it is"](internet/05-site-cant-prove-who-it-is.md) | ↪️ Way around it |
| [Some secure sites fail, others work](internet/06-older-sites-refused.md) | ✅ Fixed |
| [KolibriOS can't visit its own network address](internet/07-own-address.md) | ↪️ Way around it |
| [The web server sees visitors that aren't there](internet/08-accept-gives-garbage.md) | ✅ Fixed |
| [The network stops after many visits](internet/09-connections-stay-in-memory.md) | ✅ Fixed |

### [Sound when started from the stick](sound/README.md)

| Problem | Now |
|---|---|
| [The startup song doesn't play from the stick](sound/01-song-does-not-play.md) | ❌ Not fixed yet |

### [Other KolibriOS surprises](kolibrios/README.md)

| Problem | Now |
|---|---|
| [maddis-os closes when a site refuses the connection](kolibrios/01-refused-connection-crash.md) | ✅ Fixed |
| [Ctrl+Shift changes the keyboard to Russian](kolibrios/02-keyboard-turns-russian.md) | ✅ Fixed |
| [Resizing the window freezes it](kolibrios/03-resize-waits-forever.md) | ↪️ Way around it |
| [The window title goes missing](kolibrios/04-window-title-missing.md) | ✅ Fixed |
| [Split screen is wider than the screen](kolibrios/05-split-screen-too-wide.md) | ✅ Fixed |
| [A speed test says 0 or 10 ms](kolibrios/06-clock-is-slow.md) | ✅ Fixed |

### [Installing from Xubuntu](setup/README.md)

| Problem | Now |
|---|---|
| ["can't find KolibriOS" or "can't find the KOLIBRI stick"](setup/01-cant-find-kolibri.md) | ✅ Fixed |
| ["Failed to open directory KOLIBRI: Permission denied"](setup/02-permission-denied-popup.md) | ✅ Fixed |
| ["no room inside KolibriOS"](setup/03-no-room-inside-kolibrios.md) | ✅ Fixed |
| [`update` says "no update found"](setup/04-update-says-nothing-found.md) | ✅ Fixed |
| [Reading the stick fails with error 11 (QEMU only)](setup/05-qemu-stick-error-11.md) | ↪️ Way around it |

## Adding a new one

Copy any page, change the text, and add a line to the table in that folder and in this one.
