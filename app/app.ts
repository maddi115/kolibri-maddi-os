// maddis-os, written in AssemblyScript: the menu, the web reader, settings and the command line.
// It only knows the four outside functions below, so the same .wasm runs anywhere that has them.
@external("env", "put") declare function put(ch: i32): void;     // print one letter
@external("env", "clear") declare function clear(): void;        // wipe the screen
@external("env", "style") declare function style(n: i32): void;  // 0 normal 1 picked 2 dim 3 bright 4 accent 5 code box 6 thin lines 7 problem, 16+ color theme, 32/33 cursor off/on
@external("env", "ask") declare function ask(what: i32, text: usize, len: i32): void;
// what: 1 list apps, 2 open web page, 3 update, 4 send a chat message (first letter: m MiniMax, c Claude), 5 save settings, 6 load settings,
//       7 open in the real browser (only for Ctrl+O), 8 save bookmarks, 9 load bookmarks, 10 start the web server,
//       11 split or unsplit the screen, 12 speed test, 13 stop the web server, 14 forget the chat,
//       15 full screen on or off ("s" = we just started), 16 play the startup song ("s" again), 17 stop the song, 18 which AIs are ready,
//       19 what works right now, 20 restart the PC, 21 open NetSurf, a bigger browser. A problem number 8 means: not in the stick version yet
// Letters 128 and up are drawn shapes: 128 line, 129 side line, 130-133 corners, 134 bar, 135 dot, 137 typing mark

const LINE = 128, SIDE = 129, BAR = 134, DOT = 135, CARET = 137;
const TOP = 5, WIDE = 126;                        // where a web page starts, and the widest a line can get
let W = 61, H = 26, VIEW = H - TOP - 2;           // screen size, in letters. size() changes it for full screen
const UP = 256, DOWN = 257, LEFT = 258, RIGHT = 259, PGUP = 260, PGDN = 261, HOME = 262, END = 263, ESC = 27, DEL = 127;
const MENU = 0, TYPE = 1, PAGE = 2, SETTINGS = 3, LIST = 4, SHELL = 5, APP = 6, BOOK = 7, CHAT = 8;
let mode = MENU, pick = 0, waiting = 0;

// ---- printing ----
function print(s: string): void { for (let i = 0; i < s.length; i++) put(s.charCodeAt(i)); }
function show(p: usize, n: i32): void { for (let i = 0; i < n; i++) put(load<u8>(p + i)); }
function num(n: i32): void { if (n < 0) { put(45); n = -n; } if (n >= 10) num(n / 10); put(48 + n % 10); }
function same(p: usize, n: i32, s: string): bool {
  if (n != s.length) return false;
  for (let i = 0; i < n; i++) if (load<u8>(p + i) != <u8>s.charCodeAt(i)) return false;
  return true;
}
function starts(p: usize, n: i32, s: string): bool { return n >= s.length && same(p, s.length, s); }
function copy(p: usize, s: string): i32 { for (let i = 0; i < s.length; i++) store<u8>(p + i, <u8>s.charCodeAt(i)); return s.length; }
function rule(): void { style(6); put(32); for (let i = 2; i < W; i++) put(LINE); style(0); }     // a thin line across
function top(s: string): void { style(32); clear(); style(4); print(" maddis-os"); style(2); print("  /  "); style(3); print(s); put(10); rule(); put(10); }
function foot(row: i32, s: string): void { if (row > H - 2) { style(2); print(s); style(0); return; }   // a full screen has no room for the line
  for (; row < H - 2; row++) put(10); rule(); put(10); style(2); print(s); style(0); }
function choice(i: i32, s: string, more: string): void {   // one line you can pick
  style(i == pick ? 1 : 0); print(i == pick ? " > " : "   "); print(s);
  for (let k = s.length; k < 24; k++) put(32);
  if (i != pick) style(2);
  print(more); for (let k = more.length; k < 32; k++) put(32);
  style(0); put(10);
}

// ---- settings, kept as a few letters: color, start screen, checklist ticks ----
let color = 0, startShell = 0, startFull = 0, stickFull = 1, usb = false, song = 1, got = 0, started = false;
const TICKS = 13; const tick = memory.data(16); const saved = memory.data(32);
function save(): void {
  store<u8>(saved, <u8>(48 + color)); store<u8>(saved + 1, <u8>(48 + startShell));
  for (let i = 0; i < TICKS; i++) store<u8>(saved + 2 + i, load<u8>(tick + i) ? 49 : 48);
  store<u8>(saved + 2 + TICKS, <u8>(48 + startFull)); store<u8>(saved + 3 + TICKS, song ? 50 : 48);   // 2 = play it once at the next start
  store<u8>(saved + 4 + TICKS, <u8>(48 + stickFull));
  ask(5, saved, 5 + TICKS);
}
function did(i: i32): void { if (!load<u8>(tick + i)) { store<u8>(tick + i, 1); save(); } }
function colorName(): string { return color == 0 ? "green" : color == 1 ? "amber" : color == 2 ? "white" : "blue"; }

// ---- screens ----
const MENUS = 16;
function draw(): void {
  if (mode == MENU) {
    style(32); clear(); style(4); banner(); style(0); put(10);
    choice(0, "Browse or search", "type an address or some words");
    choice(1, "Hacker News", "tech news");
    choice(2, "Google", "results show right here");
    choice(3, "ChatGPT", "later. needs a big browser");
    choice(4, "Chat", "talk to an AI, right here");
    choice(5, "Bookmarks and history", "");
    choice(6, "Split screen", "two sides. F2 does it anytime");
    choice(7, "Web server", "KolibriOS sends a web page");
    choice(8, "Checklist", "what to try next");
    choice(9, "Settings", "color, full screen, song");
    choice(10, "Command line", "type commands");
    choice(11, "NetSurf", "a bigger browser, with pictures");
    choice(12, "Screenshot", "F12 does it anytime, anywhere");
    choice(13, "Update", usb ? "get the newest maddis-os" : "open the newest maddis-os");
    choice(14, "Music", "plays your song. again stops it");
    if (usb) choice(15, "Hide", "or press X. icon brings it back"); else put(10);
    foot(9 + MENUS, usb ? " Up/Down pick   Enter open   F2 split   F11 the desktop" : " Up/Down pick   Enter open   F2 split   F11 full screen");
  } else if (mode == SETTINGS) {
    top("Settings");
    choice(0, "Color", colorName());
    choice(1, "Start with", startShell ? "command line" : "menu");
    choice(2, "Start in full screen", (usb ? stickFull : startFull) ? "yes" : "no");
    choice(3, "Song at next start", song ? "yes, once" : "no");
    choice(4, "Clear the checklist", "");
    choice(5, "Back to menu", "");
    put(10); style(2); print("   F11 is full screen, on or off, anytime.\n   Keyboard is locked to English in maddis-os.\n");
    foot(11, " Up/Down pick   Enter change   Esc menu");
  } else if (mode == LIST) {
    top("Checklist");
    for (let i = 0; i < TICKS; i++) tickLine(i);
    let n = 0; for (let i = 0; i < TICKS; i++) n += load<u8>(tick + i);
    print("\n   "); num(n); print(" of "); num(TICKS); print(" done\n");
    foot(4 + TICKS, " Enter tick or untick   Esc menu");
  } else if (mode == TYPE) {
    top("Browse or search");
    print("   Type an address like wikipedia.org, or words to search.\n\n > ");
    show(buf, len); style(33);
  } else if (mode == PAGE) drawPage();
  else if (mode == APP) drawApp();
  else if (mode == BOOK) drawBook();
  else if (mode == CHAT) drawChat();
}
function tickLine(i: i32): void {
  style(i == pick ? 1 : load<u8>(tick + i) ? 2 : 0); print(i == pick ? " > " : "   "); print(load<u8>(tick + i) ? "[x] " : "[ ] ");
  const s = item(i); print(s); for (let k = s.length; k < 50; k++) put(32); style(0); put(10);
}
function item(i: i32): string {
  return i == 0 ? "Open maddis-os" : i == 1 ? "Read Hacker News" : i == 2 ? "Open claude.com" : i == 3 ? "Chat with an AI" :
    i == 4 ? "Change the color in Settings" : i == 5 ? "Copy text with Ctrl+C" : i == 6 ? "Paste text with Ctrl+V" :
    i == 7 ? "Put maddis-os on GitHub" : i == 8 ? "Build an app of my own" : i == 9 ? "Use a site's own search box" :
    i == 10 ? "Split the screen from the menu" : i == 11 ? "Bookmark a page (Ctrl+D)" : "See localhost:8080 in here";
}
function go(to: i32): void { mode = to; pick = 0; draw(); }
function openShell(): void { mode = SHELL; len = 0; clear(); style(4); banner(); style(33); style(2); print("type help, or press Esc for the menu\n\n"); style(0); print("> "); }
function openType(): void { len = 0; mode = TYPE; draw(); }

// ---- typing ----
const buf = memory.data(200); let len = 0;

// ---- sites that are really apps: a text reader can't use them, so Firefox does. You still type here ----
const APPS = 5; let app = 0;
function appName(i: i32): string { return i == 0 ? "Google" : i == 1 ? "ChatGPT" : i == 2 ? "Claude" : i == 3 ? "YouTube" : "Hacker News search"; }
function appAsk(i: i32): string {
  return i == 0 ? "https://www.google.com/search?q=" : i == 1 ? "https://chatgpt.com/?q=" : i == 2 ? "https://claude.ai/new?q=" :
    i == 3 ? "https://www.youtube.com/results?search_query=" : "https://hn.algolia.com/?q=";
}
function hostIs(p: usize, n: i32, s: string): bool {     // is this address on that site?
  if (starts(p, n, "https://")) { p += 8; n -= 8; } else if (starts(p, n, "http://")) { p += 7; n -= 7; }
  if (starts(p, n, "www.")) { p += 4; n -= 4; }
  if (!starts(p, n, s)) return false;
  if (n == s.length) return true;
  const c = load<u8>(p + s.length); return c == 47 || c == 63 || c == 35 || c == 58;
}
function appFor(p: usize, n: i32): i32 {
  if (hostIs(p, n, "google.com")) return 0;
  if (hostIs(p, n, "chatgpt.com") || hostIs(p, n, "chat.openai.com")) return 1;
  if (hostIs(p, n, "claude.ai")) return 2;
  if (hostIs(p, n, "youtube.com") || hostIs(p, n, "m.youtube.com")) return 3;
  return -1;
}
function openApp(i: i32): void { if (i == 2) { chatWith = 1; picked = true; openChat(); return; }
  app = i; len = 0; msg = 0; mode = APP; draw(); }
function status(s: string, good: bool): void { for (let k = titleShown + s.length + 2; k < W; k++) put(32); style(good ? 1 : 2); put(32); print(s); put(32); style(0); put(10); }
let titleShown = 0, msg = 0;                      // msg: 1 opened in Firefox, 2 couldn't
function pageLabel(): void { if (labelLen) show(label, labelLen); else print("Search"); }   // the site's own words for its box
function box(word: string, p: usize, n: i32, on: bool): void {   // a line you can type in
  style(on ? 3 : 2); put(32); if (word.length) print(word); else pageLabel(); print(": "); style(on ? 0 : 2);
  const room = W - 5 - (word.length ? word.length : labelLen ? labelLen : 6), from = max(0, n - room);
  show(p + from, n - from); if (on) put(95); style(0); put(10);
}
function drawApp(): void {
  style(32); clear(); style(3); put(32); const n = appName(app); print(n); titleShown = 1 + n.length;
  const inside = app == 0 || app == 4; status(inside ? "READY TO SEARCH" : "NEEDS A BIG BROWSER", inside);
  put(10); box(app == 1 ? "Message" : "Search", buf, len, true); put(10);
  if (app == 0) print(" Google blocks text readers, so the results come from\n DuckDuckGo. They show up right here.\n");
  else if (app == 4) print(" Results show up right here.\n");
  else { print(" "); print(n); print(" can't be shown as text, so it isn't inside\n maddis-os yet. It's on the list for later.\n\n Want it anyway? Type, then press Ctrl+O for "); print(usb ? "NetSurf.\n" : "Firefox.\n"); }
  put(10); style(3); print(msg == 1 ? " Opened.\n" : msg == 2 ? " Couldn't open it.\n" : msg == 5 ? " Press Ctrl+O if you want the bigger browser. Nothing opens by itself.\n" : "\n"); style(0);
  foot(app == 0 ? 8 : app == 4 ? 7 : 10, inside ? " Enter search   Esc menu" : usb ? " Ctrl+O NetSurf   Esc menu" : " Ctrl+O Firefox   Esc menu");
}
function outside(p: usize, n: i32): void { waiting = 7; ask(7, p, n); }
function appKey(c: i32): void {
  if (c == ESC) { go(MENU); return; }
  if (c == 15) { outside(want, addWords(copy(want, appAsk(app)), buf, len)); return; }
  if (c == 13) {
    if (app == 1 || app == 3) msg = 5; else if (!len) return;
    else { memory.copy(typed, buf, len); if (app == 0) webSearch(typed, len); else openUrl(want, addWords(copy(want, appAsk(4)), typed, len), true); return; }
  } else { msg = 0; if (!edit(c)) return; }
  draw();
}
function edit(c: i32): bool {                     // typing into buf
  if (c == 3) len = 0; else if (c == 8) { if (len) len--; }
  else if (c >= 32 && c < 127 && len < 190) { store<u8>(buf + len++, <u8>c); } else return false;
  return true;
}
function addWords(k: i32, p: usize, n: i32): i32 { // adds words to the address in want, spelled the way web addresses need
  for (let i = 0; i < n && k < URL - 3; i++) {
    const c = <i32>load<u8>(p + i);
    if (c == 32) store<u8>(want + k++, 43);
    else if ((c >= 48 && c <= 57) || (c >= 97 && c <= 122) || (c >= 65 && c <= 90)) store<u8>(want + k++, <u8>c);
    else { store<u8>(want + k++, 37); store<u8>(want + k++, <u8>hexd(c >> 4)); store<u8>(want + k++, <u8>hexd(c & 15)); }
  }
  return k;
}

// ---- bookmarks (saved) and history (only until you close maddis-os) ----
const BMAX = 11, SLOT = 352, ADDR = 300;          // each: address length, title length, address, title
const books = memory.data(3872), visits = memory.data(3872), lines = memory.data(4096);
let nbooks = 0, nvisits = 0;
function put1(list: usize, n: i32): i32 {         // adds the page we're on at the top. Returns the new count
  if (!hereLen || hereLen > ADDR) return n;
  for (let i = 0; i < n; i++) if (load<i32>(list + i * SLOT) == hereLen && memory.compare(list + i * SLOT + 8, here, hereLen) == 0) { n = drop(list, n, i); break; }
  if (n == BMAX) n--;
  memory.copy(list + SLOT, list, n * SLOT);
  const t = min(titleLen, 40); store<i32>(list, hereLen); store<i32>(list + 4, t);
  memory.copy(list + 8, here, hereLen); memory.copy(list + 8 + ADDR, title, t); return n + 1;
}
function drop(list: usize, n: i32, i: i32): i32 { memory.copy(list + i * SLOT, list + (i + 1) * SLOT, (n - i - 1) * SLOT); return n - 1; }
function saveBooks(): void {
  let k = 0; for (let i = 0; i < nbooks; i++) {
    const b = books + i * SLOT, a = load<i32>(b), t = load<i32>(b + 4); if (k + a + t + 2 > 3900) break;
    memory.copy(lines + k, b + 8, a); k += a; store<u8>(lines + k++, 32); memory.copy(lines + k, b + 8 + ADDR, t); k += t; store<u8>(lines + k++, 10);
  }
  ask(8, lines, k);
}
function slotName(b: usize): void { const t = load<i32>(b + 4); if (t) show(b + 8 + ADDR, t); else show(b + 8, min(load<i32>(b), 55)); }
function drawBook(): void {
  top("Bookmarks and history"); style(2); print(nbooks ? " Bookmarks\n" : " No bookmarks yet. Press Ctrl+D on a page to add one.\n");
  for (let i = 0; i < nbooks + nvisits; i++) {
    if (i == nbooks) { style(2); print(" Visited since you opened maddis-os\n"); }
    style(i == pick ? 1 : 0); print(i == pick ? " > " : "   "); slotName(i < nbooks ? books + i * SLOT : visits + (i - nbooks) * SLOT); style(0); if (i < H - 6) put(10);
  }
  foot(3 + nbooks + nvisits + (nvisits ? 1 : 0), " Enter open   Delete remove a bookmark   Esc menu");
}

// ---- the web reader: turns a page into rows of text with links ----
const ROWS = 900, LINKS = 400, URL = 400;
const text = memory.data(113400), mark = memory.data(226800);    // letters, and which link each belongs to. Each row has room for WIDE
const text2 = memory.data(113400), mark2 = memory.data(226800);  // a copy, only used while the page is fitted to a new width
const soft = memory.data(900), soft2 = memory.data(900);         // 1 = this row only started because the one above was full
const urls = memory.data(40000); const urlAt = memory.data(1608), linkRow = memory.data(1608);
const word = memory.data(128), wmark = memory.data(256), tag = memory.data(1024), ent = memory.data(12);
const title = memory.data(56), here = memory.data(URL), want = memory.data(URL), hist = memory.data(6400), histLen = memory.data(64);
let rows = 0, col = 0, links = 0, urlEnd = 0, link = 0, pendA = 0, pendLen = 0, wlen = 0, tlen = 0, elen = 0, titleLen = 0;
let state = 0, skip = 0, quote = 0, head = false, inTitle = false, hereLen = 0, wantLen = 0, hists = 0, scroll = 0, sel = 0, bullet = false, plain = false, firstLine = false;
const HEAD = 0xffff;
// what we found out about the page: its search box, and its account links
const act = memory.data(URL), hidden = memory.data(URL), field = memory.data(40), label = memory.data(28);   // the best search box
const fAct = memory.data(URL), fHidden = memory.data(URL), fField = memory.data(40), fLabel = memory.data(28); // the form being read
let actLen = 0, hiddenLen = 0, fieldLen = 0, labelLen = 0, score = 0, fActLen = 0, fHiddenLen = 0, fFieldLen = 0, fLabelLen = 0, fScore = 0, inForm = false;
const acct = memory.data(12); const said = memory.data(24); let saidLen = 0, passwordBox = false;   // sign in, sign out, create account
let focus = 0, ready = false;                     // focus: 0 the page, 1 the search box, 2-4 an account link
let typing = 0, fRow = -1, fCol = 0; const typed = memory.data(200); let typedLen = 0;   // 1 address, 2 find, 3 jump to a link
let histAt = -1;

function pageReset(): void {
  rows = 1; col = links = urlEnd = link = pendLen = wlen = tlen = elen = titleLen = state = skip = quote = scroll = sel = 0;
  head = inTitle = bullet = plain = arrow = inForm = passwordBox = ready = false; actLen = fieldLen = labelLen = hiddenLen = score = saidLen = focus = typing = typedLen = msg = 0; fRow = -1; len = 0;
  memory.fill(acct, 0, 12); memory.fill(text, 32, WIDE); memory.fill(mark, 0, WIDE * 2); store<u8>(soft, 0);
}
function newRow(): void {
  col = 0; if (rows >= ROWS) return;
  memory.fill(text + rows * WIDE, 32, WIDE); memory.fill(mark + rows * WIDE * 2, 0, WIDE * 2); store<u8>(soft + rows, 0); rows++;
}
function cell(c: i32, m: i32): void {
  if (rows >= ROWS) return;
  const at = (rows - 1) * WIDE + 1 + col++;
  store<u8>(text + at, <u8>c); store<u16>(mark + at * 2, <u16>m);
}
function flush(): void {
  if (!wlen) return;
  if (col && col + 1 + wlen > W - 2) { newRow(); store<u8>(soft + rows - 1, 1); }
  if (bullet) { cell(42, 0); cell(32, 0); bullet = false; }
  else if (col) { const m = <i32>load<u16>(wmark); cell(32, m && m != HEAD && load<u16>(mark + ((rows - 1) * WIDE + col) * 2) == m ? m : 0); }
  for (let i = 0; i < wlen; i++) {
    const m = <i32>load<u16>(wmark + i * 2);
    if (m && m != HEAD && load<i32>(linkRow + m * 4) < 0) store<i32>(linkRow + m * 4, rows - 1);
    cell(load<u8>(word + i), m);
  }
  wlen = 0;
}
function letter(c: i32): void {
  if (inTitle) { if (titleLen < 48 && (c > 32 || titleLen)) store<u8>(title + titleLen++, <u8>(c <= 32 ? 32 : c < 127 ? c : 63)); return; }
  if (c <= 32) { flush(); if (link && saidLen && saidLen < 24 && load<u8>(said + saidLen - 1) != 32) store<u8>(said + saidLen++, 32); return; }
  if (pendLen && links < LINKS - 1 && urlEnd + pendLen < 40000) {   // first letter inside a link: now it counts
    links++; memory.copy(urls + urlEnd, tag2, pendLen);
    store<i32>(urlAt + links * 4, urlEnd); urlEnd += pendLen; store<i32>(urlAt + links * 4 + 4, urlEnd);
    store<i32>(linkRow + links * 4, -1); link = links; pendLen = 0;
  }
  if (wlen == W - 4) flush();
  if (link && saidLen < 24) store<u8>(said + saidLen++, <u8>(c >= 65 && c <= 90 ? c + 32 : c));
  store<u8>(word + wlen, <u8>(c < 127 ? c : 63)); store<u16>(wmark + wlen * 2, <u16>(link ? link : head ? HEAD : 0)); wlen++;
}
function line(gap: bool): void { flush(); if (col) newRow(); if (gap && rows > 1 && load<u8>(text + (rows - 2) * WIDE + 1) != 32) newRow(); }

const tag2 = memory.data(URL);                    // the full address of the link being read
function attr(name: string, n: i32): i32 {        // finds name="..." in the tag; returns its start, sets attrLen
  for (let i = 1; i + name.length < n; i++) {
    if (load<u8>(tag + i - 1) > 32 || !same(tag + i, name.length, name)) continue;
    let p = i + name.length; if (load<u8>(tag + p) != 61) continue;
    let q = load<u8>(tag + ++p); if (q == 34 || q == 39) p++; else q = 32;
    attrLen = 0; while (p + attrLen < n && load<u8>(tag + p + attrLen) != q) attrLen++;
    return p;
  }
  return -1;
}
let attrLen = 0, resultEnd = false;
function hostEnd(): i32 {                         // where the site name ends in our own address
  let i = 0; while (i < hereLen && load<u8>(here + i) != 58) i++;
  if (i + 3 > hereLen) return hereLen;
  for (i += 3; i < hereLen && load<u8>(here + i) != 47 && load<u8>(here + i) != 63; i++);
  return i;
}
function fullUrl(p: usize, n: i32): i32 {         // makes "item?id=1" into a whole address, in tag2
  while (n && load<u8>(p) <= 32) { p++; n--; }
  let k = 0;
  if (!n || load<u8>(p) == 35 || starts(p, n, "mailto:") || starts(p, n, "javascript:") || starts(p, n, "tel:") || starts(p, n, "data:")) return 0;
  if (starts(p, n, "http://") || starts(p, n, "https://")) k = 0;
  else if (starts(p, n, "//")) k = copy(tag2, starts(here, hereLen, "http://") ? "http:" : "https:");
  else {
    const site = hostEnd(); k = site;
    if (load<u8>(p) == 63) { while (k < hereLen && load<u8>(here + k) != 63 && load<u8>(here + k) != 35) k++; }
    else if (load<u8>(p) != 47) { for (let i = site; i < hereLen && load<u8>(here + i) != 63 && load<u8>(here + i) != 35; i++) if (load<u8>(here + i) == 47) k = i; }
    memory.copy(tag2, here, k);
    if (load<u8>(p) != 47 && load<u8>(p) != 63) store<u8>(tag2 + k++, 47);
  }
  for (let i = 0; i < n; i++) {
    const c = load<u8>(p + i); if (c == 35) break;
    if (c <= 32) continue; if (k >= URL - 1) return 0;
    store<u8>(tag2 + k++, c);
    if (c == 38 && starts(p + i, n - i, "&amp;")) i += 4;
  }
  return k;
}
// gives every way of saying it one name: 0 sign in, 1 sign out, 2 create account
function account(): i32 {
  let n = saidLen; while (n && load<u8>(said + n - 1) == 32) n--;
  if (same(said, n, "log in") || same(said, n, "login") || same(said, n, "sign in") || same(said, n, "signin") || same(said, n, "log on") || same(said, n, "my account")) return 0;
  if (same(said, n, "log out") || same(said, n, "logout") || same(said, n, "sign out") || same(said, n, "signout") || same(said, n, "log off")) return 1;
  if (same(said, n, "sign up") || same(said, n, "signup") || same(said, n, "register") || same(said, n, "create account") || same(said, n, "create an account") || same(said, n, "join") || same(said, n, "join now")) return 2;
  return -1;
}
function linkDone(): void {
  if (link) { const k = account(); if (k >= 0 && !load<i32>(acct + k * 4)) store<i32>(acct + k * 4, link); }
  link = 0; pendLen = 0; saidLen = 0;
}
function low(p: usize, n: i32): void { for (let i = 0; i < n; i++) { const c = load<u8>(p + i); if (c >= 65 && c <= 90) store<u8>(p + i, c + 32); } }
function has(p: usize, n: i32, s: string): bool { for (let i = 0; i + s.length <= n; i++) if (same(p + i, s.length, s)) return true; return false; }
function formTag(): void {
  if (name("/form")) {
    if (inForm && fFieldLen && fActLen && fScore > score) {
      score = fScore; actLen = fActLen; hiddenLen = fHiddenLen; fieldLen = fFieldLen; labelLen = fLabelLen;
      memory.copy(act, fAct, actLen); memory.copy(hidden, fHidden, hiddenLen); memory.copy(field, fField, fieldLen); memory.copy(label, fLabel, labelLen);
    }
    inForm = false; return;
  }
  if (name("form")) {
    fActLen = fHiddenLen = fFieldLen = fLabelLen = fScore = 0; inForm = true;
    let h = attr("method", tlen); if (h >= 0) { low(tag + h, attrLen); if (same(tag + h, attrLen, "post")) { inForm = false; return; } }
    h = attr("role", tlen); if (h >= 0 && same(tag + h, attrLen, "search")) fScore = 2;
    h = attr("action", tlen); fActLen = h >= 0 && attrLen ? fullUrl(tag + h, attrLen) : 0;
    if (fActLen) memory.copy(fAct, tag2, fActLen);
    else { while (fActLen < hereLen && load<u8>(here + fActLen) != 63 && load<u8>(here + fActLen) != 35) fActLen++; memory.copy(fAct, here, fActLen); }
    return;
  }
  // <input> or <textarea>
  let h = attr("type", tlen), kind = 1;           // 1 text, 2 search, 3 hidden, 0 something else
  if (h >= 0) { low(tag + h, attrLen); kind = same(tag + h, attrLen, "text") ? 1 : same(tag + h, attrLen, "search") ? 2 : same(tag + h, attrLen, "hidden") ? 3 : 0;
    if (same(tag + h, attrLen, "password")) passwordBox = true; }
  if (!inForm || !kind) return;
  h = attr("name", tlen); if (h < 0 || !attrLen || attrLen > 40) return;
  const nm = tag + h, nn = attrLen;
  if (kind == 3) {
    const v = attr("value", tlen); if (v < 0 || fHiddenLen + nn + attrLen * 3 + 2 > URL - 60) return;
    store<u8>(fHidden + fHiddenLen++, 38); memory.copy(fHidden + fHiddenLen, nm, nn); fHiddenLen += nn; store<u8>(fHidden + fHiddenLen++, 61);
    const keep = wantLen, e = addWords(0, tag + v, attrLen); memory.copy(fHidden + fHiddenLen, want, e); fHiddenLen += e; wantLen = keep; return;
  }
  let points = kind == 2 ? 4 : 1;
  if (same(nm, nn, "q") || same(nm, nn, "query") || same(nm, nn, "s") || same(nm, nn, "k") || same(nm, nn, "p") || same(nm, nn, "wd") || same(nm, nn, "keyword") || has(nm, nn, "search")) points += 3;
  if (has(nm, nn, "mail") || has(nm, nn, "user") || has(nm, nn, "phone") || has(nm, nn, "zip")) return;
  if (fFieldLen && points <= fScore) return;
  fScore += points; fFieldLen = nn; memory.copy(fField, nm, nn);
  h = attr("placeholder", tlen); if (h < 0 || !attrLen) h = attr("aria-label", tlen);
  fLabelLen = 0; if (h >= 0) while (fLabelLen < min(attrLen, 26)) { const c = load<u8>(tag + h + fLabelLen); if (c == 38 || c == 60) break; store<u8>(fLabel + fLabelLen++, c); }
}
function name(s: string): bool { return same(tag, nameLen, s); }
let nameLen = 0;
let arrow = false, oops = false;
function voteArrow(): bool { const h = attr("class", tlen); return h >= 0 && starts(tag + h, attrLen, "votearrow"); }
function endTag(): void {
  nameLen = 0; while (nameLen < tlen && load<u8>(tag + nameLen) > 32 && !(nameLen && load<u8>(tag + nameLen) == 47)) nameLen++;
  for (let i = 0; i < nameLen; i++) { const c = load<u8>(tag + i); if (c >= 65 && c <= 90) store<u8>(tag + i, c + 32); }
  if (skip) {
    if ((skip == 1 && name("/script")) || (skip == 2 && name("/style")) || (skip == 3 && name("/svg")) || (skip == 4 && name("/template")) || (skip == 5 && name("/select"))) skip = 0;
    return;
  }
  const c = nameLen ? load<u8>(tag) : 0, d = nameLen > 1 ? load<u8>(tag + 1) : 0;
  if (name("script")) skip = 1; else if (name("style")) skip = 2;
  else if (name("svg")) { if (load<u8>(tag + tlen - 1) != 47) skip = 3; } else if (name("template")) skip = 4;
  else if (name("select")) { flush(); skip = 5; }               // long lists to pick from can't be used here
  else if (name("form") || name("/form") || name("input") || name("textarea")) { if (name("form")) line(false); formTag(); }
  else if (name("title")) { if (!titleLen) inTitle = true; else skip = 0; } else if (name("/title")) inTitle = false;
  else if (name("a")) {
    if (wlen && load<u16>(wmark + (wlen - 1) * 2)) flush();      // two links in a row: keep a space between them
    linkDone(); const h = attr("href", tlen);
    if (h >= 0) { const n = attrLen, news = starts(here, hereLen, "https://news.ycombinator.com");
      // on Hacker News, keep only the story and comment links, so the arrows jump from story to story
      if (!(news && (plain || starts(tag + h, n, "vote") || starts(tag + h, n, "user") || starts(tag + h, n, "hide") || starts(tag + h, n, "from")))) pendLen = fullUrl(tag + h, n); }
    plain = false;
  } else if (name("/a")) linkDone();
  else if (name("span")) { const h = attr("class", tlen); if (h >= 0 && same(tag + h, attrLen, "age")) plain = true; if (h >= 0 && same(tag + h, attrLen, "link-text")) resultEnd = true; }
  else if (name("tr") && resultEnd) { resultEnd = false; line(true); }   // an empty line between search results
  else if (name("div") && voteArrow()) arrow = true;             // tiny upvote pictures shouldn't start a new line
  else if (name("/div") && arrow) arrow = false;
  else if (name("td") || name("th") || name("option") || name("button")) flush();
  else if (name("li")) { line(false); bullet = true; }
  else if (c == 104 && d >= 49 && d <= 54 && nameLen == 2) { line(true); head = true; }
  else if (c == 47 && d == 104 && nameLen == 3 && load<u8>(tag + 2) >= 49 && load<u8>(tag + 2) <= 54) { flush(); head = false; line(true); }
  else if (name("p") || name("/p") || name("pre") || name("blockquote") || name("/table") || name("/ul")) line(true);
  else if (name("br") || name("br/") || name("div") || name("/div") || name("tr") || name("section") || name("article") || name("header") || name("footer") ||
    name("nav") || name("main") || name("ul") || name("ol") || name("/li") || name("dt") || name("dd") || name("hr") || name("/pre")) line(false);
}
function page(c: i32): void {
  if (firstLine) { if (c == 10) firstLine = false; else if (hereLen < URL) store<u8>(here + hereLen++, <u8>c); return; }
  if (state == 1) {                               // inside <...>
    if (skip && c == 60) { tlen = 0; return; }
    if (!skip && tlen > 2 && load<u8>(tag) == 33 && load<u8>(tag + 1) == 45) {   // <!-- a comment -->
      if (c == 62 && quote == 2) { state = 0; quote = 0; } else quote = c == 45 ? min(quote + 1, 2) : 0;
      return;
    }
    if (!skip && quote) { if (c == quote) quote = 0; }
    else if (!skip && (c == 34 || c == 39) && tlen && load<u8>(tag + min(tlen, 1024) - 1) == 61) quote = c;
    else if (c == 62) { state = 0; quote = 0; endTag(); return; }
    if (tlen < 1024) store<u8>(tag + tlen++, <u8>c);
  } else if (c == 60) { state = 1; tlen = 0; quote = 0; }
  else if (skip) return;
  else if (state == 2) {                          // inside &name;
    if (c == 59) { state = 0; entity(); }
    else if (c <= 32 || elen == 10) { state = 0; letter(38); for (let i = 0; i < elen; i++) letter(load<u8>(ent + i)); letter(c); }
    else store<u8>(ent + elen++, <u8>c);
  } else if (c == 38) { state = 2; elen = 0; }
  else letter(c);
}
function entity(): void {
  let v = 0;
  if (load<u8>(ent) == 35) {
    const hex = (load<u8>(ent + 1) | 32) == 120;
    for (let i = hex ? 2 : 1; i < elen; i++) { const d = <i32>load<u8>(ent + i); v = hex ? v * 16 + (d > 57 ? (d | 32) - 87 : d - 48) : v * 10 + d - 48; }
  } else v = same(ent, elen, "amp") ? 38 : same(ent, elen, "lt") ? 60 : same(ent, elen, "gt") ? 62 : same(ent, elen, "quot") ? 34 : same(ent, elen, "apos") ? 39 :
    same(ent, elen, "rsquo") || same(ent, elen, "lsquo") ? 39 : same(ent, elen, "ldquo") || same(ent, elen, "rdquo") ? 34 :
    same(ent, elen, "mdash") || same(ent, elen, "ndash") ? 45 : same(ent, elen, "hellip") ? 8230 : same(ent, elen, "copy") ? 169 : 32;
  if (v == 8217 || v == 8216) v = 39; else if (v == 8220 || v == 8221) v = 34; else if (v == 8211 || v == 8212) v = 45;
  if (v == 8230) { letter(46); letter(46); letter(46); } else if (v == 169) { letter(40); letter(99); letter(41); } else letter(v == 160 ? 32 : v);
}

// ---- a page on the screen ----
function lastTop(): i32 { return max(0, rows - VIEW); }
function hit(): bool { return typing > 1 && fRow >= 0; }
function drawPage(): void {
  style(32); clear(); style(3); put(32); const t = min(titleLen ? titleLen : hereLen, 40); show(titleLen ? title : here, t); titleShown = t + 1;
  if (!hereLen) status("ON", !oops); else if (oops) status("PROBLEM", false);
  else if (ready) status("READY TO SEARCH", true); else if (actLen) status("NEEDS A BIG BROWSER", false); else status("NO SEARCH HERE", false);
  if (typing == 1) box("Go to", typed, typedLen, true); else { style(2); put(32); show(here, min(hereLen, W - 2)); style(0); put(10); }
  if (actLen) { if (focus == 1 || len) box("", buf, len, focus == 1); else { style(2); put(32); pageLabel(); print(": (press Up at the top to type here)\n"); style(0); } }
  else { style(2); print(hereLen ? " Ctrl+L types an address, or words to search the web\n" : "\n"); style(0); }
  style(2); print(" Accounts:"); style(0); let any = false;
  for (let i = 0; i < 3; i++) if (load<i32>(acct + i * 4)) { print("  "); style(focus == i + 2 ? 1 : 4); print(i == 0 ? "Sign in" : i == 1 ? "Sign out" : "Create account"); style(0); any = true; }
  if (!any) { style(2); print(passwordBox ? (usb ? "  sign-in form. That needs a bigger browser" : "  sign-in form. Ctrl+O opens it in Firefox") : "  none on this page"); style(0); }
  put(10); rule();
  for (let r = 0; r < VIEW; r++) {
    put(10); if (scroll + r >= rows) continue;
    const row = scroll + r, at = row * WIDE;
    let n = W - 1; while (n && load<u8>(text + at + n - 1) == 32) n--;
    for (let i = 0; i < n; i++) {
      const m = load<u16>(mark + (at + i) * 2), found = hit() && row == fRow && i >= fCol && i < fCol + typedLen;
      style(found ? 1 : !m ? 0 : focus == 0 && m == sel ? 1 : m == HEAD ? 3 : 4); put(load<u8>(text + at + i));
    }
  }
  put(10); rule(); put(10); style(2);
  if (typing > 1) { style(3); print(typing == 2 ? " Find: " : " Jump to link: "); show(typed, min(typedLen, 30)); put(95); style(2); print(fRow < 0 && typedLen ? "  not found" : typing == 2 ? "  Enter next  Esc stop" : "  Enter open  Esc stop"); }
  else if (msg == 1) print(usb ? " Opened NetSurf." : " Opened in Firefox."); else if (msg == 2) print(usb ? " Couldn't open NetSurf." : " Couldn't open Firefox."); else if (msg == 3) print(" Bookmarked."); else if (msg == 4) print(" Bookmark removed."); else if (msg == 5) print(" Signing in needs Firefox. Press Ctrl+O to open it there.");
  else if (sel && !focus) { print(" Enter: "); const a = load<i32>(urlAt + sel * 4); show(urls + a, min(load<i32>(urlAt + sel * 4 + 4) - a, W - 9)); }
  else print(" ^L go to  ^F find  ^D bookmark  Left back  Esc menu");
  style(0);
}
function seen(l: i32): bool { const r = load<i32>(linkRow + l * 4); return r >= scroll && r < scroll + VIEW; }
function upTop(): void { for (let i = 2; i >= 0; i--) if (load<i32>(acct + i * 4)) { focus = i + 2; return; } if (actLen) focus = 1; }
function move(down: bool): void {
  if (focus) {                                    // between the search box, the account links and the page
    if (down) { for (let i = focus - 1; i < 3; i++) if (load<i32>(acct + i * 4)) { focus = i + 2; return; } focus = 0; if (!sel) move(true); }
    else { for (let i = focus - 3; i >= 0; i--) if (load<i32>(acct + i * 4)) { focus = i + 2; return; } if (actLen) focus = 1; }
    return;
  }
  if (down) {
    for (let l = sel + 1; l <= links; l++) if (seen(l)) { sel = l; return; }
    scroll = min(scroll + 4, lastTop());
    for (let l = sel + 1; l <= links; l++) if (seen(l)) { sel = l; return; }
  } else {
    if (!sel) { if (!scroll) { upTop(); return; } sel = links + 1; }
    for (let l = sel - 1; l > 0; l--) if (seen(l)) { sel = l; return; }
    if (!scroll) { sel = 0; upTop(); return; }
    scroll = max(scroll - 4, 0);
    for (let l = sel - 1; l > 0; l--) if (seen(l)) { sel = l; return; }
  }
  if (sel > links || !seen(sel)) sel = 0;
}
function jump(to: i32): void { scroll = max(0, min(to, lastTop())); if (sel && !seen(sel)) sel = 0; }
function lower(c: i32): i32 { return c >= 65 && c <= 90 ? c + 32 : c; }
function search(row: i32, c0: i32, inLinks: bool): void {  // looks for the typed letters, starting there and going around once
  fRow = -1; if (!typedLen) return;
  for (let k = 0; k <= rows; k++) {
    const r = (row + k) % rows;
    for (let i = k ? 1 : c0; i + typedLen < W; i++) {
      let j = 0; while (j < typedLen && lower(load<u8>(text + r * WIDE + i + j)) == lower(load<u8>(typed + j))) j++;
      if (j < typedLen) continue;
      const m = load<u16>(mark + (r * WIDE + i) * 2); if (inLinks && (!m || m == HEAD)) continue;
      fRow = r; fCol = i; if (inLinks) sel = m;
      if (r < scroll || r >= scroll + VIEW) scroll = max(0, min(r - 5, lastTop()));
      return;
    }
  }
}
function startTyping(kind: i32): void { typing = kind; typedLen = 0; fRow = -1; msg = 0; }
function typeKey(c: i32): void {                  // keys while an address, find or jump box is open
  if (c == ESC || c == 3) typing = 0;
  else if (c == 13) {
    if (typing == 1) { typing = 0; if (typedLen) { memory.copy(lines, typed, typedLen); browse(lines, typedLen); return; } }
    else if (typing == 2) search(max(fRow, 0), fRow < 0 ? 1 : fCol + 1, false);
    else { typing = 0; if (fRow >= 0) { enter(); return; } }
  } else if (c == DOWN && typing > 1) search(max(fRow, 0), fRow < 0 ? 1 : fCol + 1, typing == 3);
  else {
    if (c == 8) { if (typedLen) typedLen--; if (!typedLen && typing == 3) typing = 0; } else if (c >= 32 && c < 127 && typedLen < (typing == 1 ? 190 : 40)) store<u8>(typed + typedLen++, <u8>c); else return;
    if (typing > 1) search(fRow < 0 ? scroll : fRow, fRow < 0 ? 1 : fCol, typing == 3);
  }
  draw();
}
function pageKey(c: i32): void {
  if (typing) { typeKey(c); return; }
  msg = 0;
  if (c == ESC) { go(MENU); return; }
  if (c == 12) startTyping(1); else if (c == 6) startTyping(2);
  else if (c == 4) { if (hereLen) { bookmark(); return; } }
  else if (c == 15) {
    if (focus > 1) { const l = load<i32>(acct + (focus - 2) * 4), a = load<i32>(urlAt + l * 4); outside(urls + a, load<i32>(urlAt + l * 4 + 4) - a); }
    else if (hereLen) outside(here, hereLen); return;
  }
  else if (c == DOWN || c == 9) move(true); else if (c == UP) move(false);
  else if (c == PGDN) { focus = 0; jump(scroll + VIEW - 2); } else if (c == PGUP) { focus = 0; jump(scroll - VIEW + 2); }
  else if (c == HOME) jump(0); else if (c == END) { focus = 0; jump(rows); }
  else if (focus == 1 && (c != LEFT || len) && (c != 8 || len)) {
    if (c == 13) { if (len) siteSearch(); return; }
    if (!edit(c)) return;
  }
  else if (c == LEFT || c == 8) { back(); return; } else if (c == RIGHT) { forward(); return; }
  else if (c == 13) { enter(); return; }
  else if (c == 32) jump(scroll + VIEW - 2);
  else if (c > 32 && c < 127 && links) { startTyping(3); typeKey(c); return; } else return;
  draw();
}
function bookmark(): void {
  for (let i = 0; i < nbooks; i++) if (load<i32>(books + i * SLOT) == hereLen && memory.compare(books + i * SLOT + 8, here, hereLen) == 0) { nbooks = drop(books, nbooks, i); msg = 4; saveBooks(); draw(); return; }
  nbooks = put1(books, nbooks); msg = 3; store<u8>(tick + 11, 1); saveBooks(); draw();
}
function siteSearch(): void {                     // sends your words through the page's own search box
  let k = min(actLen, URL - 80); memory.copy(want, act, k);
  let q = false; for (let i = 0; i < k; i++) if (load<u8>(want + i) == 63) q = true;
  store<u8>(want + k++, q ? 38 : 63);
  if (hiddenLen && k + hiddenLen < URL - 60) { memory.copy(want + k, hidden + 1, hiddenLen - 1); k += hiddenLen - 1; store<u8>(want + k++, 38); }
  memory.copy(want + k, field, fieldLen); k += fieldLen; store<u8>(want + k++, 61);
  k = addWords(k, buf, len); store<u8>(tick + 9, 1); save();
  openUrl(want, k, true);
}
function openUrl(p: usize, n: i32, remember: bool): void {
  const a = appFor(p, n); if (a >= 0) { openApp(a); return; }
  wantLen = min(n, URL - 1); memory.copy(want, p, wantLen);
  if (remember) {
    if (histAt == 15) { memory.copy(hist, hist + URL, 6000); memory.copy(histLen, histLen + 4, 60); histAt--; }
    histAt++; hists = histAt + 1; memory.copy(hist + histAt * URL, want, wantLen); store<i32>(histLen + histAt * 4, wantLen);
  }
  style(32); clear(); style(3); print(" Opening "); show(want, min(wantLen, W - 11)); style(0); print("\n\n Ctrl+C cancels");
  pageReset(); hereLen = 0; oops = false; firstLine = true; waiting = 2; mode = PAGE; ask(2, want, wantLen);
}
function openText(s: string): void { openUrl(want, copy(want, s), true); }
function back(): void {
  if (!hereLen && histAt >= 0) histAt++;          // from an answer, back means the page before it
  if (histAt < 1) { go(MENU); return; }
  histAt--; openUrl(hist + histAt * URL, load<i32>(histLen + histAt * 4), false);
}
function forward(): void { if (histAt + 1 < hists) { histAt++; openUrl(hist + histAt * URL, load<i32>(histLen + histAt * 4), false); } }
function browse(p: usize, n: i32): void {         // an address, or words to search for
  while (n && load<u8>(p) == 32) { p++; n--; }
  while (n && load<u8>(p + n - 1) == 32) n--;
  if (!n) return;
  let dot = false, gap = false;
  for (let i = 0; i < n; i++) { const c = load<u8>(p + i); if (c == 46 && i && i < n - 1) dot = true; if (c == 32) gap = true; }
  if ((dot && !gap) || starts(p, n, "localhost")) { memory.copy(want, p, n); openUrl(want, n, true); return; }
  webSearch(p, n);
}
function webSearch(p: usize, n: i32): void { openUrl(want, addWords(copy(want, "https://lite.duckduckgo.com/lite/?q="), p, n), true); }
function hexd(n: i32): i32 { return n < 10 ? 48 + n : 55 + n; }
// ---- the chat: one window, your message box at the bottom ----
const LOG = 24000, CMAX = 600, CL = 1600;         // letters kept, longest message, most lines on record
const chatLog = memory.data(24400), cbuf = memory.data(640), sheet = memory.data(8192), sheetInk = memory.data(8192);
const cAt = memory.data(6400), cLen = memory.data(1600), cKind = memory.data(1600);   // each line: where it starts, how long, what it is
let logLen = 0, clen = 0, chatWith = 0, picked = false, hasMini = false, hasClaude = false, reached = true, first2 = 0, fromMenu = false;
let onStick = false, back2 = 0, cLines = 0, shown = 0, answerAt = 0, dots = 0, bad = false;
// In the log each message starts with a mark: 1 you, 2 MiniMax, 3 Claude, 4 a problem, 5 a note
function openChat(): void {
  fromMenu = mode == MENU; mode = CHAT; back2 = 0; hasMini = hasClaude = false; draw(); waiting = 18; ask(18, cbuf, 0);
}
function add(c: i32): void {
  if (logLen >= LOG) {                            // full: forget the oldest messages
    let cut = 6000; while (cut < logLen && load<u8>(chatLog + cut) > 5) cut++;
    memory.copy(chatLog, chatLog + cut, logLen - cut); logLen -= cut; answerAt = max(0, answerAt - cut); shown = max(0, shown - cut);
  }
  store<u8>(chatLog + logLen++, <u8>c);
}
function addText(kind: i32, s: string): void { add(kind); for (let i = 0; i < s.length; i++) add(s.charCodeAt(i)); }
function chatFeed(c: i32): void { if (c == 1) bad = true; else if (c == 10 || (c >= 32 && c < 127)) add(c); }
function send(): void {
  while (clen && load<u8>(cbuf + clen - 1) == 32) clen--;
  if (!clen) return;
  if (same(cbuf, clen, "exit") || same(cbuf, clen, "quit")) { clen = 0; leaveChat(); return; }
  add(1); for (let i = 0; i < clen; i++) add(load<u8>(cbuf + i));
  shown = logLen; answerAt = logLen; add(2 + chatWith); bad = false; back2 = 0; dots = 0; did(3);
  store<u8>(sheet, chatWith ? 99 : 109); memory.copy(sheet + 1, cbuf, clen); const n = clen + 1; clen = 0;
  memory.copy(text2, sheet, n); waiting = 4; drawChat(); ask(4, text2, n);
}
function chatDone(problem: i32): void {
  while (logLen > answerAt + 1 && load<u8>(chatLog + logLen - 1) <= 32) logLen--;
  if (problem || logLen == answerAt + 1) {
    logLen = answerAt; addText(4, problem == 6 ? "Stopped." : problem == 7 ? "The chat only works in the KolibriOS version for now." :
      problem == 8 ? "The stick stopped answering, so the chat can't use your key. I keep looking for it. If nothing happens, restart." :
      problem ? "Can't reach the Xubuntu helper. Open maddis-os from its icon." : "No answer came back. Try again."); shown = logLen; if (problem == 2 || problem == 8) reached = false;
  } else if (bad) { store<u8>(chatLog + answerAt, 4); shown = logLen; }
  else { reached = true; shown = answerAt + 1; }  // the answer types itself out, see step()
  draw();
}
export function moving(): i32 { return mode == CHAT && (waiting == 4 || shown < logLen) ? 1 : 0; }   // does the screen need step()?
export function step(): void {                    // about 25 times a second, only while something moves
  if (!moving()) return;
  if (waiting == 4) dots++; else shown = min(logLen, shown + max(3, (logLen - answerAt) / 70));
  drawChat();
}
function chatScroll(n: i32): void { back2 = max(0, back2 + n); drawChat(); }
function leaveChat(): void { if (fromMenu) go(MENU); else openShell(); }
function chatKey(c: i32): void {
  if (shown < logLen) { shown = logLen; if (c == 13 || c == ESC || c == 32) { drawChat(); return; } }   // a key shows the whole answer at once
  if (c == ESC) { leaveChat(); return; }
  if (c == 9) { chatWith ^= 1; picked = true; }
  else if (c == 14) { logLen = shown = back2 = 0; waiting = 14; ask(14, cbuf, 0); return; }
  else if (c == 13) { send(); return; }
  else if (c == UP) back2 += 2; else if (c == DOWN) back2 = max(0, back2 - 2);
  else if (c == PGUP) back2 += H - 10; else if (c == PGDN) back2 = max(0, back2 - H + 10); else if (c == END) back2 = 0;
  else if (c == 3) clen = 0; else if (c == 8) { if (clen) clen--; }
  else if (c >= 32 && c < 127 && clen < CMAX) { store<u8>(cbuf + clen++, <u8>c); back2 = 0; } else return;
  drawChat();
}
// The screen is put together on a sheet first, then shown all at once.
function dot(x: i32, y: i32, c: i32, k: i32): void { if (x >= 0 && x < W && y >= 0 && y < H) { store<u8>(sheet + y * W + x, <u8>c); store<u8>(sheetInk + y * W + x, <u8>k); } }
function say(x: i32, y: i32, s: string, k: i32): i32 { for (let i = 0; i < s.length; i++) dot(x + i, y, s.charCodeAt(i), k); return x + s.length; }
function newLine(at: i32, n: i32, k: i32): void { if (cLines == CL) return; store<i32>(cAt + cLines * 4, at); store<u8>(cLen + cLines, <u8>n); store<u8>(cKind + cLines++, <u8>k); }
// line kinds: 0 empty, 1 name of you, 2 MiniMax, 3 Claude, 6 your words, 7 answer, 8 code, 9 problem, 10 thinking
function wrap(w: i32): void {                     // cuts the whole chat into lines that fit
  cLines = 0; let i = 0;
  while (i < shown || (waiting == 4 && i < logLen)) {
    const who = <i32>load<u8>(chatLog + i++); if (cLines) newLine(0, 0, 0); if (cLines > CL - 400) cLines = 0;
    if (who < 4) newLine(0, 0, who);
    if (waiting == 4 && i >= logLen) { newLine(0, 0, 10); break; }
    let code = false;
    while (i < shown && load<u8>(chatLog + i) > 5) {
      let e = i; while (e < shown && load<u8>(chatLog + e) > 5 && load<u8>(chatLog + e) != 10) e++;
      if (who < 4 && e - i >= 3 && load<u8>(chatLog + i) == 96 && load<u8>(chatLog + i + 1) == 96 && load<u8>(chatLog + i + 2) == 96) { code = !code; if (cLines && load<u8>(cKind + cLines - 1) != 0) newLine(0, 0, 0); i = e; if (i < shown && load<u8>(chatLog + i) == 10) i++; continue; }
      const k = who == 1 ? 6 : who == 4 ? 9 : code ? 8 : 7, room = code ? w - 2 : w;
      if (e == i) newLine(i, 0, k == 7 ? 0 : k);
      while (i < e) {
        let n = min(e - i, room);
        if (i + n < e && !code) { let b = n; while (b > room / 3 && load<u8>(chatLog + i + b) != 32) b--; if (load<u8>(chatLog + i + b) == 32) n = b; }
        newLine(i, n, k); i += n; if (!code) while (i < e && load<u8>(chatLog + i) == 32) i++;
      }
      if (i < shown && load<u8>(chatLog + i) == 10) i++;
    }
  }
}
function drawChat(): void {
  const cw = min(W - 4, 92), x = (W - cw) / 2, wide = cw - 4;       // text column, centered on a wide screen
  memory.fill(sheet, 32, W * H); memory.fill(sheetInk, 0, W * H);
  // top bar
  say(x, 0, "maddis-os", 4); say(x + 9, 0, "  /  ", 2); say(x + 14, 0, "chat", 3);
  const name = chatWith ? "Claude" : "MiniMax", on = chatWith ? hasClaude : hasMini, word = !reached ? "offline" : on ? "ready" : "no key";
  let at = x + cw - name.length - word.length - 5; at = say(at, 0, name, 3); dot(at + 2, 0, DOT, reached && on ? 4 : 7); say(at + 4, 0, word, 2);
  for (let i = 0; i < cw; i++) dot(x + i, 1, LINE, 6);
  // message box, taller for longer messages
  const inner = cw - 6, tall = min(4, clen / inner + 1), boxTop = H - 4 - tall + 1, from = max(0, clen / inner - tall + 1) * inner;
  for (let i = 1; i < cw - 1; i++) { dot(x + i, boxTop, LINE, 6); dot(x + i, H - 2, LINE, 6); }
  dot(x, boxTop, 130, 6); dot(x + cw - 1, boxTop, 131, 6); dot(x, H - 2, 132, 6); dot(x + cw - 1, H - 2, 133, 6);
  for (let r = 0; r < tall; r++) { dot(x, boxTop + 1 + r, SIDE, 6); dot(x + cw - 1, boxTop + 1 + r, SIDE, 6); }
  if (waiting == 4) say(x + 2, boxTop + 1, "Ctrl+C stops it", 2);
  else {
    for (let i = from; i < clen; i++) dot(x + 2 + (i - from) % inner, boxTop + 1 + (i - from) / inner, load<u8>(cbuf + i), 3);
    dot(x + 2 + (clen - from) % inner, boxTop + 1 + (clen - from) / inner, CARET, 4);
    if (!clen) say(x + 4, boxTop + 1, "Type a message...", 2);
  }
  say(x + 1, H - 1, "Enter", 0); say(x + 7, H - 1, "send", 2); say(x + 14, H - 1, "Tab", 0); say(x + 18, H - 1, chatWith ? "use MiniMax" : "use Claude", 2);
  say(x + 32, H - 1, "Ctrl+N", 0); say(x + 39, H - 1, "new", 2); say(x + 45, H - 1, "Esc", 0); say(x + 49, H - 1, "back", 2);
  // the talk
  const rowsHere = boxTop - 4; wrap(wide);
  if (!cLines) {
    const m = 2 + rowsHere / 2 - 1;
    say((W - 13) / 2, m, "Ask anything.", 3);
    if (onStick) say((W - 44) / 2, m + 2, "The stick didn't open. Restart to try again.", 2);
    else if (!reached) say((W - 41) / 2, m + 2, "The Xubuntu helper isn't running right now", 2);
    else if (!on) say((W - 48) / 2, m + 2, "Add a key once in Xubuntu: bash xubuntu/key.sh", 2);
    else say((W - 39) / 2, m + 2, "It remembers until you quit maddis-os.", 2);
  }
  back2 = max(0, min(back2, cLines - rowsHere)); const first = max(0, cLines - rowsHere - back2);
  for (let r = 0; r < rowsHere && first + r < cLines; r++) {
    const l = first + r, y = 3 + r, k = <i32>load<u8>(cKind + l), p = chatLog + load<i32>(cAt + l * 4), n = <i32>load<u8>(cLen + l);
    if (k == 1 || k == 6) dot(x, y, BAR, 4);
    if (k == 1) say(x + 2, y, "you", 2); else if (k == 2) say(x + 2, y, "minimax", 4); else if (k == 3) say(x + 2, y, "claude", 4);
    else if (k == 10) { for (let i = 0; i < 3; i++) dot(x + 2 + i * 2, y, DOT, (dots / 2) % 4 > i ? 4 : 6); say(x + 9, y, "thinking", 2); }
    else {
      if (k == 9) dot(x, y, BAR, 7);
      if (k == 8) for (let i = 0; i < wide; i++) dot(x + 2 + i, y, 32, 5);
      for (let i = 0; i < n; i++) dot(x + (k == 8 ? 3 : 2) + i, y, load<u8>(p + i), k == 6 ? 3 : k == 8 ? 5 : 0);
    }
  }
  if (back2) say(x + cw - 12, boxTop - 1, " more below ", 1);
  style(32); clear(); let ink = -1;
  for (let i = 0; i < W * H; i++) { const k = <i32>load<u8>(sheetInk + i); if (k != ink) { style(k); ink = k; } put(load<u8>(sheet + i)); }
  style(0);
}

// Full screen: the page keeps its words, links and place, but the lines are cut again to fit the new width.
function refit(): void {
  flush(); const n = rows, spot = scroll; memory.copy(text2, text, n * WIDE); memory.copy(mark2, mark, n * WIDE * 2); memory.copy(soft2, soft, n);
  rows = 0; newRow(); for (let i = 1; i <= links; i++) store<i32>(linkRow + i * 4, -1);
  let top = 0;
  for (let r = 0; r < n; r++) {
    if (r && !load<u8>(soft2 + r)) { flush(); newRow(); }
    if (r == spot) { flush(); top = rows - 1; }
    const at = r * WIDE; let e = WIDE; while (e && load<u8>(text2 + at + e - 1) == 32) e--;
    for (let i = 1; i < e; i++) {
      const c = load<u8>(text2 + at + i); if (c == 32) { flush(); continue; }
      if (wlen == W - 4) flush();
      store<u8>(word + wlen, c); store<u16>(wmark + wlen * 2, load<u16>(mark2 + (at + i) * 2)); wlen++;
    }
    flush();
  }
  fRow = -1; scroll = max(0, min(top, lastTop())); if (sel && !seen(sel)) sel = 0;
}
export function size(w: i32, h: i32): void {      // the window changed: full screen on or off, or split
  const old = W; W = min(w, WIDE); H = h; VIEW = H - TOP - 2;
  if (mode == PAGE && W != old && waiting != 2) refit(); else if (mode == PAGE) scroll = max(0, min(scroll, lastTop()));
  if (!waiting && mode != SHELL) draw();
}
function note(s: string): void { for (let i = 0; i < s.length; i++) { const c = s.charCodeAt(i); if (c == 10) line(false); else letter(c); } line(false); }

// ---- the outside world talks to us here ----
export function feed(c: i32): void {              // one letter of what we asked for
  if (waiting == 2) page(c);
  else if (waiting == 4) chatFeed(c);
  else if (waiting == 18) { if (c == 109) hasMini = true; if (c == 99) hasClaude = true; }
  else if (waiting == 6) {
    if (got == 0 && c == 117) { usb = true; return; }      // u = started from the USB stick
    if (got == 0 && c >= 48 && c < 52) color = c - 48; else if (got == 1) startShell = c == 49 ? 1 : 0;
    else if (got > 1 && got < 2 + TICKS) store<u8>(tick + got - 2, c == 49 ? 1 : 0);
    else if (got == 2 + TICKS) startFull = c == 49 ? 1 : 0; else if (got == 3 + TICKS) song = c == 50 ? 1 : 0; else if (got == 4 + TICKS) stickFull = c == 48 ? 0 : 1;
    got++;
  } else if (waiting == 9) loadBook(c); else if (waiting != 7 && waiting != 10 && waiting != 21 && (waiting < 15 || waiting == 19 || waiting == 23 || waiting == 26 || (waiting == 16 && !first))) put(c);
}
let first = false;
function playFirst(): void { if (!song) return; waiting = 16; first = true; store<u8>(saved, 115); ask(16, saved, 1); }   // "s": only once per window
let inName = false;
function loadBook(c: i32): void {                 // one saved bookmark per line: address, space, title
  if (nbooks == BMAX) return;
  const b = books + nbooks * SLOT; if (!inName && c != 10 && load<i32>(b) == 0) store<i32>(b + 4, 0);
  if (c == 10) { inName = false; if (load<i32>(b)) nbooks++; if (nbooks < BMAX) store<i32>(books + nbooks * SLOT, 0); return; }
  if (!inName && c == 32) { inName = true; return; }
  const n = load<i32>(b + (inName ? 4 : 0)); if (n >= (inName ? 40 : ADDR)) return;
  store<u8>(b + 8 + (inName ? ADDR : 0) + <usize>n, <u8>c); store<i32>(b + (inName ? 4 : 0), n + 1);
}
function updateSays(p: i32): string {
  return p == 10 ? "You already have the newest one.\n" : p == 1 || p == 2 ? "Can't reach GitHub. Is the internet on?\n" : p == 9 ? "GitHub couldn't prove who it is. Check the date on this PC.\n" : p == 8 ? "Updates need the stick.\n" :
    p == 11 ? "Couldn't save it on the stick. The old one is still there.\n" : p == 12 ? "It's saved. Restart to use it.\n" : p == 6 ? "Cancelled.\n" : "No update found.\n";
}
export function done(problem: i32): void {        // everything has arrived, or it went wrong
  const was = waiting; waiting = 0;
  if (was == 6) { style(16 + color); store<u8>(tick, 1); waiting = 9; ask(9, buf, 0); return; }
  if (quiet && was == 9) { quiet = false; if (mode != SHELL && mode != PAGE) draw(); return; }
  if (was == 9) {                                 // settings and bookmarks are in: show the first screen
    if (startShell) openShell(); else draw();
    if (!started) { started = true; if (usb ? stickFull : startFull) { waiting = 15; first = true; store<u8>(saved, 115); ask(15, saved, 1); } else playFirst(); } return;
  }
  if (first) {                                    // and after it: full screen, then the song, without a word. Only once ever
    first = false; if (was == 16) { if (!problem) { song = 0; save(); } return; } if (was == 15) { if (mode != SHELL) draw(); playFirst(); } return;
  }
  if (was == 4) { chatDone(problem); return; }
  if (was == 18) { reached = !problem; onStick = problem == 8; if (!picked && !hasMini && hasClaude) chatWith = 1; if (first2) { const n = first2; first2 = 0; memory.copy(cbuf, buf + 4, n); clen = n; send(); } else draw(); return; }
  if (was == 7) { msg = problem ? 2 : 1; if (mode != SHELL) { draw(); return; } }
  if (was == 10) {                                // the web server started: this side becomes its terminal
    if (mode != SHELL) openShell();
    print(problem ? "couldn't start it. run the newest maddis-setup.sh first\n> " : "web server is on. visits show up here. type speed or stop\n> ");
    if (!problem) did(12); return;
  }
  if (was == 11) { if (problem) { pageReset(); hereLen = 0; mode = PAGE; titleLen = copy(title, "Split screen"); note("Split screen only works in the KolibriOS version."); draw(); return; } did(10); if (mode != SHELL) { draw(); return; } }
  if (was == 14) { draw(); return; }
  if (was == 24 || was == 25) { if (mode != SHELL) draw(); else print(problem ? "that only works from the USB stick\n> " : "> "); return; }
  if (was == 12 && problem) print(problem == 6 ? "cancelled\n" : "the web server isn't on. type serve first\n");
  if (was == 22) { if (mode == SHELL) print(problem ? "couldn't save it\n> " : "saved\n> "); return; }
  if (was == 21 && problem && mode != SHELL) { pageReset(); hereLen = 0; mode = PAGE; titleLen = copy(title, "NetSurf"); note("NetSurf isn't in this KolibriOS."); draw(); return; }
  if (was == 21 && mode == SHELL) print(problem ? "NetSurf isn't in this KolibriOS\n" : "opening NetSurf. the first time it downloads itself\n");
  if (was == 15) { if (problem) { if (mode == SHELL) print("full screen only works in the KolibriOS version\n"); } }
  if (was == 23 && problem) print(problem == 7 ? "only from the USB stick\n" : "beep is only for the USB stick. in the window, type music\n");
  if (was == 16 && mode != SHELL) { if (problem && problem != 14) { pageReset(); hereLen = 0; mode = PAGE; titleLen = copy(title, "Music"); note(problem == 2 ? "Can't reach the Xubuntu helper." : problem == 7 ? "Music only works in the KolibriOS version." : problem == 6 ? "Cancelled." : "No song yet. The README says how to add one."); } draw(); return; }
  if (was == 26) print(problem == 8 ? "that only works from the USB stick\n" : problem == 6 ? "cancelled\n" : problem ? "the stick has damage. in Xubuntu run:\nbash ~/kolibri-maddi-os/xubuntu/check.sh\n" : "all good\n");
  if (was == 16 && problem == 14) print("stopped\n"); else if (was == 16 && !(usb && !problem)) print(problem == 7 ? "music only works in the KolibriOS version\n" : problem == 2 ? "can't reach the Xubuntu helper\n" : problem == 8 ? "the song doesn't play from the stick yet\n" : problem ? "no song yet. the README says how to add one\n" : "playing. type music again to stop it\n");
  if (was == 17) print(problem ? "nothing is playing\n" : "stopped\n");
  if (was == 13) print(problem ? "it wasn't on\n" : "web server is off\n");
  if (was == 2) {
    flush(); if ((problem || same(title, titleLen, "Something went wrong"))) oops = true;
    if (problem) {
      pageReset(); oops = true; titleLen = copy(title, "Something went wrong");
      if (!hereLen) { memory.copy(here, want, wantLen); hereLen = wantLen; }
      note(problem == 1 ? "Can't find that site, or there's no internet." : problem == 2 ? "Can't connect." : problem == 3 ? "The site sent back an error." :
        problem == 8 ? "The stick stopped answering, and secure sites (https) need it.\nI keep looking for it. If nothing happens, restart." :
        problem == 9 ? "That site can't prove who it is, so I won't open it.\nIf every site says this, check the date on this PC." :
        problem == 4 ? "That site needs https, and the Xubuntu helper isn't answering.\nOpen maddis-os from its Xubuntu icon." :
        problem == 6 ? "Cancelled." : "This only works in the KolibriOS version for now.");
    } else {
      while (rows > 1 && !col) { rows--; let e = true; for (let i = 0; i < W; i++) if (load<u8>(text + (rows - 1) * WIDE + i) != 32) e = false; if (!e) break; }
      if (rows == 1 && !links && !col) note("This page has no text I can read. It's probably an app that needs a big browser.");
      if (starts(here, hereLen, "https://news.ycombinator.com")) { if (links) did(1); }
      else if (links && (starts(here, hereLen, "https://claude.com") || starts(here, hereLen, "https://www.claude.com"))) did(2);
    }
    ready = actLen > 0 && appFor(act, actLen) != 1 && appFor(act, actLen) != 3; focus = ready ? 1 : 0;
    if (!oops) nvisits = put1(visits, nvisits);
    draw(); return;
  }
  if (mode != SHELL) { if (was == 3) { pageReset(); hereLen = 0; mode = PAGE; titleLen = copy(title, "Update"); note(problem ? updateSays(problem) : "Opening it."); } draw(); return; }
  if (was == 3 && problem) print(updateSays(problem));
  if (was == 1 && problem) print("can't list your apps\n");
  if (was == 7) print(problem ? "couldn't open it\n" : "opened\n");
  print("> ");
}
let quiet = false;
export function refresh(): void {                 // the other side changed the settings or bookmarks
  if (waiting) return; quiet = started = true; got = 0; nbooks = 0; memory.fill(books, 0, 8); waiting = 6; ask(6, buf, 0);
}
export function local(): void { openText("http://localhost:8080/"); }
export function visit(n: i32, a: i32, b: i32, c: i32, d: i32, more: i32): void {   // someone opened our web page
  if (mode != SHELL || waiting) return;
  for (let i = 0; i < len + 2; i++) put(8);
  if (more) { style(2); print("... and "); num(more); print(" more visits\n"); }
  style(3); print("visitor "); num(n); print(": "); num(a); put(46); num(b); put(46); num(c); put(46); num(d); print(" got the page\n"); style(0);
  print("> "); show(buf, len);
}
export function event(n: i32): void { did(n); if (mode == LIST) draw(); }   // 5 copied, 6 pasted

// ---- keys and clicks ----
function enter(): void {
  if (mode == MENU) {
    if (pick == 0) openType(); else if (pick == 1) openText("https://news.ycombinator.com/");
    else if (pick < 4) openApp(pick - 2); else if (pick == 4) openChat(); else if (pick == 5) go(BOOK); else if (pick == 6) { waiting = 11; ask(11, buf, 0); }
    else if (pick == 7) { waiting = 10; ask(10, buf, 0); } else if (pick == 8) go(LIST); else if (pick == 9) go(SETTINGS);
    else if (pick == 10) openShell(); else if (pick == 11) { waiting = 21; ask(21, buf, 0); } else if (pick == 12) { waiting = 22; ask(22, buf, 0); } else if (pick == 14) { store<u8>(buf, 112); waiting = 16; ask(16, buf, 1); } else if (pick == 15) { waiting = 24; ask(24, buf, 0); } else { clear(); print("\n Looking for a new version..."); waiting = 3; ask(3, buf, 0); }
  } else if (mode == SETTINGS) {
    if (pick == 0) { color = (color + 1) % 4; style(16 + color); store<u8>(tick + 4, 1); save(); }
    else if (pick == 1) { startShell ^= 1; save(); }
    else if (pick == 2) { if (usb) stickFull ^= 1; else startFull ^= 1; save(); } else if (pick == 3) { song ^= 1; save(); }
    else if (pick == 4) { memory.fill(tick, 0, 16); store<u8>(tick, 1); save(); }
    else { go(MENU); return; }
    draw();
  } else if (mode == LIST) { store<u8>(tick + pick, load<u8>(tick + pick) ^ 1); save(); draw(); }
  else if (mode == BOOK) {
    if (pick >= count()) return; const b = pick < nbooks ? books + pick * SLOT : visits + (pick - nbooks) * SLOT;
    const n = load<i32>(b); memory.copy(want, b + 8, n); openUrl(want, n, true);
  } else if (mode == PAGE) {
    if (focus > 1) { msg = 5; draw(); return; }
    if (sel) { const a = load<i32>(urlAt + sel * 4); openUrl(urls + a, load<i32>(urlAt + sel * 4 + 4) - a, true); } }
}
function count(): i32 { return mode == MENU ? (usb ? MENUS : MENUS - 1) : mode == SETTINGS ? 6 : mode == LIST ? TICKS : mode == BOOK ? nbooks + nvisits : 0; }
export function key(c: i32): void {
  if (waiting) return;
  if (mode == SHELL) { shellKey(c); return; }
  if (mode == APP) { appKey(c); return; }
  if (mode == CHAT) { chatKey(c); return; }
  if (mode == PAGE) { pageKey(c); return; }
  if (mode == TYPE) {
    if (c == ESC || (c == 3 && !len)) { go(MENU); return; }
    if (c == 3) { len = 0; draw(); }
    else if (c == 13) { if (len) { mode = MENU; browse(buf, len); } }
    else if (c == 8) { if (len) { len--; put(8); } }
    else if (c >= 32 && c < 127 && len < 190) { store<u8>(buf + len++, <u8>c); put(c); }
    return;
  }
  if (c == 13) { enter(); return; }
  if (c == ESC || c == LEFT) { if (mode != MENU) go(MENU); return; }
  if (c == RIGHT) { enter(); return; }
  const n = count(); if (!n) return;
  if (c == DEL && mode == BOOK && pick < nbooks) { nbooks = drop(books, nbooks, pick); saveBooks(); pick = min(pick, max(count() - 1, 0)); draw(); return; }
  if (c == DOWN) pick = (pick + 1) % n; else if (c == UP) pick = (pick + n - 1) % n;
  else if (c >= 49 && c < 49 + n) { pick = c - 49; enter(); return; } else return;
  draw();
}
export function wheel(n: i32): void { if (mode == CHAT && !waiting) { chatScroll(-n * 3); return; } if (!waiting && mode == PAGE) { jump(scroll + n * 3); draw(); } }
export function click(x: i32, y: i32): void {
  if (waiting) return;
  if (mode == CHAT) { if (y == H - 1) chatKey(ESC); return; }
  if (y == H - 1) { if (mode == PAGE) back(); else if (mode != SHELL && mode != MENU) go(MENU); return; }
  if (mode == PAGE) {
    if (y == 1) { startTyping(1); draw(); return; }
    if (y == 2 && actLen) { focus = 1; draw(); return; }
    if (y == 3) { let at = 12; for (let i = 0; i < 3; i++) if (load<i32>(acct + i * 4)) { const n = i == 0 ? 7 : i == 1 ? 8 : 14; if (x >= at && x < at + n) { focus = i + 2; enter(); return; } at += n + 2; } return; }
    const r = scroll + y - TOP; if (y < TOP || r >= rows) return;
    const m = load<u16>(mark + (r * WIDE + x) * 2); if (m && m != HEAD) { sel = m; focus = typing = 0; enter(); } return;
  }
  if (mode == APP || mode == CHAT) return;
  let i = y - (mode == MENU ? 9 : mode == BOOK ? 3 : 2); if (mode == BOOK && i >= nbooks) { if (i == nbooks) return; i--; } if (i >= 0 && i < count()) { pick = i; enter(); }
}

// ---- the command line ----
function is(w: string): bool { return starts(buf, len, w) && (len == w.length || load<u8>(buf + w.length) == 32); }
function shellKey(c: i32): void {
  if (c == ESC) { go(MENU); return; }
  if (c == 3) { print("^C\n> "); len = 0; }        // Ctrl+C throws the line away
  else if (c == 13) { put(10); run(); len = 0; if (mode == SHELL && !waiting) print("> "); }
  else if (c == 8) { if (len > 0) { len--; put(8); } }
  else if (c >= 32 && c < 127 && len < 190) { store<u8>(buf + len++, <u8>c); put(c); }
}
function run(): void {
  if (len == 0) return;
  if (is("help")) print("menu  settings  checklist  bookmarks  hn\nget wikipedia.org  open a web page\nsearch cheap usb   search the web\nchat               talk to an AI\nask what is x86    one quick question\nserve  speed  stop the web server, its speed, turn it off\nsplit              two sides (F2). F3 is the other side\nfull               full screen or not (F11)\nnetsurf            a bigger browser\nscreenshot         a picture of the screen (F12)\nmusic              play your song, or stop it\ncheck              look for damage on the stick\nbeep               test the monitor's sound (stick only)\nhide  quit         hide it (X does too), or really close it\nstatus  restart    what works, and start over\nls  add 2 3  about  hello  meow  clear  update\nEsc is the menu. Ctrl+C cancels or copies, Ctrl+V pastes.\n");
  else if (is("menu")) go(MENU); else if (is("settings")) go(SETTINGS); else if (is("checklist")) go(LIST);
  else if (is("hn")) openText("https://news.ycombinator.com/"); else if (is("google")) openApp(0); else if (is("chatgpt")) openApp(1); else if (is("claude")) openApp(2); else if (is("minimax")) { chatWith = 0; picked = true; openChat(); } else if (is("chat")) openChat();
  else if (is("bookmarks")) go(BOOK); else if (is("serve")) { waiting = 10; ask(10, buf, 0); }
  else if (is("speed")) { print("asking for 3000 pages...\n"); waiting = 12; ask(12, buf, 0); } else if (is("stop")) { waiting = 13; ask(13, buf, 0); }
  else if (is("screenshot")) { waiting = 22; ask(22, buf, 0); }
  else if (is("netsurf")) { waiting = 21; ask(21, buf, 0); }
  else if (is("full") || is("desktop")) { waiting = 15; ask(15, buf, 0); }
  else if (is("music")) { waiting = same(buf, len, "music stop") ? 17 : 16; store<u8>(buf, 112); ask(waiting, buf, 1); }
  else if (is("beep")) { print("listen...\n"); waiting = 23; ask(23, buf, 0); }
  else if (is("status")) { waiting = 19; ask(19, buf, 0); }
  else if (is("check")) { print("reading everything back. a few seconds...\n"); waiting = 26; ask(26, buf, 0); }
  else if (is("hide")) { waiting = 24; ask(24, buf, 0); }
  else if (is("quit")) { waiting = 25; ask(25, buf, 0); }
  else if (is("restart")) { print("restarting...\n"); waiting = 20; ask(20, buf, 0); }
  else if (is("split")) { waiting = 11; ask(11, buf, 0); }
  else if (is("get") || is("search")) { const n = is("get") ? 4 : 7; if (len > n) browse(buf + n, len - n); else print("try: get wikipedia.org\n"); }
  else if (is("ask")) { if (len > 4) first2 = len - 4; openChat(); }
  else if (is("about")) banner(); else if (is("hello")) print("hello from AssemblyScript!\n"); else if (is("clear")) clear();
  else if (is("meow")) print(" /\\_/\\\n( o.o )  meow\n > ^ <\n");
  else if (is("ls")) { waiting = 1; ask(1, buf, 0); }
  else if (is("update")) { print("looking for a new version...\n"); waiting = 3; ask(3, buf, 0); }
  else if (is("add")) { let sum = 0, cur = 0; for (let i = 3; i < len; i++) { const c = <i32>load<u8>(buf + i); if (c >= 48 && c <= 57) cur = cur * 10 + c - 48; else { sum += cur; cur = 0; } } num(sum + cur); put(10); }
  else print("unknown command. type help\n");
}

// The banner. The summary is 12 words.
function banner(): void {
  print(" __  __           _     _ _                     \n");
  print("|  \\/  | __ _  __| | __| (_)___        ___  ___ \n");
  print("| |\\/| |/ _` |/ _` |/ _` | / __|_____ / _ \\/ __|\n");
  print("| |  | | (_| | (_| | (_| | \\__ \\_____| (_) \\__ \\\n");
  print("|_|  |_|\\__,_|\\__,_|\\__,_|_|___/      \\___/|___/\n");
  style(0); print("\nv9.3: a tiny web-ready shell in AssemblyScript,\nrunning on KolibriOS x86 assembly.\n");
}
export function start(): void { waiting = 6; ask(6, buf, 0); }
