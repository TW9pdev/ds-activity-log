"""Transforme une COPIE de l'application : elle dessine tous les écrans et tous les messages dans les 14 langues,
et signale chaque texte coupé. Usage : planche.py <application/source> ; puis planche.py images <dossier> (une planche par langue)"""
import sys, pathlib
if sys.argv[1] == 'images':
    from PIL import Image
    import collections
    d = pathlib.Path(sys.argv[2]); g = collections.defaultdict(list)
    for f in sorted(d.glob('*.raw')): g[f.name[:2]].append(f)
    for l, fs in g.items():
        n = 7; im = Image.new('RGB', (n * 262, -(-len(fs) // n) * 390), (60, 60, 60))
        for i, f in enumerate(fs):
            b = f.read_bytes(); o = bytearray()
            for k in range(0, len(b), 2): c = b[k] | b[k + 1] << 8; o += bytes(((c & 31) << 3, (c >> 5 & 31) << 3, (c >> 10 & 31) << 3))
            im.paste(Image.frombytes('RGB', (256, 384), bytes(o)), (i % n * 262, i // n * 390))
        im.save(d / ('planche_%s.png' % l))
    sys.exit()
r = pathlib.Path(sys.argv[1]); p = r / 'gfx.cpp'; s = p.read_text('utf8'); a = '	if (w > maxw * 16) { const Police* q = p;'; assert s.count(a) == 1
s = s.replace(a, '	if (w > maxw * 16) printf("COUPE %s\\n", t);\n' + a).replace('#include <string.h>', '#include <string.h>\n#include <stdio.h>', 1)
a = '	return p9;\n}'; assert s.count(a) == 1; p.write_text(s.replace(a, '	printf("COUPE %s\\n", t); return p9;\n}'), 'utf8')
p = r / 'main.cpp'; s = p.read_text('utf8'); a = '	while (1) {\n		scanKeys();'; assert s.count(a) == 1
s = s.replace(a, '	planche(); exit(0);\n' + a).replace('int main() {', r'''extern u16 faussevram[2][256 * 256];
static void prise(const char* n) {
	version++; noImage++; salH = salB = true; dessiner(); presenter(0); presenter(1); char f[80]; sprintf(f, "%s_%s.raw", LANGUES[langue].code, n); FILE* o = fopen(f, "wb"); for (int e = 0; e < 2; e++) fwrite(faussevram[e], 2, 256 * 192, o); fclose(o);
}
static void planche() {
	char n[40], m[700]; boite.vue = false;
	for (int l = 0; l < NLANGUES; l++) {
		printf("LANGUE %s\n", LANGUES[l].code); langueManuelle = l; langueAuto = l; reglerLangue(); tenu = false; ecran = ACCUEIL; prise("a0"); selLangue = l + 1; langVue = true; prise("a1"); langVue = false;
		ecran = STATS; for (int e = 0; e < 4; e++) for (int u = 0; u < 3; u++) { ech = e; enListe = u == 2; metUtil = u == 1; selJour = aujourdhui - (u == 1); reglerEchelle(); sprintf(n, "b%d%d", e, u); prise(n); }
		ech = JOUR; enListe = false; metUtil = false; selJour = aujourdhui - 400; reglerEchelle(); prise("b9");
		ecran = LOGI; prise("c0"); const int s = selPlace; selPlace = -1; prise("c1"); selPlace = s;
		for (Titre* t : titres) t->nouveau = true; ouvrirAjouts(); prise("c2"); while (ajouts.size() < 9) ajouts.push_back(ajouts[0]); prise("c3"); ajouts.resize(1); prise("c4"); ajVue = false; for (Titre* t : titres) t->nouveau = false;
		ecran = CLASS; trier(); for (int c = 0; c < NCR; c++) { crit = c; trier(); sprintf(n, "d%d", c); prise(n); } crit = 0;
		ecran = LOGI; demanderRetrait(0); prise("e0"); ecran = ACCUEIL; refuser(); prise("e1"); echecCarte(); prise("e2"); message(NULL, "OK", NULL, tr(T_M_GARDE)); prise("e3");
		static const Texte f[] = { T_M_PERDUES, T_M_MANQUE, T_M_DATES }, g[] = { T_M_HORLOGE, T_M_ILLISIBLE, T_M_CHRONO, T_M_ATTENTE, T_M_GROS, T_M_VIDE };
		for (int i = 0; i < 3; i++) { snprintf(m, 700, tr(f[i]), 1234); if (i) message(NULL, tr(T_BOUTONS, i == 1 ? 3 : 0), tr(T_BOUTONS, 1), m); else message(NULL, "OK", NULL, m); sprintf(n, "f%d", i); prise(n); }
		for (int i = 0; i < 6; i++) { message(NULL, "OK", NULL, tr(g[i])); sprintf(n, "g%d", i); prise(n); if (boite.n > 9) printf("COUPE message\n"); }
		boite.vue = false; char o[1200]; const char* q[9]; for (int i = 0; i < NTEXTES; i++) if (i >= T_M_GARDE && i <= T_M_VIDE) { int k = couper(p12, tr((Texte)i), 220, o, sizeof(o), q, 9), a = 0, b = 0; for (int j = 0; j < k; j++) for (const char* c = q[j]; *c; c++) a += *c != ' '; for (const char* c = tr((Texte)i); *c; c++) b += *c != ' ' && *c != '\n'; if (a != b) printf("COUPE message %d : %d sur %d\n", i, a, b); }
		for (int i = 0; i < NTEXTES; i++) for (int k = 0; k < 1; k++) if (!affichable(tr((Texte)i))) printf("ABSENT %d\n", i);
	}
}
int main() {''', 1)
p.write_text(s, 'utf8')
