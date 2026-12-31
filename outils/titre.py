#!/usr/bin/env python3
"""ndstool abîme les accents : on réécrit le titre de la bannière. Usage : titre.py fichier.nds"""
import struct, sys
T = ("思い出きろく帳\n本体のプレイ時間", "Activity Log\nPlay time on this system", "Journal d'activité\nTemps de jeu de la console", "Aktivitätslog\nSpielzeit auf dieser Konsole",
    "Registro attività\nTempo di gioco della console", "Registro de actividad\nTiempo de juego de la consola")   # ordre des langues de la console
def crc(d):
    c = 0xFFFF
    for x in d:
        c ^= x
        for _ in range(8): c = (c >> 1) ^ 0xA001 if c & 1 else c >> 1
    return c
b = bytearray(open(sys.argv[1], 'rb').read()); o = struct.unpack_from('<I', b, 0x68)[0]; v = struct.unpack_from('<H', b, o)[0]
assert v & 0xFF == 1, 'version de banniere inattendue'
for l in range(6): b[o+0x240+l*256:o+0x340+l*256] = (T[l] + '\nHomebrew').encode('utf-16le').ljust(256, b'\0')
struct.pack_into('<H', b, o+2, crc(b[o+0x20:o+0x840])); open(sys.argv[1], 'wb').write(b)
