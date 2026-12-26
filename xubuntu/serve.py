#!/usr/bin/env python3
# Runs while the maddis-os window is open. Only this PC can reach it.
# /maddis  gives KolibriOS the newest app (the "update" command)
# /page   opens a web page for maddis-os (this does the https part)
# /open   opens a page in your real browser (Firefox), only when you press Ctrl+O
# /books  remembers your bookmarks on the stick
# /save   remembers your settings on the stick
# /ask    sends your question to Claude, using Claude Code on this PC
# /music  plays song.mp3 from the stick, or stops it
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
        req = urllib.request.Request(url, headers={'User-Agent': 'Mozilla/5.0 (X11; Linux x86_64) maddis-os/5.2', 'Accept': 'text/html,text/plain', 'Accept-Language': 'en'})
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

CHAT = []  # this chat with Claude, forgotten when the window closes or you press Ctrl+N
def ask(question):
    os.environ['PATH'] += ':' + os.path.expanduser('~/.local/bin') + ':/usr/local/bin'
    if not shutil.which('claude'):
        return b"\x01Claude Code isn't installed in Xubuntu yet, so I can't ask.\n"
    question = question.decode('ascii', 'replace'); past = ''.join(CHAT)[-12000:]
    prompt = (f'Our chat so far:\n\n{past}\nMy new message:\n{question}' if past else question).encode()
    try:  # no tools: it can only answer, never touch your files
        r = subprocess.run(['claude', '-p', '--tools', '', '--strict-mcp-config', '--no-session-persistence', '--system-prompt',
            'You are chatting inside maddis-os, a tiny terminal. Answer only the new message, using the chat so far. '
            'Use plain ASCII text, no markdown, under 250 words.'],
            input=prompt, capture_output=True, timeout=110, cwd=tempfile.gettempdir())
    except subprocess.TimeoutExpired:
        return b'\x01Claude took too long. Try again.\n'
    if r.returncode:
        return b"\x01Claude isn't ready. In a Xubuntu terminal, type claude and sign in.\n"
    answer = r.stdout.decode('utf-8', 'replace').strip()
    CHAT.append(f'Me: {question}\nYou: {answer}\n\n')
    return plain(answer)[:6000] + b'\n'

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
def music(what):  # s = maddis-os just opened (once per window), p = play, x = stop
    global song, played
    playing = song and song.poll() is None
    if what == b's' and played: return b'ok'
    if playing: song.terminate(); song.wait()
    if what == b'x': return b'ok' if playing else b''
    played = True
    file, player = os.path.join(HERE, 'song.mp3'), next((p for p in PLAYERS if shutil.which(p[0])), None)
    if not player or not os.path.isfile(file): return b''
    song = subprocess.Popen(player + [file], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return b'ok'
atexit.register(lambda: song and song.poll() is None and song.terminate())
signal.signal(signal.SIGTERM, lambda *a: exit())  # the window closed: stop the song too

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
        self.reply(body)
    def do_POST(self):
        size = int(self.headers.get('Content-Length') or 0)
        if not self.ours() or self.path not in ('/clip', '/ask', '/page', '/save', '/open', '/books', '/new', '/music') or not 0 < size <= 4100: return self.reply(b'')
        if self.path == '/ask': return self.reply(ask(self.rfile.read(size)))
        if self.path == '/page': return self.reply(page(self.rfile.read(size).decode('ascii', 'replace')))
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
