# How it works

Short steps, plain words, nothing left out.

- [The whole path](#the-whole-path)
- [What the words mean](#what-the-words-mean)
- [What each file does](#what-each-file-does)
- [What happens when you...](#what-happens-when-you)
- [Who does what: KolibriOS or Xubuntu](#who-does-what-kolibrios-or-xubuntu)
- [Errors and solutions](#errors-and-solutions)
- [Build it, test it, add a command](#build-it-test-it-add-a-command)
- [What's proven and what isn't](#whats-proven-and-what-isnt)

## The whole path

```
                 you write
              app/app.ts  (AssemblyScript)
                    |
                    |  asc turns it into
                    v
              app/app.wasm
               /          \
     in a browser          for KolibriOS
             /              \
            v                v
   web/index.html        wasm2c turns it into C
   (wasm inside)              |
            |                 |  + connector/host.c  (window, keys, internet)
            v                 v
     any browser          gcc makes x86
                              |
                              v
                        bin/maddis
                              |
                              v
        KolibriOS, started from the USB stick,
          or in a QEMU window on Xubuntu
```

1. You write `app.ts`.
2. It becomes **one** `app.wasm`.
3. A browser runs that file as it is.
4. For KolibriOS, the wasm is turned into C, then into an x86 program. There is no wasm left in it, no sandbox around it, and nothing is translated while it runs. The README has a [short picture of what is written in what](README.md#what-its-really-made-of).

**The trick that makes this work:** the app only knows four outside functions.

| Function | What it asks for |
|---|---|
| `put` | show one letter |
| `clear` | wipe the screen |
| `style` | change color, or show the typing line |
| `ask` | do something for me: open a page, save settings, split the screen... |

Anything that gives it those four can run it. That is all a **connector** is. There are two: `connector/host.c` for KolibriOS and the script in `web/template.html` for browsers.

When the answer to `ask` arrives, the connector calls `feed` once per letter, then `done`.

## What the words mean

| Word | Plain meaning |
|---|---|
| **x86** | The code a PC chip runs directly. It's a finished file. |
| **Assembly** | x86 written as words, so a person can write it. KolibriOS is written in it. |
| **C** | A language close to the machine. gcc turns it into x86. |
| **AssemblyScript** | A language that looks like TypeScript. It turns into wasm. Not the same thing as assembly. |
| **wasm** (WebAssembly) | A finished file that browsers run in a safe box, on any kind of chip. |
| **wasm2c** | A tool that rewrites wasm as C. |
| **Connector** | The small layer between the app and the system it runs on. |
| **QEMU** | Makes a pretend PC in a window. KolibriOS runs in it. |
| **System call** | How a program asks KolibriOS for something. It's `int 0x40` in the code. |
| **Socket** | One end of an internet connection. |
| **localhost / 127.0.0.1** | "This computer itself." |

## What each file does

| File | What it does | Change it when you want to... |
|---|---|---|
| `app/app.ts` | The menu, web reader, chat, settings and commands | change almost anything you can see |
| `app/app.wasm` | The finished app | never by hand, the build makes it |
| `connector/host.c` | Window, keys, mouse, clipboard, internet, split and full screen | add something only KolibriOS can do |
| `connector/web.h` | https pages and the chat, when there is no Xubuntu | change what the AI is told, or add another one |
| `connector/shot.h` | Screenshots: reads the screen and makes a PNG file | change where they go |
| `connector/tls.c`, `tls_*.h`, `tls.sh` | The secure part: Mbed TLS from the KolibriOS source, with only what we need | almost never |
| `connector/cacert.pem` | The list of who to trust, from Mozilla | once a year or so |
| `connector/sound.h` | Starts the sound program, and gets updates | change where updates come from |
| `server/sound.c` | Plays the beeps and the song, and tells the graphics card to send sound to the monitor | make it work on another card |
| `sound/monsound.asm` | The small driver it needs | almost never |
| `pack.py` | Puts the programs in `bin/update.pack` for `update` | add a program to updates |
| `kernel/` | KolibriOS with our fixes, and the network driver | almost never |
| `connector/head.s`, `link.ld` | The first bytes of a KolibriOS program, and its layout in memory | almost never |
| `server/hello.c` | The tiny web server | change the page it sends |
| `server/starter.c` | Opens maddis-os when the PC starts from the stick | almost never |
| `server/linux.c`, `speed.py` | The same server for Linux, and a test to compare them | measure network speed |
| `web/template.html` | The browser connector | change the browser version |
| `web/index.html` | The finished browser version, one file | never by hand, the build makes it |
| `xubuntu/serve.py` | The helper: https, clipboard, song, chat, saving, screenshots | add something your PC should do |
| `xubuntu/stick.sh` | Gets the stick ready to start a PC | change how it starts |
| `xubuntu/check.sh` | Looks for damage on the stick, and can repair it | almost never |
| `xubuntu/key.sh` | Saves your chat key on the stick | add another AI (with `serve.py`) |
| `xubuntu/start.sh`, `open.sh` | Open the window and start the helper | change the window or its memory |
| `bench/` | The speed test in the README | test another job |
| `install.sh` | Puts everything on the stick | change what gets installed |
| `build.sh` | Makes every finished file | add a new program |

In `server/hello.c`, the page's size is written by hand (`Content-Length: 212`). If you change the words, change that number too.

## What happens when you...

**...press a key**
1. KolibriOS tells `host.c` which key moved.
2. `host.c` turns it into a letter, always US English.
3. F2, F3, F11 and F12 are handled right there. Everything else goes to `key()` in the app.
4. The app changes its screen with `put` and `style`.
5. `host.c` draws the letters in the window.

**...open a page**
1. The app calls `ask(2, address)`.
2. In the window, `host.c` sends the address to the helper on Xubuntu. From the stick, `web.h` opens the page itself: it checks who the site is, asks for the page, and takes out everything that isn't text.
3. The helper checks it's a real website, gets it, and removes scripts and styles.
4. The page comes back as plain HTML. The app reads it one letter at a time and turns it into rows of text and links.
5. It looks for a search box and for sign in, sign out and create account links.

A plain `http://` address still loads if the helper is off. KolibriOS gets it by itself.

**...open `localhost:8080`**
1. `host.c` sees "localhost" and doesn't ask the helper.
2. It connects to `127.0.0.1`, port 80, where the tiny web server is.
3. KolibriOS answers KolibriOS. Nothing leaves the window.

Your PC sees that same server as `localhost:8080`, because QEMU passes port 8080 on your PC to port 80 inside.

**...type `serve`**
1. `host.c` starts `hello`, a separate program.
2. Both programs share a small piece of memory.
3. `hello` writes each visitor's address there.
4. maddis-os reads it and prints "visitor 3: ..." in the terminal.
5. If maddis-os closes, `hello` notices within about 10 seconds and closes too.

**...split the screen**
There are two whole copies of the app, each with its own memory. That's why one side can't break the other's page. `host.c` sends your keys to the side with the bright line.

**...type `beep` (from the stick)**

1. `sound.c` opens the driver, `monsound.sys`. The driver finds the NVIDIA card and keeps half a megabyte of memory for sound.
2. It looks at which cable the monitor is on, and tells the card: this is HDMI, leave room for sound, a monitor that takes stereo is there.
3. It finds the way out to the monitor, and points the card at our memory. The card reads it around and around, and `sound.c` keeps filling the part that was just played.
4. What it saw goes in `apps/sound.txt`. If you hear nothing, that file says how far it got. `music` only writes it when something went wrong.

`music` does the same with `song.pcm`, a plain copy of your mp3 that `install.sh` makes. It plays by itself only once, on the very first start. While it plays, a copy is kept in memory, so the next time it does not need the stick.

**...type `update` (from the stick)**

It downloads `bin/update.pack` from GitHub over https. If the version is newer and every byte is right, it saves the programs on the stick, reads them back, and opens the new one. The old one stays as `apps/maddis.old`. KolibriOS itself is not updated this way. That still needs `stick.sh`.

**...press F12**

KolibriOS tells `host.c` about F12 even when another program has the keyboard. `shot.h` reads every dot on the screen, squeezes it into a PNG file, and saves it under the first free number. It never replaces an old one.

**...press F11**
1. `host.c` works out how many letters fit (126 across and 47 down on a 1024 x 768 screen).
2. It takes off the window frame and fills the screen.
3. It calls `size()` in the app, which cuts the page's lines again to fit and keeps your place.

**...send a chat message**
1. The app shows your message and three moving dots, and sends the message to the helper.
2. The helper adds the chat so far and your key, and asks MiniMax or Claude over https.
3. The answer comes back as text, and types itself out. Press any key to see it all at once.
4. The chat is forgotten when maddis-os closes for real (`quit`), or when you press Ctrl+N.

- Your keys are in `keys.txt` on the stick, saved by `xubuntu/key.sh`. It's plain text, so anyone with your stick could read it.
- The AI can only talk. It can't run commands, open files or see your screen.
- It uses `MiniMax-M3` or `claude-haiku-5-5`. To use another one, add a line like `minimax_model=MiniMax-M4` to `keys.txt`.
- If there's no Claude key but Claude Code is installed and signed in on Xubuntu, the helper uses that.

**How the chat is drawn:** the whole screen is put together on a sheet in memory first, then sent. Letters numbered 128 and up aren't letters. `host.c` draws them as thin lines, soft corners, dots and bars (see `shape()`). Only rows that changed are drawn again, so it doesn't flicker.

**...start your PC from the stick**
1. Your PC (UEFI) looks for `EFI/BOOT/BOOTX64.EFI` on the stick and runs it. This is KolibriOS's own loader.
2. It loads the kernel and a small disk image from `EFI/KOLIBRIOS/`, sets the screen to 1024 x 768, and starts KolibriOS.
3. KolibriOS starts its USB 3 driver and finds your keyboard, mouse and stick.
4. Its startup list opens `starter`. That covers the screen, waits until the stick can be read, and copies the whole program into memory, on a disk of its own called `/tmp5/1`. Then it opens maddis-os from there and tells it where the stick is.
5. maddis-os sees a name like `/usbhd0/1/apps`, so it knows there's no Xubuntu. It saves to the stick itself and doesn't ask the helper for anything.

`stick.sh` takes all of this out of `kolibri.raw`, so the window and the stick use the same KolibriOS. The disk image is a changed copy. `kolibri.raw` isn't touched.

**...press X, and click the icon**
1. From the stick, X only hides the window. maddis-os keeps running, and so does the song.
2. The icon runs `starter`. It sees that maddis-os is still there and shows it again. Nothing is loaded.
3. If you typed `quit`, it really closes. The icon then opens the copy in memory. That takes less than a tenth of a second, and the stick isn't needed.
4. Turning the PC off empties the memory. The next start reads the stick once more.

Settings and bookmarks are saved twice: in memory and on the stick. Those two files never change size, so a power cut can't damage the list of files. In the Xubuntu window, X still closes it.

**...start it with a song**
1. The app loads your settings.
2. If the song is on, it asks the helper once.
3. The helper plays `song.mp3` from the stick with the first player it finds (mpv, ffplay, mpg123, VLC or GStreamer).
4. When the window closes, the helper stops the song.

Xubuntu makes the sound, not KolibriOS.

## Who does what: KolibriOS or Xubuntu

| Job | KolibriOS alone | Needs Xubuntu |
|---|---|---|
| Menu, terminal, split and full screen | Yes | |
| Tiny web server, `speed`, `localhost` | Yes | |
| Plain `http://` pages | Yes | |
| `https://` pages, so nearly all websites | From the stick, yes | In the window, yes |
| Copy and paste inside KolibriOS | Yes | |
| Copy and paste with Xubuntu | | Yes |
| Chat | From the stick, yes | In the window, yes |
| Startup song | From the stick, yes | In the window, yes |
| Keeping settings and bookmarks after you close | From the stick, yes | In the window, yes |
| Opening Firefox with Ctrl+O | | Yes |

Why does saving need Xubuntu in the window? QEMU runs with `-snapshot`, so nothing inside the window can change the stick. The helper saves two small files instead: `maddis.set` and `maddis.web`.

**The helper's safety rules**
- It only listens to this PC.
- It only answers requests that carry two marks a web page in your browser can't fake.
- It refuses files, this PC's own address, and home network addresses.
- It only opens Firefox for `http://` and `https://` addresses.

## Errors and solutions

Every problem we hit, with the reason and the fix, is in [errors-and-solutions](errors-and-solutions/README.md).

The KolibriOS fixes are in `kernel/ryzen.patch`, `kernel/usbstor.patch` (the USB stick driver) and `kernel/rtl8168h.patch` (the network driver, `kernel/RTL8169.SYS`). `kernel/KOLIBRI.KRN` is KolibriOS commit 28700117 with that patch, under the GPL (`kernel/COPYING.TXT`).

## Build it, test it, add a command

**Build**

```bash
sudo apt install nodejs npm wabt gcc-multilib
bash build.sh
bash install.sh
```

If maddis-os is open, type `update` in it to get the new one without closing the window. Changes to `xubuntu/serve.py` need the window closed and opened again.

**Test quickly:** open `web/index.html` in a browser. Most screens work there. Split screen, full screen, the server, the song and the chat don't.

**Add your own command**
1. Open `app/app.ts` and find the function `run()`.
2. Find this line:

   ```ts
   else if (is("about")) banner();
   ```

3. Put this just before it:

   ```ts
   else if (is("hi")) print("hi there!\n");
   ```

4. Build and install, type `update`, then type `hi`.

**Add something only the system can do** (this is how `music` works)
1. Pick a new number for `ask`. 1 to 26 are taken. The list is at the top of `app.ts`.
2. In `app.ts`, set `waiting` to it and call `ask`. Handle the answer in `done()`.
3. In `host.c`, add it to `work()`.
4. In `web/template.html`, do it there too, or let it say no.

**Measure network speed:** type `serve` in maddis-os, then run `python3 server/speed.py` on Xubuntu.

| One page, asked for from Linux | Time | Pages per second |
|---|---|---|
| KolibriOS in QEMU, without KVM | about 0.7 ms | about 1,300 |
| The same server on Linux | about 0.06 ms | about 15,000 |

The `speed` command inside maddis-os showed about 20,000 a second. That's KolibriOS talking to itself down one connection, so don't compare it with this table.

## What's proven and what isn't

**Seen on a real PC**
- KolibriOS and maddis-os run in the QEMU window from the USB stick
- Firefox on that PC opened the page KolibriOS sent
- v5.2: web pages, split screen, full screen, `localhost` inside, and the song
- v6: the chat, with real MiniMax answers
- v7.2: starting from the stick, with picture, keyboard, mouse, saving, and an address from the router. NetSurf opened an https page
- v9: beeps and the song through the monitor, from the stick
- v9.2: X and the icon 10 times, with the chat still there
- v8: straight into full screen, Hacker News, web search, split screen, and a MiniMax chat that remembers, all from the stick

**Tested only in a small KolibriOS built from source, with stand-in web pages and a stand-in chat**
- Search boxes, sign-in links, bookmarks, history
- The chat: long messages, code, errors, switching AIs, stopping

**Not proven yet**
- That the file list on the real stick stays healthy. It did in 20 power cuts on a test PC
- Real answers from Claude
- Opening the page from a phone
- Screenshots on a real PC. They work on a test PC and in the Xubuntu window
