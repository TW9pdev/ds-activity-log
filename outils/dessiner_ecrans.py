#!/usr/bin/env python3
"""Dessine les fonds, pictogrammes et polices du Journal d'activité (256x192).
Tout est redessiné : aucun graphisme n'est extrait de la console."""
import os, struct, math, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import langues
from PIL import Image, ImageDraw, ImageFont, ImageFilter
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = R + '/application/data/'; TTF = R + '/application/polices/MPLUS1p-Medium.ttf'
APER = R + '/outils/apercu/'; os.makedirs(APER, exist_ok=True)
S = 4; W, H = 256, 192
TEAL=(24,172,146); TEALD=(0,112,92); LINE=(126,214,206); INK=(62,62,72)
GREEN=(182,236,172); CORAL=(247,190,164); PAPER=(252,253,252); PIN=(168,176,190)
def new(c=(0,0,0,0), w=W, h=H): return Image.new('RGBA', (w*S, h*S), c)
def D(i): return ImageDraw.Draw(i, 'RGBA')
def s(*a): return [round(v*S) for v in a]
def down(i): return i.resize((i.width//S, i.height//S), Image.LANCZOS)
def grid(h=H, step=8, base=(238,243,241), c1=(208,229,226), c2=(188,220,216)):
    i = new(base+(255,), W, h); d = D(i)
    for k,x in enumerate(range(4, W, step)): d.rectangle(s(x, 0, x+.4, h), fill=c2 if k%4==0 else c1)
    for k,y in enumerate(range(4, h, step)): d.rectangle(s(0, y, W, y+.4), fill=c2 if k%4==0 else c1)
    return i
def shadow(i, box, r, dy=1.5, blur=2.2, a=95):
    m = Image.new('L', i.size, 0); ImageDraw.Draw(m).rounded_rectangle(s(box[0], box[1]+dy, box[2], box[3]+dy), r*S, fill=a)
    m = m.filter(ImageFilter.GaussianBlur(blur*S)); i.paste((70,95,100,255), (0,0), m)
def card(i, box, r=5, fill=PAPER, sh=True):
    if sh: shadow(i, box, r)
    d = D(i); d.rounded_rectangle(s(*box), r*S, fill=(255,255,255,255))
    d.rounded_rectangle(s(box[0]+.7, box[1]+.7, box[2]-.7, box[3]-.7), (r-.5)*S, fill=fill+(255,))
def pins(i, x, ys):
    d = D(i)
    for y in ys:
        d.rectangle(s(x-3.5, y-.5, x+4, y+.5), fill=PIN); d.rounded_rectangle(s(x+3, y-1.7, x+6.6, y+1.7), .6*S, fill=PIN)
def hline(i, x0, x1, y, t=.8, c=LINE): D(i).rectangle(s(x0, y, x1, y+t), fill=c)
def ticks(i, x0, x1, y):
    d = D(i); hline(i, x0, x1, y, 1); n = 12
    for k in range(1, n): 
        x = x0+(x1-x0)*k/n
        if k == n//2: d.polygon(s(x-2.2, y+4, x+2.2, y+4, x, y+1.6), fill=LINE)
        else: d.rectangle(s(x-.4, y+1, x+.4, y+(3 if k%2 else 2.2)), fill=LINE)
_f = {}
def font(z):
    if z not in _f: _f[z] = ImageFont.truetype(TTF, z)
    return _f[z]
def text(i, x, y, t, z, c=INK, a='ls', maxw=None):
    f = font(z)
    while maxw and f.getlength(t) > maxw and z > 7: z -= 1; f = font(z)
    ImageDraw.Draw(i).text((x, y), t, font=f, fill=c, anchor=a)
def pencil(i, x, y, L, ang, col, dark, light):
    p = Image.new('RGBA', (60*S, 90*S), (0,0,0,0)); d = ImageDraw.Draw(p); cx = 30; w = 6.5
    d.rectangle(s(cx-w, 20, cx-w/3, 20+L), fill=light); d.rectangle(s(cx-w/3, 20, cx+w/3, 20+L), fill=col); d.rectangle(s(cx+w/3, 20, cx+w, 20+L), fill=dark)
    d.polygon(s(cx-w, 20.3, cx, 6, cx+w, 20.3), fill=(240,214,176)); d.polygon(s(cx-2.1, 10.2, cx, 5.6, cx+2.1, 10.2), fill=dark)
    p = p.rotate(ang, Image.BICUBIC, center=(30*S, 40*S)); o = s(x-30, y-40)
    sh = Image.new('RGBA', p.size, (60,80,90,255)); sh.putalpha(p.getchannel('A').point(lambda v: v*80//255)); sh = sh.filter(ImageFilter.GaussianBlur(2*S))
    lay = Image.new('RGBA', i.size, (0,0,0,0)); lay.paste(sh, (o[0]+S, o[1]+2*S), sh); i.alpha_composite(lay)
    lay = Image.new('RGBA', i.size, (0,0,0,0)); lay.paste(p, tuple(o), p); i.alpha_composite(lay)
def bars_icon(i, x, y, z, c=TEAL, frame=True):
    d = D(i)
    if frame: d.rectangle(s(x, y, x+z, y+z), outline=c, width=round(.9*S)); hline(i, x+1, x+z-1, y+z*.3, .3, LINE); hline(i, x+1, x+z-1, y+z*.62, .3, LINE)
    for k,h in enumerate((.3,.55,.78,.5)): d.rectangle(s(x+z*(.14+k*.19), y+z*(.95-h), x+z*(.29+k*.19), y+z*.95), fill=c)
def ds_icon(i, x, y, c=TEAL):
    d = D(i); d.rounded_rectangle(s(x, y, x+10, y+5.2), .9*S, fill=c); d.rectangle(s(x+2.3, y+1.2, x+7.7, y+4.1), fill=(255,255,255))
    d.rounded_rectangle(s(x, y+5.8, x+10, y+11), .9*S, fill=c); d.rectangle(s(x+2.8, y+6.9, x+7.2, y+9.9), fill=(255,255,255)); d.rectangle(s(x+.8, y+7.9, x+2.1, y+8.7), fill=(255,255,255)); d.rectangle(s(x+7.9, y+7.9, x+9.2, y+8.7), fill=(255,255,255))
def play_icon(i, x, y, c=TEAL):
    d = D(i); d.ellipse(s(x, y, x+11, y+11), fill=c); d.polygon(s(x+4, y+2.8, x+8.6, y+5.5, x+4, y+8.2), fill=(255,255,255))
def band(i, x0, x1, y, h, c):
    lay = Image.new('RGBA', i.size, (0,0,0,0)); d = ImageDraw.Draw(lay)
    for k in range(int((x1-x0)*S)):
        t = k/((x1-x0)*S); a = min(1, t*9, (1-t)*9); d.line([x0*S+k, y*S, x0*S+k, (y+h)*S], fill=c+(int(255*a),))
    i.alpha_composite(lay)
def bar(i, seps):
    d = D(i); y0 = 172
    for k in range(20*S): 
        t = k/(20*S); d.line([0, y0*S+k, W*S, y0*S+k], fill=(round(132-30*t), round(174-30*t), round(158-28*t)))
    d.rectangle(s(0, y0, W, y0+.7), fill=(176,206,194))
    for x in seps: d.rectangle(s(x, y0+1, x+.6, H), fill=(82,122,108)); d.rectangle(s(x+.6, y0+1, x+1.2, H), fill=(160,196,182))
def back_arrow(i, x, y, c=(255,255,255)):
    d = D(i); d.polygon(s(x, y+3.6, x+4.6, y, x+4.6, y+7.2), fill=c); d.rectangle(s(x+4, y+2.6, x+8, y+4.6), fill=c)
    d.arc(s(x+5, y+2.6, x+11, y+9), -90, 90, fill=c, width=2*S); d.rectangle(s(x+3.6, y+7, x+8, y+9), fill=c)
def button(i, box, r=2.5): 
    card(i, box, r); d = D(i); d.rounded_rectangle(s(*box), r*S, outline=(214,220,220), width=S//2)

def save(i, name):
    i = i.convert('RGB'); i.save(APER+name+'.png'); b = bytearray()
    for r,g,bb in i.getdata(): b += struct.pack('<H', 0x8000|(min(255,bb+4)>>3)<<10|(min(255,g+4)>>3)<<5|min(255,r+4)>>3)
    open(OUT+name+'.raw', 'wb').write(b)
def sprite(i, name):
    i = down(i); i.save(APER+name+'.png'); c = bytearray(); a = bytearray()
    for r,g,b,al in i.getdata(): c += struct.pack('<H', (b>>3)<<10|(g>>3)<<5|r>>3); a.append(round(al*32/255))
    open(OUT+name+'.spr', 'wb').write(struct.pack('<HH', *i.size)+c+a)

# ---- Accueil, écran du haut
i = grid(); d = D(i)
d.rectangle(s(0, 25, W, 34), fill=(214,226,226,150)); d.rectangle(s(0, 34, W, 34.6), fill=(170,206,202))
for k in range(0, 128): d.rectangle(s(k*2+.5, 34-(6 if k%10==0 else 4 if k%5==0 else 2.4), k*2+.8, 34), fill=(150,190,188))
card(i, (50, 43, 232, 110)); pins(i, 49, (54, 68))
card(i, (36, 74, 220, 199)); pins(i, 35, (84, 101, 118, 135, 152, 169, 186))
for y in (102, 119, 136, 153): hline(i, 53, 208, y)
band(i, 53, 208, 104, 13.5, GREEN); band(i, 53, 208, 138, 13.5, CORAL)
ticks(i, 53, 208, 171)
play_icon(i, 56, 105.2); ds_icon(i, 56.5, 139.4)
pencil(i, 6, 74, 46, -28, (190,112,62), (150,82,42), (216,146,96)); pencil(i, 45, 45, 38, -42, (36,176,94), (18,134,66), (96,214,140))
i = down(i)
save(i, 'haut_accueil')

# ---- Accueil, écran du bas
i = grid()
for n,(x,y) in enumerate(((14, 9), (26, 89))):
    card(i, (x, y, x+216, y+70), 5); pins(i, x, (y+14, y+28, y+42, y+56))
    for k in range(1, 7): hline(i, x+16, x+206, y+k*10, .3, (190,228,224))
bars_icon(i, 42, 26, 35)
d = D(i); x, y = 53, 106   # livre
d.polygon(s(x, y+2, x+20, y, x+40, y+2, x+40, y+34, x+20, y+32, x, y+34), outline=TEAL, fill=(255,255,255), width=round(1.1*S)); d.rectangle(s(x+19.6, y+.5, x+20.6, y+32), fill=TEAL); d.rectangle(s(x, y+34, x+40, y+36), fill=TEAL)
for a in range(2):
    for b in range(3):
        for c in range(4): d.rectangle(s(x+3.4+a*20+b*5, y+5+c*6.6, x+7+a*20+b*5, y+9.4+c*6.6), fill=(150,220,206))
i = down(i)
save(i, 'bas_accueil')

# ---- Statistiques, écran du bas
i = grid(); d = D(i)
d.rectangle(s(0, 0, W, 34), fill=(246,249,248)); d.rectangle(s(0, 118, W, 172), fill=(246,249,248,200))
hline(i, 6, 122, 5, .5); hline(i, 6, 122, 29, .5)
button(i, (132, 6, 250, 28))
i2 = Image.new('RGBA', i.size, (0,0,0,0)); 
card(i, (4, 36, 252, 116), 5, TEALD); d = D(i); d.rounded_rectangle(s(8, 40, 248, 112), 2*S, fill=(230,236,236))
bar(i, (126,)); back_arrow(i, 22, 178); i = down(i); save(i, 'bas_stats')

# ---- Liste d'activités et graphique : papier du haut
i = grid(); card(i, (22, 4, 234, 200)); 
card(i, (-20, 4, 16, 200)); card(i, (240, 4, 280, 200))
pins(i, 21, range(14, 190, 14)); pins(i, 239, range(14, 190, 14)); save(down(i), 'haut_liste')
save(down(grid()), 'haut_graph')

# ---- Logithèque, écran du haut
i = grid(); card(i, (10, 6, 246, 187)); pins(i, 9, range(18, 184, 17))
hline(i, 30, 236, 15, 1)
for y in (70, 90, 110, 130, 150): hline(i, 30, 236, y, 1)
ticks(i, 30, 236, 170); d = D(i)
for y in (72, 92, 112, 132, 152): d.rectangle(s(138, y+2, 138.6, y+15), fill=(200,206,206))
i = down(i)
save(i, 'haut_logi')

# ---- Logithèque, écran du bas : le livre
i = new((112,140,132,255)); d = D(i); d.rounded_rectangle(s(1, 1, 255, 171), 4*S, fill=(36,36,74)); d.rectangle(s(0, 165, W, 172), fill=(112,140,132)); d.rounded_rectangle(s(1, 1, 255, 170), 4*S, fill=(36,36,74))
for k in range(8, -1, -1): d.rounded_rectangle(s(4, 3.5, 216+k*4, 166.5), 3*S, fill=(255-k*3,)*3); d.line(s(216+k*4, 6, 216+k*4, 164), fill=(206,212,212), width=S//2)
d.rounded_rectangle(s(4, 3.5, 216, 166.5), 3*S, fill=(253,254,254))
for k in range(12):   # ombre douce de la reliure
    v = 255-(12-k)**2*70//144
    for x in (110-k-1, 110+k): d.rectangle(s(x, 3.5, x+1, 166.5), fill=(v-2, v, v))
bar(i, (122, 232)); back_arrow(i, 20, 178)
x, y, c = 239, 176, (255,255,255); d = D(i)   # corbeille
d.rectangle(s(x, y+2, x+10, y+3.2), fill=c); d.rectangle(s(x+3.3, y+.4, x+6.7, y+1.6), fill=c); d.polygon(s(x+1, y+4, x+9, y+4, x+8.2, y+13, x+1.8, y+13), fill=c)
for k in (3.2, 5, 6.8): d.rectangle(s(x+k-.35, y+5.3, x+k+.35, y+11.6), fill=(102,144,130))
i = down(i); save(i, 'bas_logi')

# ---- Classement, écran du bas
i = grid(); d = D(i); d.rectangle(s(0, 0, W, 21), fill=(250,251,251)); d.rectangle(s(0, 21, W, 21.8), fill=LINE); bar(i, (126,)); back_arrow(i, 22, 178)
d.rounded_rectangle(s(243, 26, 253, 168), 2*S, fill=(222,230,230))
i = down(i); save(i, 'bas_class')

# ---- Pictogrammes
def pic(name, w, h, fn): i = new((0,0,0,0), w, h); fn(i, D(i)); sprite(i, name)
def cal(big, on):
    def f(i, d):
        c = TEAL if on else (150,156,160); d.rounded_rectangle(s(1, 1, 19, 19), 2*S, fill=(255,255,255) if on else (196,200,204), outline=c, width=S)
        d.rectangle(s(1.5, 1.8, 18.5, 5.6), fill=c)
        if big:
            for a in range(4):
                for b in range(4): d.rectangle(s(3.4+a*3.6, 7+b*2.9, 5.9+a*3.6, 8.9+b*2.9), fill=c)
        else: d.polygon(s(8, 9, 10, 7.2, 11.2, 7.2, 11.2, 16.4, 9.2, 16.4, 9.2, 9.8), fill=c)
    return f
for a in (0, 1):
    for b in (0, 1): pic('cal%d%d' % (a, b), 20, 20, cal(a, b))
def crown(c, n, chiffre=(255,255,255)):
    def f(i, d):
        d.polygon(s(1, 3, 5, 7, 9, 1.4, 13, 7, 17, 3, 15.8, 12.6, 2.2, 12.6), fill=c); d.rectangle(s(2.2, 13.4, 15.8, 15), fill=c)
        for x,y in ((1,2.6),(9,1.2),(17,2.6)): d.ellipse(s(x-1.1, y-1.1, x+1.1, y+1.1), fill=c)
        fz = ImageFont.truetype(TTF, 9*S); d.text((9*S, 12.2*S), str(n), font=fz, fill=chiffre, anchor='ms')
    return f
pic('cour1', 18, 16, crown((206,178,58), 1)); pic('cour2', 18, 16, crown((158,164,176), 2)); pic('cour3', 18, 16, crown((198,128,82), 3))
pic('courb', 18, 16, crown((255,255,255), 1, (236,146,126)))   # dans la bulle des statistiques
def arr(i, d):
    d.polygon(s(8, 5, 3.6, 1, 3.6, 3.8, 0, 3.8, 0, 6.2, 3.6, 6.2, 3.6, 9), fill=TEAL)
    for k in range(6): d.polygon(s(10+k*4.6, 3, 13+k*4.6, 5, 10+k*4.6, 7), fill=TEAL+(255-k*20,))
pic('fleche', 38, 10, arr)
pic('ds', 12, 12, lambda i,d: ds_icon(i, 1, .5)); pic('jeu', 12, 12, lambda i,d: play_icon(i, .5, .5))
def ds_grand(i, d):   # sur la photo inclinée
    p = new((0,0,0,0), 12, 12); ds_icon(p, 1, .5); p = p.resize((24*S, 24*S), Image.LANCZOS); q = new((0,0,0,0), 26, 26); q.paste(p, (S, S), p); i.alpha_composite(q.rotate(8, Image.BICUBIC))
pic('ds_g', 26, 26, ds_grand)
def poly(i, d): # photo inclinée
    d.rounded_rectangle(s(0, 0, 52, 58), S, fill=(255,255,255)); d.rectangle(s(4, 4, 48, 46), fill=(214,220,222))
def photo(name, k, ang):
    p = new((0,0,0,0), 80, 80); q = new((0,0,0,0), 52, 58); poly(q, D(q)); q = q.resize((round(52*S*k), round(58*S*k)), Image.LANCZOS)
    p.paste(q, ((p.width-q.width)//2, (p.height-q.height)//2), q); p = p.rotate(ang, Image.BICUBIC)
    sh = Image.new('RGBA', p.size, (50,70,80,255)); sh.putalpha(p.getchannel('A').point(lambda v: v*90//255)); sh = sh.filter(ImageFilter.GaussianBlur(1.6*S))
    o = Image.new('RGBA', p.size, (0,0,0,0)); o.paste(sh, (S, 2*S), sh); o.alpha_composite(p); bb = [v//S*S for v in o.getbbox()]; bb[2] += S; bb[3] += S
    o = o.crop(bb); sprite(o, name); print(name, 'centre', (40-bb[0]/S, 40-bb[1]/S), o.size[0]//S, o.size[1]//S)
photo('photo_g', 1.05, -9); photo('photo_p', .74, -8)

# ---- Polices : couverture sur 4 bits
CH = set(range(0x20, 0x7F))|set(range(0xA1, 0x180))|{0x2013,0x2014,0x2018,0x2019,0x201C,0x201D,0x2026,0x2122,0x20AC,0x2022,0x2265,0x2605,0x2606,0x25A1,0x25B2,0x25BC,0x2190,0x2192}
CH |= set(range(0x3041, 0x3097))|set(range(0x30A1, 0x30FF))|set(range(0xFF01, 0xFF5F))|{0x3000,0x3001,0x3002,0x300C,0x300D,0x300E,0x300F,0x301C}
CH |= set(range(0x410, 0x450))|{0x401, 0x451, 0x2116}   # russe
KANJI = {ord(bytes([a,b]).decode('euc_jp', 'ignore') or ' ') for a in range(0xB0, 0xD0) for b in range(0xA1, 0xFF)}   # jeux japonais : niveau 1
ASIE = {}
def trace(c, z):   # chinois et coréen : polices Noto ; le reste : M PLUS
    n = 'SC' if 0xE000 <= c < 0xF000 else 'KR' if 0xAC00 <= c <= 0xD7A3 else ''
    if not n: return font(z), chr(c)
    if (n, z) not in ASIE: ASIE[n, z] = f = ImageFont.truetype(R + '/outils/polices_asie/NotoSans%s.ttf' % n, z); f.set_variation_by_axes([500])
    return ASIE[n, z], CHINOIS[c] if n == 'SC' else chr(c)
CHINOIS = {v: k for k, v in langues.ZH.items()}
def mkfont(z, name, base):
    asc = z+1; h = asc+max(3, round(z*.32)); g = []; data = bytearray(); cs = sorted(base | langues.pour(z) | {0x20, 0x2026, 0x25A1})
    for c in cs:
        f, t = trace(c, z); m = Image.new('L', (z*2+4, h), 0); ImageDraw.Draw(m).text((2, asc), t, font=f, fill=255, anchor='ls'); bb = m.getbbox() or (2, 0, 2, 0)
        w = bb[2]-bb[0]; g.append(struct.pack('<HbBBBH', c, bb[0]-2, w, bb[1], bb[3]-bb[1], round(f.getlength(t)*16)) + struct.pack('<I', len(data)))
        for y in range(bb[1], bb[3]):
            row = [min(15, (m.getpixel((x, y))+8)//17) for x in range(bb[0], bb[2])]
            if w & 1: row.append(0)
            data += bytes(row[k] | row[k+1]<<4 for k in range(0, len(row), 2))
    open(OUT+name+'.fnt', 'wb').write(struct.pack('<HBB', len(cs), h, asc)+b''.join(g)+data)
for z in (9, 10, 12, 13, 15): mkfont(z, 'p%d' % z, CH | (KANJI if z == 10 else set()))
for z in (11, 16, 19): mkfont(z, 'p%d' % z, set())   # quelques titres seulement
langues.ecrire(R + '/application/source')
print(sum(os.path.getsize(OUT+f) for f in os.listdir(OUT)))
