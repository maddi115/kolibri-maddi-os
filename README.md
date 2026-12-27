# kolibri-maddi-os

DISCLAIMER: I'm planning to rewrite the entire thing (my shell) in x86 assembly. Within that, I want to make a directory that runs in a sandbox and thats where the web apps are made good idea idk??? ill come back to this later 

I think people should really treat this OS as a really, really cheap server. It's great as is, but it needs a lot of fixes to even get it running.

I ran it in QEMU on Xubuntu, and I also ran it natively from an 8GB USB drive. Running it natively gave me a lot of hardware connection problems, but I was finally able to fix them. If anything, please take those fixes from my project and put them in the KolibriOS release.

This OS should be meticulously crafted to stay as close to x86 as possible. I was thinking about porting Firefox over, but I don't know if going in that direction would hurt the OS. I also had the idea of running Linux inside Kolibri: KolibriOS would be the main system, and a barebones Linux (like Xubuntu with XFCE) would run in a tiny window inside it. I'm not sure if that's a good idea either, so I'm going to stop here.
****

A tiny web-ready shell in AssemblyScript, running on [KolibriOS](https://kolibrios.org) x86 assembly.

![the chat in maddis-os](docs/chat.png)

- **Web reader** that finds a page's search box and account links for you
- **Chat**: type `chat` and talk to an AI, right in the window (MiniMax or Claude, with your own key)
- **Split screen** and **full screen**
- **Tiny web server**: KolibriOS sends a web page from a 1.8 KB program, and you see each visitor
- **Startup song**, if you add one
- **The same app in a browser**: open `web/index.html`

## What is what?

maddis-os is an app. KolibriOS is the operating system under it.

```
Your PC
  KolibriOS        the operating system: screen, keyboard, USB stick, internet
    maddis-os      this project
    NetSurf        a bigger browser, by other people
    games          and other KolibriOS apps
```

All apps share the screen and the internet connection. Secure pages (`https`) are different: each app has to bring that part itself. maddis-os has its own since v8.

Start your PC from the stick, and it opens straight into maddis-os, full screen. **F11** shows the KolibriOS desktop behind it.

**F12** takes a screenshot, even in NetSurf. From the stick it goes in the `screenshots` folder on the stick. In the Xubuntu window it goes in `Pictures/maddis-os`.

Want to know how it all works? Read **[HOW-IT-WORKS.md](HOW-IT-WORKS.md)**.

## What it's really made of

```
YOUR PC
  KolibriOS             the operating system, by other people. Mostly x86 assembly
    maddis-os           this project. Runs as an x86 program
      the shell         AssemblyScript   menu, commands, chat, web reader
      the helper part   C                window, keys, internet, saving, start-up
      sound             C + x86 assembly
      https             C                a library by other people (Mbed TLS)
```

- **The whole shell is AssemblyScript.** Everything you see, and everything it decides. It's one file: `app/app.ts`.
- **AssemblyScript can't reach the screen, the keyboard or the internet by itself.** It asks the C part, and the C part asks KolibriOS.
- **On the stick there is no wasm and no sandbox.** The shell is turned into wasm, then C, then x86, before it goes on the stick.
- **It doesn't use KolibriOS's own shell.** From KolibriOS it uses the screen, keyboard, USB, internet and desktop.
- **Only the browser version runs as wasm.** That's `web/index.html`: the same shell, but without the chat, music, split screen and web server.

The code written for the stick, counted in letters, without KolibriOS and the https library:

| Written in | Share | Runs as |
|---|---|---|
| AssemblyScript | 39% | x86 |
| C | 56% | x86 |
| x86 assembly | 5% | x86 |

GitHub's own bar shows other numbers. It also counts the Xubuntu scripts and the finished browser file.

**What it can't do:** videos, big websites like YouTube, or using the graphics card for 3D or AI. KolibriOS has no driver for that on this PC, and no full browser.

## Two ways to run it

You need a USB stick named `KOLIBRI` with KolibriOS on it (`kolibri.raw`), formatted as FAT32. Put maddis-os on it once:

```bash
bash install.sh
```

### 1. Start your PC from the stick (the main way)

No Xubuntu, no Windows. Your PC runs KolibriOS and nothing else. Linux is only needed once, to get the stick ready:

```bash
bash xubuntu/stick.sh
```

It only adds files, checks your PC for problems, and tells you which key to tap. Then restart and pick the stick.

- **Runs on a real PC:** Ryzen 5 1400, ASRock A320, Realtek 8168h network. Other PCs may need other fixes.
- **Works:** the menu, terminal, split and full screen, the web server, `https://` pages, the chat, NetSurf, saving on the stick.
- **Sound:** through an NVIDIA RTX 20 or 30 card to an HDMI monitor. Type `beep` to test it, `music` to play your song, and `music` again to stop it. By itself it only plays once, on the very first start. Settings can play it at the next start once more.
- **Check the stick** with `check` in maddis-os, or `bash xubuntu/check.sh` in Xubuntu. Use `restart`, not the power button.
- **X hides it.** The icon brings it back right away, with your chat. `quit` really closes it.
- **It runs from memory.** The stick is read once, when the PC starts. If it stops answering later, maddis-os, the chat and the song keep working. Saving and screenshots do need the stick. `status` tells you how it is doing.
- **Updates:** pick Update in the menu. It gets the newest version from GitHub.
- **Your key** stays in `keys.txt` on the stick. It only goes to the AI it belongs to, over https, after the site proved who it is. Anyone who has the stick can read it.
- **Needs:** UEFI, Secure Boot off, "Above 4G Decoding" off, a network cable.
- Type `status` to see what works, and `restart` to leave.

### 2. In a window on Xubuntu (QEMU)

Everything works here, and Xubuntu helps with the secure parts and the song.

```bash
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
| F12 | screenshot, from any program |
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
- Started from the stick, KolibriOS can reach the other drives in your PC, and nothing walls it off. maddis-os only writes to the stick. Unplug drives you can't lose.
- The Xubuntu helper only listens to this PC, refuses private addresses, and never sees your passwords.
- KolibriOS is GPL, and so are the sound driver and the https part (Mbed TLS, from the KolibriOS source). `connector/cacert.pem` is the list of trusted sites from Mozilla. Only its patched kernel and network driver are included, in `kernel/`. Songs aren't included.

## Something went wrong?

Look in [errors-and-solutions](errors-and-solutions/README.md). Every problem we hit is there, with the fix.
