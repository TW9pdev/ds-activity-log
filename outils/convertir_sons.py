#!/usr/bin/env python3
"""Convertit les sons du dossier sons/ (MP3) au format de la DS : ADPCM IMA mono 32 kHz.
Usage : convertir_sons.py <ffmpeg.exe>  -> application/data/*.adp, application/source/sons.h et outils/apercu/sons_ds/*.wav
Le silence ajouté au début par le MP3 est retiré pour que le son parte tout de suite."""
import array, math, pathlib, struct, subprocess, sys, wave
from concurrent.futures import ProcessPoolExecutor
P = pathlib.Path(__file__).resolve().parent.parent; R = 32000
NOMS = {1: 'livre', 2: 'page_g', 3: 'page_d', 4: 'choix', 5: 'bouton', 6: 'bouton2', 7: 'annuler', 10: 'cran',
        11: 'crliste', 13: 'moins', 14: 'plus', 15: 'echange', 16: 'prendre', 17: 'poser', 18: 'avis', 19: 'attente', 20: 'btlivre', 21: 'btgraph', 22: 'touche'}
PAS = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
SUITE = [-1, -1, -1, -1, 2, 4, 6, 8]
def adpcm(s):
    p, i = s[0], 0
    for k in range(89):                                     # pas de départ adapté à l'attaque
        if PAS[k] >= abs(s[1] - s[0]): i = k; break
    o = bytearray(struct.pack('<hH', p, i)); dec = []; q = []
    for x in s:
        d = x - p; c = 8 if d < 0 else 0; d = abs(d); pas = PAS[i]; e = pas >> 3
        for b, v in ((4, pas), (2, pas >> 1), (1, pas >> 2)):
            if d >= v: c |= b; d -= v; e += v
        p = max(-32767, min(32767, p - e if c & 8 else p + e)); i = max(0, min(88, i + SUITE[c & 7])); q.append(c); dec.append(p)
    for a, b in zip(q[::2], q[1::2]): o.append(a | b << 4)
    return bytes(o), dec
ECH = 320                                                   # échantillons par bloc de musique
# fichier, bloc où la boucle revient, blocs au total : le raccord tombe là où la musique se répète (64,00 s et 62,56 s)
PISTES = [('*Main Theme*.mp3', 1000, 7400), ('*Software Library*.mp3', 2359, 8615)]
def blocs(s):
    """ADPCM par blocs indépendants : chacun commence par l'état du décodeur."""
    p, i, o, dec = s[0], 0, [], array.array('h')
    for n in range(0, len(s), ECH):
        b = bytearray(struct.pack('<hH', p, i)); bas = None
        for x in s[n:n + ECH]:
            d = x - p; c = 8 if d < 0 else 0; d = abs(d); pas = PAS[i]; e = pas >> 3
            for k, v in ((4, pas), (2, pas >> 1), (1, pas >> 2)):
                if d >= v: c |= k; d -= v; e += v
            p = max(-32767, min(32767, p - e if c & 8 else p + e)); i = max(0, min(88, i + SUITE[c & 7])); dec.append(p)
            if bas is None: bas = c
            else: b.append(bas | c << 4); bas = None
        o.append(bytes(b))
    return o, dec
def musiques(ff):
    """Écrit _nds/journal_musiques.bin : en-tête de 76 octets puis les blocs (gauche, droite) de chaque piste."""
    V = []; vol = []
    for motif, deb, nb in PISTES:
        f = next((P / 'sons').glob(motif)); s = array.array('h', subprocess.run([ff, '-v', 'error', '-i', str(f), '-ac', '2', '-ar', str(R), '-f', 's16le', '-'], stdout=subprocess.PIPE, check=True).stdout)[:nb * ECH * 2]
        assert len(s) == nb * ECH * 2; c = 28000 / max(map(abs, s)); rms = c * math.sqrt(sum(x * x for x in s[::16]) / len(s[::16])); vol.append(round(21 * 2350 / rms))
        for ch in (0, 1):
            v = [round(x * c) for x in s[ch::2]]; a, z, n = deb * ECH, nb * ECH, 1600
            for i in range(n): v[z - n + i] = round(v[z - n + i] * (1 - i / n) + v[a - n + i] * i / n)
            V.append(v)
    with ProcessPoolExecutor(4) as ex: B = list(ex.map(blocs, V))
    t = struct.pack('<4sII', b'JMU1', len(PISTES), R); corps = b''; pos = 76
    for k, (motif, deb, nb) in enumerate(PISTES):
        d = b''.join(x for g in zip(B[2 * k][0], B[2 * k + 1][0]) for x in g); t += struct.pack('<4I', pos, nb, deb, vol[k]); corps += d; pos += len(d)
        s, e = V[2 * k], B[2 * k][1]; br = sum((x - y) ** 2 for x, y in zip(s, e)); print(motif, 'volume', vol[k], 'fidelite %.0f dB' % (10 * math.log10(sum(x * x for x in s) / br)), 'raccord', e[-1], '->', e[deb * ECH])
        with wave.open(str(P / 'outils/apercu/sons_ds' / ('raccord_%d.wav' % (k + 1))), 'wb') as w:
            w.setnchannels(2); w.setsampwidth(2); w.setframerate(R); g, h = (B[2 * k + c][1] for c in (0, 1)); w.writeframes(array.array('h', [q for a, b in ((nb * ECH - 8 * R, nb * ECH), (deb * ECH, deb * ECH + 8 * R)) for z in zip(g[a:b], h[a:b]) for q in z]).tobytes())
    (P / 'A_COPIER_SUR_LA_SD/_nds/journal_musiques.bin').write_bytes(t.ljust(76, b'\0') + corps); print('musiques', pos, 'octets')
def main():
    ap = P / 'outils/apercu/sons_ds'; ap.mkdir(parents=True, exist_ok=True); total = 0; H = ['// Fichier créé par outils/convertir_sons.py : volume (0-127) de chaque son. Un son absent de application/data est remplacé par du silence.']
    for f in sorted((P / 'sons').glob('[0-9]*.mp3')):
        n = int(f.name[:2]); r = subprocess.run([sys.argv[1], '-v', 'error', '-i', str(f), '-ac', '1', '-ar', str(R), '-f', 's16le', '-'], stdout=subprocess.PIPE, check=True).stdout
        s = array.array('h', r); pic = max(map(abs, s)); seuil = max(40, pic // 100)
        a = next(i for i, x in enumerate(s) if abs(x) > seuil); b = len(s) - next(i for i, x in enumerate(reversed(s)) if abs(x) > max(12, pic // 400))
        # Son enregistré au maximum, puis baissé par la puce sonore : moins de souffle. Les plus faibles sont un peu relevés
        vol = max(1, min(108, round(108 * (pic / 17343) ** .6))); s = [round(x * 28000 / pic) for x in s]
        s = [0] * 8 + list(s[max(0, a - 32):b]); m = min(160, len(s) // 4)
        for i in range(m): s[-1 - i] = s[-1 - i] * i // m
        s += [0] * (8 + -len(s) % 8); d, dec = adpcm(s)
        br = sum((x - y) ** 2 for x, y in zip(s, dec)); sn = 10 * math.log10(sum(x * x for x in s) / max(1, br))
        print('%-34s %-8s brut %4d ms, debut coupe %3d ms, garde %4d ms, pic %5d, fidelite %.0f dB, %d o' % (f.name, NOMS.get(n, '-'), len(r) / 2 / R * 1000, a / R * 1000, len(s) / R * 1000, pic, sn, len(d)))
        if n not in NOMS: continue
        (P / 'application/data' / (NOMS[n] + '.adp')).write_bytes(d); total += len(d); H += ['#if __has_include("%s_adp.h")' % NOMS[n], '#include "%s_adp.h"' % NOMS[n], '#else', 'static const u8 %s_adp[4] = { 0 }; enum { %s_adp_size = 0 };' % (NOMS[n], NOMS[n]), '#endif', 'enum { VOL_%s = %d };' % (NOMS[n], vol)]
        with wave.open(str(ap / (NOMS[n] + '.wav')), 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes(struct.pack('<%dh' % len(dec), *(x * vol // 127 for x in dec)))
    (P / 'application/source/sons.h').write_bytes(('\n'.join(H) + '\n').encode('utf8')); print('total', total)
if __name__ == '__main__': main(); musiques(sys.argv[1])
