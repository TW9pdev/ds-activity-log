// Journal d'activité DS - musiques de fond lues sur la carte. GPL-3.0-or-later.
// _nds/journal_musiques.bin (créé par outils/convertir_sons.py) : blocs ADPCM stéréo indépendants,
// décodés dans un tampon que la puce sonore lit en boucle. Un minuteur donne la position de lecture.
#include "musique.h"
#include <nds.h>
#include <initializer_list>
#include <stdio.h>
#include <algorithm>
#include <string.h>

enum { ECH = 320, OCTETS = 4 + ECH / 2, BLOC = OCTETS * 2, NB = 128, ANNEAU = ECH * NB, PAR_IMAGE = 16, FONDU = 16 };
struct Piste { u32 debut, blocs, boucle, volume; };
static struct { char marque[4]; u32 nb, freq; Piste p[4]; } tete;
static s16 anneau[2][ANNEAU] __attribute__((aligned(32)));
static u8 lu[BLOC * PAR_IMAGE] __attribute__((aligned(32)));
static FILE* f; static int piste = SANS_MUSIQUE, voulue = SANS_MUSIQUE, canal[2] = { -1, -1 }, fondu, volAct;
static u32 bloc, tic, cycles; static s64 ecrit, joue;

static const u16 PAS[89] = { 7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767 };
static const s8 SUITE[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
static void decoder(const u8* s, s16* d) {
	int p = (s16)(s[0] | s[1] << 8), i = s[2] > 88 ? 88 : s[2]; s += 4;
	for (int k = 0; k < ECH; k++) {
		const int c = k & 1 ? *s++ >> 4 : *s & 15, pas = PAS[i]; int e = pas >> 3;
		if (c & 4) e += pas; if (c & 2) e += pas >> 1; if (c & 1) e += pas >> 2;
		p += c & 8 ? -e : e; if (p > 32767) p = 32767; if (p < -32767) p = -32767;
		i += SUITE[c & 7]; if (i < 0) i = 0; if (i > 88) i = 88; *d++ = p;
	}
}
static void abandonner() { fclose(f); f = NULL; }   // fichier illisible : l'application continue sans musique
static bool valide() {
	if (memcmp(tete.marque, "JMU1", 4) || tete.nb < 2 || tete.nb > 4 || tete.freq < 8000 || tete.freq > 48000 || fseek(f, 0, SEEK_END)) return false;
	const u32 taille = ftell(f);
	for (u32 k = 0; k < tete.nb; k++) { const Piste& P = tete.p[k]; if (P.debut > taille || !P.blocs || P.blocs > (taille - P.debut) / BLOC || P.boucle >= P.blocs || P.volume > 127) return false; }
	return true;
}
static void arreter() { for (int& c : canal) { if (c >= 0) soundKill(c); c = -1; } piste = SANS_MUSIQUE; }
static bool remplir(int n) {   // ajoute n blocs (au plus PAR_IMAGE)
	const Piste& P = tete.p[piste];
	while (n > 0) {
		if (bloc >= P.blocs) { bloc = P.boucle; if (fseek(f, P.debut + bloc * BLOC, SEEK_SET)) return false; }
		int m = P.blocs - bloc; if (m > n) m = n;
		if (fread(lu, BLOC, m, f) != (size_t)m) return false;
		for (int k = 0; k < m; k++, ecrit += ECH) for (int c = 0; c < 2; c++) {
			s16* d = anneau[c] + ecrit % ANNEAU; decoder(lu + k * BLOC + c * OCTETS, d); DC_FlushRange(d, ECH * 2);
		}
		bloc += m; n -= m;
	}
	return true;
}
static void volume(int v) { if (v == volAct) return; volAct = v; for (int c : canal) if (c >= 0) soundSetVolume(c, v); }
static void demarrer(int p) {
	piste = p; bloc = 0; ecrit = joue = 0; cycles = 0;
	bool ok = !fseek(f, tete.p[p].debut, SEEK_SET); for (int i = 0; ok && i < NB - 8; i += 8) ok = remplir(8);
	if (!ok) { arreter(); abandonner(); return; }
	volAct = tete.p[p].volume; tic = cpuGetTiming();
	for (int c = 0; c < 2; c++) canal[c] = soundPlaySample(anneau[c], SoundFormat_16Bit, sizeof(anneau[c]), tete.freq, volAct, c ? 127 : 0, true, 0);
	if (canal[0] < 0 || canal[1] < 0) { arreter(); abandonner(); }
}
void musOuvrir() {
	for (const char* c : { "sd:/_nds/journal_musiques.bin", "fat:/_nds/journal_musiques.bin" }) if ((f = fopen(c, "rb"))) break;
	if (!f) return;
	if (fread(&tete, sizeof(tete), 1, f) != 1 || !valide()) { abandonner(); return; }
	cpuStartTiming(0);
}
void musJouer(int p) { voulue = p; }
void musMaj(bool muet, int charge) {
	if (!f) return;
	if (voulue != piste) {
		if (piste == SANS_MUSIQUE || ++fondu >= FONDU) { arreter(); fondu = 0; if (voulue != SANS_MUSIQUE) { demarrer(voulue); } return; }
	} else fondu = 0;
	if (piste == SANS_MUSIQUE) return;
	// Position exacte : le son et le minuteur partent de la même horloge
	const u32 t = cpuGetTiming(), parEch = 2 * (0x1000000 / tete.freq); cycles += t - tic; tic = t; joue += cycles / parEch; cycles %= parEch;
	if (ecrit < joue + ECH) ecrit = (joue / ECH + 3) * ECH;   // longue attente : on reprend juste devant la lecture
	int n = (joue + ANNEAU - 4 * ECH - ecrit) / ECH; if (n > PAR_IMAGE) n = PAR_IMAGE;
	if (charge) n = ecrit - joue > (charge > 1 ? ANNEAU / 4 : ANNEAU / 2) ? 0 : std::min(n, 4);
	if (n >= 4 && !remplir(n)) { arreter(); abandonner(); return; }
	volume(muet ? 0 : (int)tete.p[piste].volume * (FONDU - fondu) / FONDU);
}
