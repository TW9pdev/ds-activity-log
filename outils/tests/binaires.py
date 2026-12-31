"""Remplace bin2o sur PC : un .S et un .h par fichier de données."""
import pathlib, sys
d, o = map(pathlib.Path, sys.argv[1:3]); o.mkdir(parents=True, exist_ok=True); s = ''
for f in sorted(d.iterdir()):
    n = f.name.replace('.', '_'); (o / (n + '.h')).write_text('#pragma once\n#include <nds.h>\nextern "C" const u8 %s[]; enum { %s_size = %d };\n' % (n, n, f.stat().st_size)); s += '.section .rodata.%s\n.globl %s\n.balign 16\n%s: .incbin "%s"\n' % (n, n, n, f)
(o / 'donnees_bin.S').write_text(s)
