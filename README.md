# kolibri-maddi-os

A tiny web-ready shell in AssemblyScript, running on [KolibriOS](https://kolibrios.org) x86 assembly.

![the chat in maddis-os](docs/chat.png)

- **Web reader** that finds a page's search box and account links for you
- **Chat**: type `chat` and talk to an AI, right in the window (MiniMax or Claude, with your own key)
- **Split screen** and **full screen**
- **Tiny web server**: KolibriOS sends a web page from a 1.8 KB program, and you see each visitor
- **Startup song**, if you add one
- **The same app in a browser**: open `web/index.html`

Want to know how it all works? Read **[HOW-IT-WORKS.md](HOW-IT-WORKS.md)**.

## Install

You need Xubuntu and KolibriOS on a USB stick named `KOLIBRI`.

```bash
bash install.sh
bash xubuntu/open.sh
```

Add a key for the chat, once. It stays on your stick:

```bash
bash xubuntu/key.sh
```

With your own startup song (it only goes on your stick):

```bash
SONG="/path/to/your song.mp3" bash install.sh
```

## Keys

| Key | What it does |
|---|---|
| Up / Down, Enter | move, open |
| Left / Right | back, forward |
| F11 | full screen on or off |
| F2 | split the screen, or back to one |
| F3, or click | use the other side |
| Ctrl+L | type an address, or words to search |
| Ctrl+F | find on the page |
| Any letters | jump to a link |
| Ctrl+D | bookmark, or remove it |
| Ctrl+O | open the page in Firefox (nothing opens there by itself) |
| Tab | in the chat: switch between MiniMax and Claude |
| Ctrl+N | in the chat: start a new one |
| Ctrl+C / Ctrl+V | copy or cancel, paste (shared with Xubuntu) |
| Esc | menu |

In the command line, type `help`.

## Why AssemblyScript?

**You write the app once, and it runs in a browser and in KolibriOS.** It looks like TypeScript, so it feels like web code. It becomes wasm for browsers and an x86 program for KolibriOS.

It is faster than JavaScript, but plain C is still faster inside KolibriOS:

| Milliseconds, lower is better | Strip tags from 1 MB of text | Find primes up to 1 million |
|---|---|---|
| Browser style: JavaScript | 1.4 to 3.1 | 4.4 |
| Browser style: AssemblyScript (wasm) | **0.8** | **3.0** |
| KolibriOS style: AssemblyScript to x86 | 1.8 to 2.0 | 4.5 |
| KolibriOS style: plain C | **1.1** | **3.0** |

**Limits of this test:** it ran on a Linux server (2.3 GHz Xeon, Node 22), not in KolibriOS. They are two small jobs, not the whole app. The KolibriOS style builds are made small, not as fast as possible. You won't feel the difference on a normal page, because the internet is much slower than all of these.

Run it yourself: `bash bench/run.sh`

## Safety

- After you type `serve`, other devices on your Wi-Fi may be able to open that one page on port 8080. `stop` turns it off.
- The Xubuntu helper only listens to this PC, refuses private addresses, and never sees your passwords.
- KolibriOS is GPL and isn't included here. Songs aren't either.
