#!/usr/bin/env python3
"""Icône 32x32, 16 couleurs (indice 0 = transparent)."""
import os
from PIL import Image, ImageDraw
S=8; i=Image.new('RGB',(32*S,32*S),(255,255,255)); m=Image.new('L',i.size,0); d=ImageDraw.Draw(i); T=(24,172,146)
ImageDraw.Draw(m).rounded_rectangle([S,S,31*S,31*S],5*S,fill=255)
d.rounded_rectangle([5*S,5*S,27*S,27*S],2*S,outline=T,width=int(1.5*S))
for y in (9,14,19,24): d.rectangle([3*S,y*S-S,6*S,y*S],fill=(150,158,172))
for k,h in enumerate((6,11,16,10)): d.rectangle([(9+k*4)*S,(25-h)*S,(12+k*4)*S-1,25*S],fill=T)
i=i.resize((32,32),Image.BOX); m=m.resize((32,32),Image.BOX); p=i.quantize(15); r=Image.new('P',(32,32)); r.putpalette([255,0,255]+p.getpalette()[:45])
r.putdata([v+1 if a>127 else 0 for v,a in zip(p.getdata(),m.getdata())])
r.save(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','application','icone.bmp'),bits=4)
