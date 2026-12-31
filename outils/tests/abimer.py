#!/usr/bin/env python3
"""Fabrique des cartes SD valides puis abîmées et y lance l'application. Usage : abimer.py <programme> <nombre> <graine> <images> <musiques.bin>"""
import os, random, shutil, struct, subprocess, sys, tempfile, time, collections, re
from concurrent.futures import ThreadPoolExecutor
LENT = int(os.environ.get('LENT', 25)); prog, N, G, IM, MUS = os.path.abspath(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3]), sys.argv[4], sys.argv[5]
mus = open(MUS, 'rb').read(76 + 328 * 40); mus = mus[:12] + struct.pack('<8I', 76, 20, 5, 19, 76 + 6560, 20, 3, 12).ljust(64, b'\0') + mus[76:]
def som(w):
    s = 0x4A4F5552
    for x in w: s = ((s << 5 | s >> 27) + x) & 0xFFFFFFFF
    return s
EX = [0, 1, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 946684800, 1798660800, 3599, 86400]
def carte(d, r):
    j = d + '/sd:/_nds/journal'; os.makedirs(j); os.makedirs(d + '/sd:/_nds/nds-bootstrap'); os.makedirs(d + '/sd:/_nds/TWiLightMenu'); nt = r.choice([0, 1, 2, 17, 40]); ids = [(bytes(r.choice(b'ABCDEFGHIJ') for _ in range(4)), r.randrange(65536)) for _ in range(nt)]; tt = b''
    ext = r.random() < .5
    for t, c in ids:
        b = bytearray(4096); b[:4] = t; struct.pack_into('<H', b, 4, c)
        for l in range(8):
            q = r.random(); s = '' if q < .2 else '\n\n\n' if q < .25 else ''.join(chr(r.choice([10, 13, 37, 65, 97, 233, 0x3042, 0xD83D, 0xFFFF, 1])) for _ in range(128)) if q < .5 else 'Un jeu\nSous-titre\nNintendo'
            e = b''.join(struct.pack('<H', ord(x)) for x in s)[:256]; b[8 + 256 * l:8 + 256 * l + len(e)] = e
        b[2056:2600] = bytes(r.randrange(256) for _ in range(544)) if r.random() < .8 else bytes(544); b[2600:2728] = bytes(r.randrange(256) for _ in range(128)) if ext else b'jeu.nds'.ljust(128, b'\0'); tt += b
    ss = b''
    def ent():
        a, m, jj, h = r.choice([26, 25, 26, 2026]), r.randint(1, 12), r.randint(1, 28), r.randrange(24)
        if ext and r.random() < .4: a, m, jj, h = r.choice([0, 1, 99, 100, 1023, 4095]), r.randrange(16), r.randrange(256), r.randrange(256)
        return [a << 20 | m << 16 | jj << 8 | h, r.choice(EX) if ext and r.random() < .3 else r.randrange(1, 215000)]
    def ses():
        t, c = r.choice(ids) if ids and r.random() < .9 else (bytes(r.randrange(256) for _ in range(4)), r.randrange(65536)); n = r.choice([0, 1, 1, 2, 5]) if r.random() < .98 else 744
        return t, c, r.choice(EX) if ext and r.random() < .3 else 1798660800 - r.randrange(86400 * r.choice([2, 60, 3000])), r.randrange(2), sum((ent() for _ in range(n)), [])
    for _ in range(r.choice([0, 1, 5, 60, 300])):
        t, c, s, f, E = ses(); w = list(struct.unpack('<5I', struct.pack('<II4sHHI', 0x3153524A, s, t, c, f, len(E) // 2))) + E; ss += struct.pack('<%dI' % (len(w) + 1), *w, som(w))
    p = bytearray(4096); t, c, s, f, E = ses(); struct.pack_into('<II4sHH', p, 0x200, 0x314E524A, s, t, c, f)
    for _ in range(r.randrange(4)): struct.pack_into('<I', p, 0x240 + 4 * r.randrange(744), r.getrandbits(32) if ext else (26 << 4 | 12) << 18 | r.randrange(216000))
    if r.random() < .5:   # réserve : parties en attente quand la carte est pleine
        q = 0xDE0
        for _ in range(r.randrange(1, 6)):
            t, c, s, f, E = ses(); E = E[:16]; w = list(struct.unpack('<5I', struct.pack('<II4sHHI', 0x3153524A, s, t, c, r.randrange(4), len(E) // 2))) + E; b = struct.pack('<%dI' % (len(w) + 1), *w, som(w))
            if q + len(b) > 0xFFC: break
            p[q:q + len(b)] = b; q += len(b)
        struct.pack_into('<I', p, 0xFFC, r.choice([0, 0x50450001, 0x5045FFFF, 0xFFFFFFFF]))
    bak = r.choice([b'', ss, ss[:len(ss) // 2 // 4 * 4], ss + ss[:200], b'x' * 5000])
    o = struct.pack('<I', 0x3144524A) + b''.join(struct.pack('<4sHhI', *r.choice(ids), r.choice([0, 1, 5, 15, 16, 4095, 4096, 32767, -1, -32768]) if ext else r.randrange(64), r.choice([0, 0, 1, 0xFFFFFFFF])) for _ in range(r.randrange(60)) if ids)
    if ids and r.random() < .6:   # rangement actuel, avec sa somme de contrôle
        def rg(k):
            l = [struct.pack('<4sHhII', *r.choice(ids), r.choice([-1, 0, 5, 63, 4095]), r.choice([0, 0, 1, 3, 0xFFFFFFFF]), r.choice([0, 499600, 0xFFFFFFFF])) for _ in range(k)]; v = 0x3244524A + k
            for x in l: v = (v * 31 + som(struct.unpack('<4I', x))) & 0xFFFFFFFF
            return struct.pack('<II', 0x3244524A, k) + b''.join(l) + struct.pack('<I', v)
        o, ob = rg(r.randrange(60)), rg(r.randrange(60))
    else: ob = b''
    boot = bytearray(512); boot[0x170:0x174] = b'JRNL'
    F = {'journal/titles.dat': tt, 'journal/sessions.dat': ss, 'journal/ordre.dat': o, 'journal/sessions.bak': bak, 'journal/ordre.dat.bak': ob, 'journal/dates.txt': r.choice([b'', b'oui 0\n', b'oui 9999\n', b'non 0\n', b'non 2\n', b'oui', b'oui -1', b'x' * 200]), 'nds-bootstrap/softResetParams.bin': bytes(p), 'nds-bootstrap-release.nds': bytes(boot), 'journal_musiques.bin': mus, 'TWiLightMenu/settings.ini': r.choice([b'[SRLOADER]\r\nBOOTSTRAP_FILE = 0\r\n', b'BOOTSTRAP_FILE = 1\n', b'BOOTSTRAP_FILE = ' + b'9' * 300, b'[SRLOADER]\r\nLANGUAGE_SET = 1\r\nLANGUAGE = %d\r\n[NDS-BOOTSTRAP]\r\nLANGUAGE = 3\r\n' % r.randint(-2, 40)]), 'journal_langue.txt': r.choice([b'', b'', b'xx', b'fr', b'\0\0', b'%s%s%s%s'] + [x.encode() for x in 'ja en de it es zh ko pl pt ru sv tr nl'.split()]), 'nds-bootstrap-nightly.nds': bytes(512)}
    for n, b in F.items():
        b = bytearray(b); q = r.random()
        if q < .04: continue
        if q < .30 and b:
            for _ in range(r.choice([1, 3, 30])):
                k = r.randrange(6); i = r.randrange(len(b)) if r.random() < .6 else r.randrange(min(len(b), 76))
                if k == 0: b[i] = r.randrange(256)
                elif k == 1: b[i // 4 * 4:i // 4 * 4 + 4] = struct.pack('<I', r.choice(EX))
                elif k == 2: del b[i:]
                elif k == 3: del b[i:i + r.randrange(600)]
                elif k == 4: b[i // 512 * 512:i // 512 * 512 + 512] = b'USBC' + bytes(r.randrange(256) for _ in range(508))
                else: b[i:i] = b[:r.randrange(700)]
                if not b: break
        elif q < .32: b = bytearray(r.getrandbits(8) for _ in range(r.randrange(20000)))
        open(d + '/sd:/_nds/' + n, 'wb').write(b)
def un(i):
    r = random.Random(G * 1000003 + i); d = tempfile.mkdtemp(prefix='c', dir='/tmp'); carte(d, r); t = time.time()
    e = dict(os.environ, GRAINE=str(i + 1), IMAGES=IM, TROUS=str(r.randrange(2)), VITE=r.choice(['1', '1', '3600']), HEURE=str(r.choice([1798660800] * 5 + [946684800, 4102444799, 0, 951782400])), ASAN_OPTIONS='detect_leaks=0:handle_abort=1:allocator_may_return_null=1', UBSAN_OPTIONS='print_stacktrace=0')
    p = subprocess.Popen(['setarch', 'x86_64', '-R', prog], cwd=d, env=e, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try: o, s = p.communicate(timeout=LENT); c = p.returncode; s = s.decode('utf8', 'replace')
    except subprocess.TimeoutExpired:
        p.send_signal(6); s = p.communicate()[1].decode('utf8', 'replace'); c = -99; fr = re.findall(r' in (\S+) \S*?/(\w+\.(?:cpp|c):\d+)', s); s = 'BLOCAGE ' + ' < '.join('%s %s' % x for x in fr[:5])
    m = re.findall(r'(?:runtime error: .*|ERROR: AddressSanitizer: \S+|BLOCAGE.*)', s); l = re.findall(r'([\w.]+\.(?:cpp|h|c):\d+)', s); shutil.rmtree(d)
    e = re.search(rb'ECRAN.*', o) if c != -99 else None
    if e: return i, e[0].decode(), time.time() - t
    return i, (((l[0] if l else '') + ' ' + re.sub(r'0x\w+|-?\d{3,}', '#', m[0])[:110]) if m else '' if c == 0 else 'arret code %d' % c), time.time() - t
with ThreadPoolExecutor(10) as ex: R = list(ex.map(un, range(N)))
c = collections.Counter(x[1] for x in R if x[1]); print(N, 'cartes, anomalies :', sum(c.values()), '| plus lent %.1f s' % max(x[2] for x in R))
for k, v in c.most_common(20): print('  %4d x %s (ex. n° %d)' % (v, k, next(x[0] for x in R if x[1] == k)))
