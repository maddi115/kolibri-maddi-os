#!/usr/bin/env python3
# Puts the programs in one file, bin/update.pack. That's what "update" in maddis-os downloads from GitHub.
import re, struct, zlib, os
os.chdir(os.path.dirname(os.path.abspath(__file__)))
version = int(re.search(r'#define VERSION (\d+)', open('connector/sound.h').read())[1])
files = [('hello', 'bin/hello'), ('sound', 'bin/sound'), ('monsound.sys', 'bin/monsound.sys'), ('cacert.pem', 'connector/cacert.pem'), ('maddis', 'bin/maddis')]
out = b'MADDIS-UPD1\n' + struct.pack('<II', version, len(files))
for name, path in files:
    data = open(path, 'rb').read(); out += name.encode().ljust(16, b'\0') + struct.pack('<II', len(data), zlib.crc32(data)) + data
open('bin/update.pack', 'wb').write(out); print('update.pack: version', version, len(out), 'bytes')
