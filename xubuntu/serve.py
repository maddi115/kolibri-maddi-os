#!/usr/bin/env python3
# Runs while the maddis-os window is open. Only this PC can reach it.
# /maddis  gives KolibriOS the newest app (the "update" command)
# /page   opens a web page for maddis-os (this does the https part)
# /open   opens a page in your real browser (Firefox), only when you press Ctrl+O
# /books  remembers your bookmarks on the stick
# /save   remembers your settings on the stick
# /ask    sends your chat message to MiniMax or Claude, with your key from keys.txt
# /ai     says which of them has a key
# /music  plays song.mp3 from the stick, or stops it
# /shot   saves a screenshot in Pictures/maddis-os, when you press F12
# /clip    shares copy and paste, only when you press Ctrl+C or Ctrl+V in maddis-os
import atexit, html, http.client, http.server, json, ipaddress, os, re, shutil, signal, socket, subprocess, tempfile, unicodedata
import urllib.error, urllib.parse, urllib.request
HERE = os.path.dirname(os.path.abspath(__file__))
PLAIN = str.maketrans({'\u2018': "'", '\u2019': "'", '\u201c': '"', '\u201d': '"', '\u2013': '-', '\u2014': '-', '\u2026': '...', '\u00a0': ' '})

def paste():
    try:
        r = subprocess.run(['xclip', '-selection', 'clipboard', '-o', '-t', 'UTF8_STRING'], capture_output=True, timeout=2)
        return r.stdout.decode('utf-8', 'replace').translate(PLAIN).encode('ascii', 'replace')[:4000]
    except (OSError, subprocess.TimeoutExpired):
        return b''

def copy(text):
    p = subprocess.Popen(['xclip', '-selection', 'clipboard', '-i'], stdin=subprocess.PIPE, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    p.communicate(text, timeout=2)

def plain(text):  # maddis-os shows plain English letters
    text = unicodedata.normalize('NFKD', text.translate(PLAIN))
    return ''.join(c for c in text if not unicodedata.combining(c)).encode('ascii', 'replace')

def check(url):  # web sites only: never files, this PC, or things on your home network
    u = urllib.parse.urlsplit(url)
    if u.scheme not in ('http', 'https') or not u.hostname: raise ValueError('not a web address')
    if os.environ.get('MADDIS_TEST'): return
    for a in socket.getaddrinfo(u.hostname, u.port or 443, type=socket.SOCK_STREAM):
        if not ipaddress.ip_address(a[4][0].split('%')[0]).is_global: raise ValueError('that address is private')

class Redirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        check(newurl)
        return super().redirect_request(req, fp, code, msg, headers, newurl)
WEB = urllib.request.build_opener(Redirect)

def page(url):
    url = url.strip()
    if '://' not in url: url = 'https://' + url
    u = urllib.parse.urlsplit(url)
    if (u.hostname or '').endswith('duckduckgo.com') and u.path.startswith('/l/'):  # search results point here first
        url = urllib.parse.parse_qs(u.query).get('uddg', [url])[0]
    say = lambda text: plain(url).replace(b'\n', b'') + b'\n<title>Something went wrong</title><p>' + plain(html.escape(text))
    try:
        url = urllib.parse.quote(url, safe="%/:=&?~#+!$,;'@()*[]")
        check(url)
        if (urllib.parse.urlsplit(url).hostname or '') == 'hn.algolia.com': return news(url)
        req = urllib.request.Request(url, headers={'User-Agent': 'Mozilla/5.0 (X11; Linux x86_64) maddis-os/6', 'Accept': 'text/html,text/plain', 'Accept-Language': 'en'})
        with WEB.open(req, timeout=20) as r:
            kind, url = r.headers.get_content_type(), r.geturl()
            if not (kind.startswith('text/') or kind in ('application/xhtml+xml', 'application/json')): return say("That's a file, not a page (%s)." % kind)
            data = r.read(1500000).decode(r.headers.get_content_charset() or 'utf-8', 'replace')
    except urllib.error.HTTPError as e: return say('The site said no (error %d).' % e.code)
    except (KeyError, json.JSONDecodeError): return say('That site sent something I can\'t read.')
    except ValueError as e: return say("Can't open that: %s." % e)
    except (OSError, LookupError, http.client.HTTPException): return say("Can't reach that site. Check the address and your internet.")
    if kind in ('text/html', 'application/xhtml+xml'): data = re.sub(r'(?is)<(script|style|svg|template)\b.*?</\1\s*>|<!--.*?-->', ' ', data)
    else: data = html.escape(data).replace('\n', '<br>')
    return plain(url) + b'\n' + plain(data)[:600000]

CHAT = []  # this chat, forgotten when the window closes or you press Ctrl+N
RULES = ('You are the chat inside maddis-os, a small text shell running on KolibriOS. Be friendly, clear and short: under 150 words unless asked for more. '
    'Use plain ASCII letters and short paragraphs. No headings, bold, tables or links in brackets. Put programs between lines of ```, but write maddis-os commands inside the sentence. '
    'maddis-os commands, if they ask: menu, get ADDRESS, search WORDS, chat, serve, speed, stop, split (F2), full (F11), music, music stop, screenshot (F12), settings, update, help. '
    'You cannot run commands or see the screen or files, so never claim that you did.')
AIS = {'m': ('minimax', 'https://api.minimax.io/anthropic/v1/messages', 'MiniMax-M3'),
       'c': ('claude', 'https://api.anthropic.com/v1/messages', 'claude-haiku-5-5')}

def keys():  # keys.txt on the stick. Lines like minimax=... and, if you want, minimax_model=...
    try:
        with open(os.path.join(HERE, 'keys.txt'), encoding='utf-8') as f: pairs = [l.strip().split('=', 1) for l in f if '=' in l]
        return {k.strip().lower(): v.strip() for k, v in pairs if v.strip()}
    except OSError: return {}

def claude_code(): return shutil.which('claude', path=os.environ.get('PATH', '') + ':' + os.path.expanduser('~/.local/bin') + ':/usr/local/bin')

def ready():  # which AIs can answer: m, c, both, or -
    k = keys()
    return (('m' if 'minimax' in k else '') + ('c' if 'claude' in k or claude_code() else '') or '-').encode()

def problem(text): return b'\x01' + plain(text) + b'\n'

def ask(message):
    who, text = chr(message[0]) if message else '', message[1:].decode('ascii', 'replace').strip()
    if who not in AIS or not text: return problem('That message was empty.')
    name, url, model = AIS[who]; k = keys(); label = 'MiniMax' if who == 'm' else 'Claude'
    past = CHAT[-24:] + [{'role': 'user', 'content': text}]
    if name in k:
        body = json.dumps({'model': k.get(name + '_model', model), 'max_tokens': 4000, 'system': RULES, 'messages': past}).encode()
        head = {'Content-Type': 'application/json', 'anthropic-version': '2023-06-01', 'User-Agent': 'maddis-os/6'}
        head.update({'Authorization': 'Bearer ' + k[name]} if who == 'm' else {'x-api-key': k[name]})
        try:
            with urllib.request.urlopen(urllib.request.Request(k.get(name + '_url', url), body, head), timeout=100) as r: data = json.load(r)
            answer = ''.join(b.get('text', '') for b in data.get('content') or [] if b.get('type') == 'text').strip()
            if not answer: return problem(f'{label} sent back an empty answer. Try again.')
        except urllib.error.HTTPError as e:
            return problem({401: f'{label} says the key is wrong. In Xubuntu run: bash ~/kolibri-maddi-os/xubuntu/key.sh', 403: f'{label} says this key is not allowed to do that.',
                402: f'{label} says there is no money left on this key.', 429: f'{label} is busy or your limit is used up. Wait a bit, or press Tab to switch.'}.get(e.code, f'{label} had a problem (error {e.code}). Try again, or press Tab to switch.'))
        except (OSError, http.client.HTTPException): return problem(f"Can't reach {label}. Check your internet.")
        except (ValueError, AttributeError, TypeError): return problem(f"{label} sent something I can't read. Try again.")
    elif who == 'c' and claude_code():  # no key, but Claude Code is on this PC and signed in
        talk = '\n\n'.join(('Me: ' if m['role'] == 'user' else 'You: ') + m['content'] for m in past[:-1])[-12000:]
        try:  # no tools: it can only answer, never touch your files
            r = subprocess.run([claude_code(), '-p', '--tools', '', '--strict-mcp-config', '--no-session-persistence', '--system-prompt', RULES],
                input=(f'Our chat so far:\n\n{talk}\n\nMy new message:\n{text}' if talk else text).encode(), capture_output=True, timeout=110, cwd=tempfile.gettempdir())
        except subprocess.TimeoutExpired: return problem('Claude took too long. Try again.')
        answer = r.stdout.decode('utf-8', 'replace').strip()
        if r.returncode or not answer: return problem("Claude isn't ready. In a Xubuntu terminal, type claude and sign in.")
    else: return problem(f'{label} needs a key first. In Xubuntu run: bash ~/kolibri-maddi-os/xubuntu/key.sh')
    CHAT.extend([past[-1], {'role': 'assistant', 'content': answer}])
    tidy = re.sub(r'(?m)^#{1,6} +', '', re.sub(r'\*\*(.+?)\*\*', r'\1', answer))
    return plain(tidy)[:12000].replace(b'\t', b'  ') + b'\n'

def news(url):  # Hacker News search is an app, but it has a plain data feed. Make a simple page from it
    words = urllib.parse.parse_qs(urllib.parse.urlsplit(url).query).get('q', [''])[0]
    with WEB.open('https://hn.algolia.com/api/v1/search?tags=story&hitsPerPage=30&query=' + urllib.parse.quote(words), timeout=20) as r: hits = json.load(r)['hits']
    e = lambda t: html.escape(str(t or ''))
    rows = ''.join(f'<p><a href="{e(h.get("url") or "https://news.ycombinator.com/item?id=" + str(h["objectID"]))}">{e(h.get("title"))}</a><br>{e(h.get("points"))} points, '
                   f'<a href="https://news.ycombinator.com/item?id={e(h["objectID"])}">{e(h.get("num_comments") or 0)} comments</a>' for h in hits)
    return plain(url) + b'\n' + plain(f'<title>Hacker News: {e(words)}</title><form action="https://hn.algolia.com/"><input name=q placeholder="Search Hacker News"></form>{rows or "Nothing found."}')

def show(url):  # web pages only, nothing else can be opened this way
    if not re.fullmatch(r'https?://[\x21-\x7e]+', url): return b''
    subprocess.Popen(['xdg-open', url], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
    return b'ok'

PLAYERS = (['mpv', '--no-video', '--really-quiet'], ['ffplay', '-nodisp', '-autoexit', '-loglevel', 'quiet'], ['mpg123', '-q'],
           ['cvlc', '-q', '--play-and-exit'], ['gst-play-1.0', '-q', '--no-interactive'])
song, played = None, False
def music(what):  # s = maddis-os just opened (once per window), t = play, or stop if it plays, x = stop
    global song, played
    playing = song and song.poll() is None
    if what == b's' and played: return b'ok'
    if playing: song.terminate(); song.wait()
    if what == b'x': return b'ok' if playing else b''
    if what == b't' and playing: return b'x'
    played = True
    file, player = os.path.join(HERE, 'song.mp3'), next((p for p in PLAYERS if shutil.which(p[0])), None)
    if not player or not os.path.isfile(file): return b''
    song = subprocess.Popen(player + [file], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return b'ok'
atexit.register(lambda: song and song.poll() is None and song.terminate())
signal.signal(signal.SIGTERM, lambda *a: exit())  # the window closed: stop the song too

def shot(data):  # F12: a picture of the KolibriOS screen. New name every time, so nothing gets replaced
    if not data.startswith(b'\x89PNG\r\n\x1a\n'): return b''
    to = os.path.join(os.path.expanduser('~'), 'Pictures', 'maddis-os'); os.makedirs(to, exist_ok=True)
    for n in range(1, 10000):
        try:
            with open(os.path.join(to, 'shot-%03d.png' % n), 'xb') as f: f.write(data)
            return b'ok'
        except FileExistsError: pass
    return b''

class Handler(http.server.BaseHTTPRequestHandler):
    def ours(self):  # a web page in your browser can't fake both of these
        return self.headers.get('X-Maddis') == '1' and self.headers.get('Host') == '10.0.2.2'
    def reply(self, body):
        self.send_response(200 if body else 404)
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)
    def do_GET(self):
        body = b''
        if self.ours() and self.path == '/maddis':
            with open(os.path.join(HERE, 'apps', 'maddis'), 'rb') as f: body = f.read()
        elif self.ours() and self.path == '/clip':
            body = paste()
        elif self.ours() and self.path == '/ai':
            body = ready()
        self.reply(body)
    def do_POST(self):
        size = int(self.headers.get('Content-Length') or 0)
        if not self.ours() or self.path not in ('/clip', '/ask', '/page', '/save', '/open', '/books', '/new', '/music', '/shot') or not 0 < size <= (40000000 if self.path == '/shot' else 4100): return self.reply(b'')
        if self.path == '/ask': return self.reply(ask(self.rfile.read(size)))
        if self.path == '/page': return self.reply(page(self.rfile.read(size).decode('ascii', 'replace')))
        if self.path == '/shot':
            try: return self.reply(shot(self.rfile.read(size)))
            except OSError: return self.reply(b'')
        if self.path == '/music': return self.reply(music(self.rfile.read(size)))
        if self.path == '/new':
            self.rfile.read(size); CHAT.clear(); return self.reply(b'ok')
        if self.path == '/open':
            try: return self.reply(show(self.rfile.read(size).decode('ascii', 'replace')))
            except OSError: return self.reply(b'')
        if self.path == '/books':
            with open(os.path.join(HERE, 'apps', 'maddis.web'), 'wb') as f: f.write(self.rfile.read(size))
            return self.reply(b'ok')
        if self.path == '/save':
            text = self.rfile.read(size)
            if not (len(text) < 40 and text.isdigit()): return self.reply(b'')
            with open(os.path.join(HERE, 'apps', 'maddis.set'), 'wb') as f: f.write(text)
            return self.reply(b'ok')
        try: copy(self.rfile.read(size))
        except (OSError, subprocess.TimeoutExpired): return self.reply(b'')
        self.reply(b'ok')
    def log_message(self, *a): pass

http.server.ThreadingHTTPServer(('127.0.0.1', 8123), Handler).serve_forever()
