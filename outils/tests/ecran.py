"""Ajoute à une COPIE de main.cpp un contrôle : de temps en temps, l'écran composé à partir des images gardées
doit être identique, point par point, à l'écran entièrement redessiné.
L'essai reste dans les Statistiques. Usage : ecran.py main.cpp"""
import sys
p = sys.argv[1]; s = open(p, encoding='utf8').read(); a = "\t\tmontrer();\n"; assert s.count(a) == 1
s = s.replace(a, a + "\t\tverifierEcran();\n").replace("int main() {", """extern u16 faussevram[2][256 * 256];
static void verifierEcran() {
	static u32 n, faits, faux; static u16 v[2][256 * 192]; if (ecran != STATS && !boite.vue) aller(STATS); if (ecran != STATS || boite.vue || salL >= 0 || salT || salH || salB || n++ % 11) return;
	for (int e = 0; e < 2; e++) memcpy(v[e], faussevram[e], sizeof(v[e]));
	version++; noImage++; salH = salB = true; dessiner(); presenter(0); presenter(1); salH = salB = false; faits++;
	for (int e = 0; e < 2; e++) for (int i = 0; i < 256 * 192; i++) if (v[e][i] != faussevram[e][i]) {
		faux++, printf("ECRAN ecran %d x %d y %d per %d pos %d ech %d util %d liste %d\\n", e, i % 256, i / 256, perSel(), pos256, ech, metUtil, enListe), fflush(stdout), abort(); }
	if (faits % 200 == 0) printf("ecrans compares %u, faux %u\\n", faits, faux);
}
int main() {""", 1)
open(p, 'w', encoding='utf8').write(s)
