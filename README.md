# kolibri-maddi-os

A tiny web-ready shell in AssemblyScript, running on [KolibriOS](https://kolibrios.org) x86 assembly.

![maddis-os running in KolibriOS](docs/maddis-os.png)

- **Menu** you pick from with the arrow keys or the mouse
- **Web reader** that finds a page's search box and account links for you
- **Split screen**: two sides, each one a terminal, a web page or a chat
- **Claude chat**: talk back and forth in the window, and it remembers (needs Claude Code on Xubuntu)
- **Search**: results show inside, from DuckDuckGo
- **Tiny web server**: KolibriOS sends a web page from a 1.8 KB program. See the page and its visitors side by side
- **Nothing opens Firefox** unless you press Ctrl+O

## Install (Xubuntu, with KolibriOS on a USB stick named KOLIBRI)

```bash
bash install.sh
bash xubuntu/open.sh
```

## Keys

| Key | What it does |
|---|---|
| Up / Down, Enter | move, open |
| Left / Right | back, forward |
| Any letters | jump to a link |
| Ctrl+L | type an address, or words to search |
| Ctrl+F | find on the page |
| Ctrl+D | bookmark, or remove it |
| Ctrl+O | open the page in Firefox |
| Ctrl+C / Ctrl+V | copy or cancel, paste (shared with Xubuntu) |
| F2 | split the screen, or back to one |
| F3, or click | use the other side |
| Ctrl+N | start a new Claude chat |
| Esc | menu |

## Folders

| Folder | What's inside |
|---|---|
| `app/` | maddis-os itself, in AssemblyScript. **Build on top of this.** |
| `connector/` | C: window, keyboard, mouse, clipboard and internet on KolibriOS |
| `server/` | the tiny web server test, the same thing for Linux, and `speed.py` |
| `web/` | the same app in a browser |
| `xubuntu/` | opens the window; `serve.py` does https, the clipboard and Claude |
| `bin/` | the finished KolibriOS programs |

`app.ts` → `app.wasm` → `wasm2c` → C → a native KolibriOS program. Run `./build.sh` to rebuild.

## Speed test

One page from KolibriOS in a window (QEMU, without KVM), compared with the same program on Linux:

| | One page | Pages per second |
|---|---|---|
| KolibriOS | about 0.7 ms | about 1,300 |
| Linux | about 0.06 ms | about 15,000 |

Run your own: type `serve` in maddis-os, then `python3 server/speed.py`.

The `speed` command inside maddis-os is a different test. KolibriOS asks itself for 3,000 pages down one connection, so nothing crosses a network and the number is much higher. Don't compare it with the table.

## Two KolibriOS things worth knowing

- `accept` on a non-blocking socket returns garbage when nobody is waiting (kernel `socket.inc`, `.wouldblock` writes 8 bytes off). `server/hello.c` checks the visitor's address instead.
- A TCP connection that KolibriOS hangs up first can stay in memory for good, because the kernel drops the other side's goodbye (`tcp_input.inc`, `.do_data` only takes it in the ESTABLISHED state). After about 470 of those the network stops. So the other side hangs up first.
- KolibriOS can't reach itself on its own network address, only on `127.0.0.1`.

## Safety

- The web server is reachable from your Wi-Fi on port 8080 from when you type `serve` until `stop`, or until maddis-os closes. It only sends one fixed page.
- `serve.py` only listens to this PC, refuses private addresses, and never sees your passwords.
- KolibriOS is GPL and isn't included here.
