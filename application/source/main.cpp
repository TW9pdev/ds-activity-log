// Journal d'activité DS - écrans et commandes. GPL-3.0-or-later.
#include "gfx.h"
#include "donnees.h"
#include "textes.h"
#include <fat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define VERSION "9"   // affichée dans la fenêtre des langues
#include <algorithm>
#include "haut_accueil_raw.h"
#include "bas_accueil_raw.h"
#include "bas_stats_raw.h"
#include "haut_liste_raw.h"
#include "haut_graph_raw.h"
#include "haut_logi_raw.h"
#include "bas_logi_raw.h"
#include "bas_class_raw.h"
#include "cal00_spr.h"
#include "cal01_spr.h"
#include "cal10_spr.h"
#include "sons.h"
#include "musique.h"
#include "cal11_spr.h"
#include "cour1_spr.h"
#include "cour2_spr.h"
#include "cour3_spr.h"
#include "fleche_spr.h"
#include "ds_spr.h"
#include "jeu_spr.h"
#include "courb_spr.h"
#include "ds_g_spr.h"
#include "photo_g_spr.h"
#include "photo_p_spr.h"

static const u16 VERT = C8(24,172,146), VERTF = C8(0,112,92), TRAIT = C8(126,214,206), ENCRE = C8(62,62,72), GRIS = C8(150,156,160),
	BLANC = C8(255,255,255), ROUGE = C8(214,44,76), BLEU = C8(40,96,206), PAPIER = C8(253,254,254),
	BVERT = C8(182,236,172), BCORAIL = C8(247,190,164);
static int langue = 1;                     // rang dans LANGUES
static const char* tr(Texte t, int k = 0) { const char* s = LANGUES[langue].t[t]; while (k--) s += strlen(s) + 1; return s; }   // k : morceau d'un texte découpé

enum Ecran { ACCUEIL, STATS, LOGI, CLASS };
static Ecran ecran = ACCUEIL;
static int aujourdhui, heureAct;
static bool salH = true, salB = true;      // écrans à redessiner
static int centre;                         // période au milieu de celles qu'on garde dessinées
static u32 version = 1;                    // change quand les périodes déjà dessinées sont à refaire
static bool salT, salG, salM, salA, salF, salP;   // Statistiques, seulement : titre, graphique, molette, « Aujourd'hui », flèches, bas
static int salL = -1;                      // liste : tranche en cours, dessinée en quatre images puis montrée d'un coup

// ---------------------------------------------------------------- sons courts
// Convertis par outils/convertir_sons.py (ADPCM, 32 kHz)
#define SON(n) (n##_adp_size ? soundPlaySample(n##_adp, SoundFormat_ADPCM, n##_adp_size, 32000, VOL_##n, 64, false, 0) : -1)   // sans fichier de son : silence
static void image() { swiWaitForVBlank(); musMaj(keysHeld() & KEY_LID); }   // console fermée : silence

// ---------------------------------------------------------------- textes
static char bf[8][96]; static int bi;
static char* tampon() { return bf[bi = (bi + 1) & 7]; }
static const char* duree(u64 im, bool inc = false) { char* s = tampon(); u32 m = minutes(im); snprintf(s, 96, "%s%lu:%02lu", inc ? "≥ " : "", (unsigned long)m / 60, (unsigned long)m % 60); return s; }
static const char* nombre(u32 n) {
	char* s = tampon(); if (n < 1000) snprintf(s, 96, "%lu", (unsigned long)n); else snprintf(s, 96, "%lu %03lu", (unsigned long)n / 1000, (unsigned long)n % 1000); return s;
}
static const char* dateTxt(int jour) { char* s = tampon(); int a, m, j; dateDe(jour, a, m, j); char* o = s;
	for (const char* f = tr(T_DATE); *f; f++) if (*f == 'j' || *f == 'm') o += sprintf(o, "%02d", *f == 'j' ? j : m); else if (*f == 'a') o += sprintf(o, "%04d", a); else *o++ = *f;
	*o = 0; return s;
}
static const char* moisAn(int p, bool haut) {   // mois et année, dans l'ordre de la langue
	if ((tr(T_ANNEE, 1)[0] == 'm') == haut) return tr(T_MOIS, p % 12);
	char* s = tampon(); snprintf(s, 96, tr(T_ANNEE), p / 12); return s;
}
static const char* logiciels(int n, const char* d) { char* s = tampon(); const int k = snprintf(s, 64, tr(T_LOGICIELS, n > 1), n); snprintf(s + k, 96 - k, " / %s", d); return s; }
static u16 coulJour(int js) { return js == 6 ? ROUGE : js == 5 ? BLEU : ENCRE; }
static void dateJour(const Police* p, int x, int y, int jour, int al, u16 c = ENCRE) {   // 01/05/2011 (dim)
	const char* d = dateTxt(jour); const int js = (jour + 3) % 7; const u16 cj = c == ENCRE ? coulJour(js) : c;
	const int a = largeur(p, d), b = largeur(p, " ("), e = largeur(p, tr(T_JOURS, js)), f = largeur(p, ")"), w = a + b + e + f;
	if (al == DROITE) x -= w; else if (al == CENTRE) x -= w / 2;
	texte(p, x, y, d, c); texte(p, x + a, y, " (", c); texte(p, x + a + b, y, tr(T_JOURS, js), cj); texte(p, x + a + b + e, y, ")", c);
}

// ---------------------------------------------------------------- stylet
static touchPosition st, st0; static bool tenu, posé, laché; static int depl, pose;   // pose : images passées stylet posé sans bouger
static inline bool dans(const touchPosition& t, int x, int y, int w, int h) { return t.px >= x && t.px < x + w && t.py >= y && t.py < y + h; }
static bool appui(int x, int y, int w, int h) { return tenu && dans(st0, x, y, w, h) && dans(st, x, y, w, h); }
static bool tape(int x, int y, int w, int h) { return laché && dans(st0, x, y, w, h) && dans(st, x, y, w, h); }

// ---------------------------------------------------------------- icônes de jeux
static void icone(int t, int x, int y) {
	if (titres[t]->aIcone) icone32(titres[t]->icone, titres[t]->pal, x, y);
	else { rond(x, y, 32, 32, 3, C8(226,232,232)); texte(p15, x + 16, y + 22, "?", GRIS, CENTRE); }
}
static void photo(int t, bool grande, int x, int y) {
	if (grande) sprite(photo_g_spr, x, y); else sprite(photo_p_spr, x, y);
	const int cx = x + (grande ? 32 + 0 : 23), cy = y + (grande ? 35 - 4 : 24 - 3);
	if (t >= 0 && titres[t]->aIcone) iconePhoto(titres[t]->icone, titres[t]->pal, cx, cy, grande ? 336 : 240, grande ? 4046 : 4056, grande ? 641 : 570);
	else sprite(ds_spr, cx - 6, cy - 6, false, 14);
}

// ---------------------------------------------------------------- fenêtre de message
static struct { bool vue; int n; const char* l[9]; const char* oui; const char* non; void (*fait)(); void (*refus)(); char s[1200]; } boite;
static void message(void (*f)(), const char* oui, const char* non, const char* t, void (*refus)() = NULL) {
	boite.vue = true; boite.n = couper(p12, t, 220, boite.s, sizeof(boite.s), boite.l, 9); boite.oui = oui; boite.non = non; boite.fait = f; boite.refus = refus; salB = true; SON(avis);
}
static void dessinerBoite() {
	rect(0, 0, 256, 192, C8(30,60,60), 15); const int h = 50 + boite.n * 15, y = 96 - h / 2;
	carte(10, y, 236, h, 6); cadre(13, y + 3, 230, h - 6, 4, 1, TRAIT);
	for (int i = 0; i < boite.n; i++) texte(p12, 128, y + 22 + i * 15, boite.l[i], ENCRE, CENTRE, 224);
	const int by = y + h - 30;
	if (boite.non) {
		rond(22, by, 100, 22, 4, appui(22, by, 100, 22) ? VERTF : C8(120,160,150)); texteA(p12, 72, by + 15, boite.non, BLANC, CENTRE, 94);
		rond(134, by, 100, 22, 4, appui(134, by, 100, 22) ? VERTF : VERT); texteA(p12, 184, by + 15, boite.oui, BLANC, CENTRE, 94);
	} else { rond(78, by, 100, 22, 4, appui(78, by, 100, 22) ? VERTF : VERT); texte(p12, 128, by + 15, boite.oui, BLANC, CENTRE); }
}
static void gererBoite(u32 t) {
	const int h = 50 + boite.n * 15, by = 96 - h / 2 + h - 30; int r = 0;
	if (boite.non) { if (tape(22, by, 100, 22) || t & KEY_B) r = 2; if (tape(134, by, 100, 22) || t & KEY_A) r = 1; }
	else if (tape(78, by, 100, 22) || t & (KEY_A | KEY_B)) r = 1;
	if (r) { void (*f)() = r == 1 ? boite.fait : boite.refus; boite.vue = false; salH = salB = true; if (r == 1) SON(bouton); else SON(annuler); if (f) f(); }
}

// ---------------------------------------------------------------- fiche d'un logiciel (écran du haut)
enum { CR_UTIL, CR_TOTAL, CR_MOYEN, CR_PREM, CR_DERN, NCR };
static u64 valeur(const Titre* t, int c) {
	const u32 connues = t->util - t->inconnues;
	return c == CR_UTIL ? t->util : c == CR_TOTAL ? t->images : c == CR_MOYEN ? (connues ? t->sures / connues : 0) : c == CR_PREM ? (t->premiere == ~0u ? 0 : t->premiere / 24) : t->derniere / 24;
}
static u64 comparable(const Titre* t, int c) { u64 v = valeur(t, c); return c == CR_TOTAL || c == CR_MOYEN ? minutes(v) : v; }
static bool sansDuree(const Titre* t, int c) { return t->inconnues == t->util && (c == CR_MOYEN || !t->images); }   // affiché « ? »
static bool sansDate(const Titre* t) { return t->premiere == ~0u; }   // toutes ses dates sont ignorées
static int rang(int i, int c) { int r = 1; const u64 v = comparable(titres[i], c); for (Titre* t : titres) if (t->util && comparable(t, c) > v) r++; return r; }
static void fiche(int i) {
	fond(haut_logi_raw); static const Texte e[5] = { T_F_TOTAL, T_UTILS, T_F_MOYEN, T_F_PREMIERE, T_F_DERNIERE };
	for (int k = 0; k < 5; k++) texteA(p11, 134, 85 + k * 20, tr(e[k]), ENCRE, DROITE, 114);
	if (i < 0) { texteA(p12, 133, 45, tr(titres.empty() ? T_AUCUN : T_CHOISIR), GRIS, CENTRE, 190); return; }
	const Titre* t = titres[i]; carte(33, 25, 38, 38, 4); icone(i, 36, 28);
	char b[400]; strncpy(b, t->nom, 399); b[399] = 0; char* l[4]; int n = 0;
	for (char* p = strtok(b, "\n"); p && n < 4; p = strtok(NULL, "\n")) l[n++] = p;
	const int pas = n > 3 ? 13 : 16, y = 47 - (n - 1) * pas / 2;
	for (int k = 0; k < n; k++) texte(n > 3 ? p10 : p12, 156, y + k * pas, l[k], ENCRE, CENTRE, 160);
	const bool inc = t->inconnues;
	texte(p12, 145, 85, sansDuree(t, CR_TOTAL) ? "?" : duree(t->images, inc), ENCRE); texte(p12, 145, 105, nombre(t->util), ENCRE);
	texte(p12, 145, 125, sansDuree(t, CR_MOYEN) ? "?" : duree(valeur(t, CR_MOYEN)), ENCRE);
	texte(p12, 145, 145, sansDate(t) ? "?" : dateTxt(t->premiere / 24), ENCRE); texte(p12, 145, 165, sansDate(t) ? "?" : dateTxt(t->derniere / 24), ENCRE);
	static const u8* const cour[3] = { cour1_spr, cour2_spr, cour3_spr }; static const u8 crit[3] = { CR_TOTAL, CR_UTIL, CR_MOYEN };
	for (int k = 0; k < 3; k++) { int r = rang(i, crit[k]); if (r <= 3 && comparable(t, crit[k])) sprite(cour[r - 1], 215, 72 + k * 20); }
}

// ---------------------------------------------------------------- accueil
static int selAcc = -1; static int dernierJoue = -1; static char proprio[80];
static void accueilHaut() {
	fond(haut_accueil_raw); texteA(p16, 250, 18, tr(T_TITRE), VERT, DROITE, 176); texteA(p12, 130, 115, tr(T_UTILS), ENCRE, CENTRE, 118); texteA(p12, 130, 149, tr(T_TEMPS), ENCRE, CENTRE, 118); dateJour(p13, 222, 64, aujourdhui, DROITE);
	texteA(p12, 130, 95, proprio, ENCRE, CENTRE, 150);
	u64 tot = 0; u32 util = 0; int n = 0; bool inc = false; for (Titre* t : titres) if (t->util) { n++; util += t->util; tot += t->images; inc |= t->inconnues; }
	char b[64]; snprintf(b, 64, tr(T_TOTAL), nombre(util)); texteA(p12, 126, 132, b, ENCRE, CENTRE, 122);
	const char* d = logiciels(n, inc && !tot ? "?" : duree(tot, inc)); texte(ajuste(p12, d, 122), 124, 166, d, ENCRE, CENTRE, 134);
	photo(dernierJoue, true, 187, 104);
}
static void accueilBas() {
	fond(bas_accueil_raw); texteA(p19, 156, 51, tr(T_STATS), ENCRE, CENTRE, 140); texteA(p19, 168, 131, tr(T_LOGI), ENCRE, CENTRE, 134); texteA(p13, 128, 182, tr(T_QUITTER), VERT, CENTRE, 194);
	const char* c = LANGUES[langue].code; const char C[3] = { (char)(c[0] - 32), (char)(c[1] - 32), 0 };   // bouton de langue
	rond(230, 169, 23, 17, 3, appui(226, 164, 30, 28) ? C8(206,236,230) : BLANC); cadre(230, 169, 23, 17, 3, 1, VERT); texte(p10, 242, 181, C, VERTF, CENTRE);
	if (selAcc == 0 || appui(14, 9, 216, 70)) cadre(14, 9, 216, 70, 5, 2, VERT);
	if (selAcc == 1 || appui(26, 89, 216, 70)) cadre(26, 89, 216, 70, 5, 2, VERT);
}

// ---------------------------------------------------------------- statistiques
static int ech = JOUR, perMin, perMax, selJour; static int pos256, vit; static bool glisse; static int posDep;
static bool enListe, metUtil; static int defil; static std::vector<Ligne> liste; static int listeCle = -1;
static int perSel() { return (pos256 + 128) >> 8; }
static void reglerEchelle() {
	int prem = aujourdhui; if (!parties.empty()) prem = std::min<int>(prem, parties[0].heure / 24);
	if (!tranches.empty()) prem = std::min<int>(prem, tranches[0].heure / 24);
	perMin = periodeDe(ech, prem - 31); perMax = periodeDe(ech, aujourdhui);
	int p = periodeDe(ech, selJour); if (p > perMax) p = perMax; if (p < perMin) p = perMin;
	pos256 = p << 8; vit = 0; glisse = false; defil = 0; version++; salH = salB = true;
}
static void retenirJour() {
	int p = perSel(); if (periodeDe(ech, selJour) == p) return;
	int a, b; bornes(ech, p, a, b); selJour = p == perMax ? aujourdhui : a;
}
static void perTxt(int p, char* h, char* b, int& js) {   // deux lignes de la molette
	int a, z; bornes(ech, p, a, z); js = -1; h[0] = b[0] = 0;
	if (ech == JOUR) { strcpy(h, dateTxt(p)); js = (p + 3) % 7; }
	else if (ech == SEMAINE) { sprintf(h, tr(T_SEMAINE), dateTxt(a)); sprintf(b, tr(T_SEMAINE, 1), dateTxt(z - 1)); }
	else if (ech == MOIS) { strcpy(h, moisAn(p, true)); strcpy(b, moisAn(p, false)); }
	else sprintf(h, tr(T_ANNEE), p);
}
static u32 echelleMax(int p) {   // maximum rond de l'axe vertical
	static const u16 H[] = { 60, 120, 240, 360, 480, 720, 1440, 2400, 4800, 9600, 19200, 44640 };
	static const u16 U[] = { 4, 10, 20, 40, 100, 200, 400, 1000, 2000, 4000, 10000, 60000 };
	u32 m = 0; for (int k = -1; k < 2; k++) { const Resume& s = resume(ech, p + k); for (int i = 0; i < s.n; i++) { u32 v = metUtil ? s.util[i] : minutes(s.images[i]); if (v > m) m = v; } }
	if (!metUtil && ech == JOUR) return 60;
	for (int i = 0; i < 12; i++) { u32 v = metUtil ? U[i] : H[i]; if (v >= m) return v; }
	return m;
}
static void axe(char* s, u32 v) { if (metUtil) sprintf(s, "%lu", (unsigned long)v); else { const bool min = v % 60 || ech == JOUR; sprintf(s, "%lu %s", (unsigned long)(min ? v : v / 60), tr(T_UNITES, !min)); } }

static const int GX = 24, GL = 208, GH = 66, GB = 164;   // zone du graphique
static void barres(int p, int x, u32 maxi) {
	const Resume& r = resume(ech, p);
	#define BX(i) (x + (i) * GL / r.n)
	const u16 f1 = metUtil ? C8(58,200,110) : C8(240,186,164), f2 = metUtil ? C8(20,126,62) : C8(196,104,58), f3 = metUtil ? C8(130,236,164) : C8(255,222,208);
	for (int i = 0; i < r.n; i++) {
		const u32 v = metUtil ? r.util[i] : r.images[i]; if (!v) continue;
		int h = (u64)v * (GB - GH - 6) / (metUtil ? maxi : maxi * 3590ull); if (h < 1) h = 1; if (h > GB - GH - 1) h = GB - GH - 1;
		int w = GL / r.n - 2; if (w > 14) w = 14; if (w < 4) w = 4; const int bx = (BX(i) + BX(i + 1) - w) / 2, g = (w * 5 + 4) / 9;
		for (int c = 0; c < w; c++) {   // le dessus est un losange dont la pointe basse touche l'arête
			const int bas = (c < g ? g - 1 - c : c - g) / 2, haut = std::min(c, w - 1 - c) / 2 + (w > 8), y = std::max(GB - h - bas, GH + 1);
			rect(bx + c, y, 1, GB - y, c < g ? f1 : f2); rect(bx + c, std::max(y - haut, (int)GH), 1, std::min(haut + 1, GB - y + haut), f3);
		}
	}
}
static void panneau(int p, int x) {   // tout sauf les barres
	const Resume& r = resume(ech, p); int j0, j1; bornes(ech, p, j0, j1);
	rect(x, 46, GL, GH - 46, PAPIER); rect(x, GB, GL, 184 - GB, PAPIER);
	for (int i = 0; i < r.n; i++) {
		u16 c = i & 1 ? C8(236,238,240) : C8(228,232,234); bool act;
		if (ech == JOUR) { c = i < 2 || i > 21 ? C8(222,222,250) : i < 6 || i > 18 ? C8(230,232,236) : C8(253,251,212); act = p == aujourdhui && i == heureAct; }
		else if (ech == ANNEE) act = p * 12 + i == periodeDe(MOIS, aujourdhui);
		else { const int js = (j0 + i + 3) % 7; if (js == 5) c = C8(222,226,250); if (js == 6) c = C8(252,226,228); act = j0 + i == aujourdhui; }
		if (act) c = C8(252,244,130);
		rect(BX(i), GH, BX(i + 1) - BX(i), GB - GH, c); if (i) rect(BX(i), GH, 1, GB - GH, C8(206,214,218), 14);
	}
	for (int k = 1; k < 4; k++) rect(x, GH + (GB - GH) * k / 4, GL, 1, k == 2 ? C8(170,206,204) : C8(204,220,220), 20);
	sprite(metUtil ? jeu_spr : ds_spr, x + GL / 2 - 56, GH + 6, false, 12);
	texte(p12, x + GL / 2 - 40, GH + 17, tr(metUtil ? T_UTILS : T_TEMPS), metUtil ? C8(58,190,104) : VERT, GAUCHE, 150, 13);
	rect(x, GH - 1, GL, 1, TRAIT); rect(x, GB, GL, 1, VERT);
	if (ech == JOUR) dateJour(p12, x + GL - 6, 60, p, DROITE);
	else { char h[64], b[64], s[140]; int js; perTxt(p, h, b, js); snprintf(s, 140, "%s %s", h, b); texte(p12, x + GL - 6, 60, s, ENCRE, DROITE); }
	if (ech == JOUR) for (int i = 1; i < 24; i++) if (i % 6) rect(BX(i), GB + 2, 2, 1, VERT, 20);
	for (int i = 0; i < r.n; i++) {
		char s[16] = ""; int cx = BX(i); u16 c = ENCRE;
		if (ech == JOUR) { if (i && i % 6 == 0) sprintf(s, "%d:00", i); }
		else {
			cx = (BX(i) + BX(i + 1)) / 2;
			if (ech == SEMAINE) { strcpy(s, tr(T_JOURS, i)); c = coulJour(i); }
			else if (ech == MOIS) { if (i == 9 || i == 19 || i == r.n - 1) sprintf(s, "%d", i + 1); }   // comme sur la 3DS : 10, 20 et le dernier jour
			else strcpy(s, tr(T_INITIALES, i));
		}
		if (s[0]) { if (ech == JOUR || ech == MOIS) triangle(cx, GB + 2, 3, false, VERT); const int t = cx + largeur(p10, s) / 2 - (x + GL - 1); texte(p10, t > 0 ? cx - t : cx, 179, s, c, CENTRE); }
	}
}
// Panneaux et cases de la molette déjà dessinés. "version" change quand tout est à refaire.
struct Garde { u32 version; int per, ech; bool util; u8 moities; u32 vu; };   // moities : 2 = image complète
static Garde gPan[NPAN], gCase[NCASE]; static u32 noImage;   // vu : dernière image qui s'en est servie, jamais remplacée pendant celle-ci 
static int chercherGarde(const Garde* g, int n, int per, bool util) { for (int i = 0; i < n; i++) if (g[i].version == version && g[i].per == per && g[i].ech == ech && g[i].util == util) return i; return -1; }
static int placeGarde(Garde* g, int n, int per, bool util) {   // remplace une image périmée, sinon la plus éloignée
	int m = 0, dm = -1; for (int i = 0; i < n; i++) { if (g[i].vu == noImage) continue; const int d = g[i].version != version || g[i].ech != ech || g[i].util != util ? 1 << 30 : abs(g[i].per - centre); if (d > dm) dm = d, m = i; }
	g[m] = { version, per, ech, util, 0, noImage }; return m;
}
static const u16 BUTIL = C8(82,200,122), BTEMPS = C8(236,146,126);
static void cadrePhoto() { if (metUtil) sprite(photo_p_spr, 3, 0); else sprite(photo_p_spr, 206, 0, true); }   // à gauche ou à droite selon la mesure, comme sur la 3DS
static u16* panneauGarde(int q, bool moitie = false) {   // dessiné dans la zone du graphique, recomposée ensuite ; une moitié à la fois si rien ne presse
	int i = chercherGarde(gPan, NPAN, q, metUtil);
	if (i < 0) {
		i = placeGarde(gPan, NPAN, q, metUtil); int m = -1;   // sauf pour les mois, deux périodes passées ne diffèrent que par la date
		if (ech != MOIS && q != perMax) for (int k = 0; k < NPAN; k++) { const Garde& g = gPan[k]; if (k != i && g.version == version && g.ech == ech && g.util == metUtil && g.moities == 2 && g.per != perMax) m = k; }
		if (m >= 0) {
			dmaCopyWords(3, reserve(true, m) + (GH - 46) * GPL, reserve(true, i) + (GH - 46) * GPL, (184 - GH) * GPL * 2);
			zone(GX, 46, GX + GL, GH); panneau(q, GX); zoneEntiere(); garder(reserve(true, i), GX, 46, GPL, GH - 46); gPan[i].moities = 2;
		}
	}
	gPan[i].vu = noImage;
	while (gPan[i].moities < 2) {
		const int y = gPan[i].moities++ ? 115 : 46; zone(GX, y, GX + GL, y + 69); panneau(q, GX); zoneEntiere(); garder(reserve(true, i) + (y - 46) * GPL, GX, y, GPL, 69);
		if (moitie) break;
	}
	return reserve(true, i);
}
static int panX(int q) { return GX + (q - (pos256 >> 8)) * GL - (pos256 & 255) * GL / 256; }
static bool panVisible(int q) { return panX(q) < 256 && panX(q) + GL > 0 && q >= perMin - 1 && q <= perMax; }
static void graphique() {
	static_assert(GL == GPL, "panneau");
	const int k = pos256 >> 8; const u32 m = echelleMax(perSel()); u16* v[4]; int X[4]; bool trou = false;
	for (int i = 0; i < 4; i++) { const int q = k - 1 + i; X[i] = panX(q); v[i] = panVisible(q) ? panneauGarde(q) : NULL; trou |= !v[i] && X[i] < 256 && X[i] + GL > 0; }
	zone(0, 46, 256, 184); if (trou) fond(haut_graph_raw); nettoyer(46, 184);   // sinon les panneaux couvrent tout
	for (int i = 0; i < 4; i++) if (v[i]) reposer(v[i], X[i], 46, GPL, GPH);
	for (int i = 0; i < 4; i++) if (X[i] > 0 && X[i] < 256) rect(X[i], 46, 1, 138, TRAIT);
	for (int i = 0; i < 4; i++) if (v[i]) barres(k - 1 + i, X[i], m);
	assombrir(0, 46, GX, 138, C8(70,140,140)); assombrir(GX + GL, 46, 256 - GX - GL, 138, C8(70,140,140));
	rect(0, GH - 1, 256, 1, VERT); rect(0, GB, 256, 1, VERT);
	static char ax[3][24]; static char* unite[3]; static u32 axeM = ~0u, axeV; static int axeC;   // textes de l'axe, gardés tant que rien ne change
	if (axeM != (u32)m || axeV != version || axeC != ech * 2 + metUtil) {
		axeM = m; axeV = version; axeC = ech * 2 + metUtil;
		for (int i = 0; i < 3; i++) { axe(ax[i], m * (2 - i) / 2); unite[i] = largeur(p9, ax[i]) > 254 - GX - GL ? strchr(ax[i], ' ') : NULL; if (unite[i]) *unite[i]++ = 0; }
	}
	for (int i = 0; i < 3; i++) {   // trop large pour la marge : l'unité passe dessous, sans couvrir le graphique
		const int y = (i == 0 ? GH + 10 : i == 1 ? (GH + GB) / 2 + 6 : GB - 2) - (unite[i] ? i == 0 ? 1 : i == 2 ? 9 : 0 : 0);
		if (unite[i]) texte(p9, 254, y + 9, unite[i], ENCRE, DROITE, 254 - GX - GL); texte(p9, 254, y, ax[i], ENCRE, DROITE);
	}
	zone(0, 46, 256, 54); cadrePhoto(); zoneEntiere(); triangle(128, 42, 6, true, metUtil ? BUTIL : BTEMPS);   // la bulle et la photo dépassent sur le graphique
}
static void titreStats(bool tout = true);
static void statsHaut() {
	const int p = perSel(); const Resume& r = resume(ech, p);
	if (enListe) {
		fond(haut_liste_raw); const int cle = ech << 28 ^ p; if (cle != listeCle) { lignes(ech, p, liste); listeCle = cle; }
		if (ech == JOUR) dateJour(p13, 128, 21, p, CENTRE); else { char h[64], z[64], s[140]; int js; perTxt(p, h, z, js); snprintf(s, 140, "%s %s", h, z); texte(largeur(p13, s) > 192 ? p12 : p13, 128, 21, s, ENCRE, CENTRE, 196); }
		rect(32, 27, 194, 1, TRAIT); bandeau(32, 29, 194, 14, BVERT); sprite(jeu_spr, 35, 30); texteA(p12, 128, 41, tr(T_UTILS), ENCRE, CENTRE, 150);
		rect(32, 44, 194, 1, TRAIT); texte(p12, 222, 57, nombre(r.totUtil), ENCRE, DROITE);
		rect(32, 60, 194, 1, TRAIT); bandeau(32, 62, 194, 14, BCORAIL); sprite(ds_spr, 35, 63); texteA(p12, 128, 74, tr(T_TEMPS), ENCRE, CENTRE, 150);
		rect(32, 77, 194, 1, TRAIT); texteA(p12, 222, 90, logiciels(r.logiciels, r.inconnue && !r.totImages ? "?" : duree(r.totImages, r.inconnue)), ENCRE, DROITE, 186);
		rect(32, 93, 194, 1, TRAIT);
		if (liste.empty()) texteA(p12, 128, 122, tr(T_AUCUN), GRIS, CENTRE, 186);
		for (int i = defil; i < (int)liste.size() && i < defil + 6; i++) {
			const int y = 95 + (i - defil) * 19; const Ligne& l = liste[i]; const Titre* t = titres[l.t];
			if (t->aIcone) icone16(t->icone, t->pal, 34, y); else texte(p12, 42, y + 13, "?", GRIS, CENTRE);
			const char* d = l.inconnue && !l.images ? "?" : duree(l.images, l.inconnue);
			texte(p12, 222, y + 13, d, ENCRE, DROITE); texte(p10, 54, y + 12, t->court, ENCRE, GAUCHE, 160 - largeur(p12, d)); rect(32, y + 17, 194, 1, TRAIT);
		}
		return;
	}
	fond(haut_graph_raw); titreStats(); graphique();
}
static void titreStats(bool tout) {   // tout = false : seul le texte de la bulle a changé
	const Resume& r = resume(ech, perSel()); static int lance; if (metUtil && r.lance != lance) tout = true; lance = r.lance;   // la photo change aussi
	zone(0, 0, 256, 46); if (tout) fond(haut_graph_raw);
	if (!metUtil) {   // le logiciel le plus utilisé de la période, comme sur la 3DS
		if (tout) { rond(5, 4, 198, 38, 5, BTEMPS); cadrePhoto(); sprite(ds_g_spr, 218, 8); } else rect(10, 4, 188, 38, BTEMPS);
		if (r.favori < 0) texteA(p12, 104, 27, tr(T_AUCUN), BLANC, CENTRE, 180);
		else {
			const Titre* t = titres[r.favori]; sprite(courb_spr, 10, 15); rond(32, 5, 36, 36, 3, BLANC); icone(r.favori, 34, 7);
			char b[400]; strncpy(b, t->nom, 399); b[399] = 0; char* l[4]; int n = 0; for (char* q = strtok(b, "\n"); q && n < 3; q = strtok(NULL, "\n")) l[n++] = q;
			const int pas = n > 2 ? 12 : 16, y = (n > 2 ? 27 : 28) - (n - 1) * pas / 2;
			bool petit = n > 2; for (int k = 0; k < n; k++) petit |= largeur(p12, l[k]) > 124;
			for (int k = 0; k < n; k++) texte(petit ? p10 : p12, 134, y + k * pas, l[k], BLANC, CENTRE, 124);
		}
		zoneEntiere(); return;
	}
	const char *a = tr(T_CHOISI, ech), *b = tr(T_JUSQUA, ech);
	if (tout) rond(57, 4, 194, 38, 5, BUTIL); else rect(62, 4, 184, 38, BUTIL); const char *v1 = nombre(r.totUtil), *v2 = nombre(r.cumUtil);
	const Police *q = ajuste(p12, a, 118), *q2 = ajuste(q, b, 118); texte(q2, 182, 20, a, BLANC, DROITE, 122); texte(q2, 182, 36, b, BLANC, DROITE, 122); texte(p12, 244, 20, v1, BLANC, DROITE); texte(p12, 244, 36, v2, BLANC, DROITE);
	if (tout) photo(r.lance, false, 3, 0);   // le plus lancé, comme le graphique affiché
	zoneEntiere();
}
static void bAujourdhui() { zone(132, 6, 250, 28); fond(bas_stats_raw); if (appui(132, 6, 118, 22)) rond(132, 6, 118, 22, 3, C8(206,236,230)); texteA(p13, 191, 22, tr(ech == MOIS ? T_CEMOIS : T_AUJ), perSel() == perMax ? GRIS : ENCRE, CENTRE, 110); zoneEntiere(); }
static void caseMolette(int q) {   // dessinée au milieu de la molette, recomposée ensuite
	const int cx = 128; zone(76, 40, 180, 112); rect(76, 40, 104, 72, C8(250,251,252)); rect(76, 40, 1, 72, C8(170,186,186));
	if (q >= perMin) {
		for (int i = 0; i < 20; i++) rect(cx - 52 + i * 104 / 20, 40, 1, i % 10 == 0 ? 7 : i % 5 == 0 ? 5 : 3, C8(170,190,190));
		char h[64], b[64]; int js; perTxt(q, h, b, js); const u16 c = q > perMax ? C8(196,200,204) : ENCRE;
		if (q == perMax) texteA(p10, cx, 62, ech == JOUR ? tr(T_AUJ) : tr(T_CETTE, ech - 1), GRIS, CENTRE, 98);
		if (js >= 0) { texte(p15, cx, 82, h, c, CENTRE); char s[8]; sprintf(s, "(%s)", tr(T_JOURS, js)); texte(p13, cx, 100, s, q > perMax ? c : coulJour(js), CENTRE); }
		else { const Police* f = ech == SEMAINE ? p12 : p15; texteA(f, cx, b[0] ? 82 : 90, h, c, CENTRE, 100); if (b[0]) texteA(f, cx, 100, b, c, CENTRE, 100); }
	}
	zoneEntiere();
}
static u16* caseGarde(int q) {
	int i = chercherGarde(gCase, NCASE, q, false);
	if (i < 0) { i = placeGarde(gCase, NCASE, q, false); gCase[i].moities = 2; caseMolette(q); garder(reserve(false, i), 76, 40, CASEL, CASEH); }
	gCase[i].vu = noImage;
	return reserve(false, i);
}
static void molette() {
	static u8 a[240]; if (!a[0]) for (int i = 0; i < 68; i++) a[67 - i] = a[172 + i] = 6 + i / 5;
	const int k = perSel(); u16* v[5]; int X[5];
	for (int i = 0; i < 5; i++) { X[i] = 76 + (((k - 2 + i) * 256 - pos256) * 104 >> 8); v[i] = X[i] < 248 && X[i] + 104 > 8 ? caseGarde(k - 2 + i) : NULL; }
	zone(8, 40, 248, 112); nettoyer(40, 112); for (int i = 0; i < 5; i++) if (v[i]) reposer(v[i], X[i], 40, CASEL, CASEH);
	voile(8, 40, 68, 72, C8(96,126,130), a, C8(250,251,252)); voile(180, 40, 68, 72, C8(96,126,130), a + 172, C8(250,251,252));
	rect(8, 40, 240, 1, C8(120,150,150), 14); triangle(128, 40, 6, true, VERTF); zoneEntiere();
}
// Dessine d'avance, une par image, les périodes voisines : le prochain déplacement est fluide dès le départ.
// Le dessin passe par l'écran en mémoire : il faut recomposer ensuite. Renvoie 1 (graphique), 2 (molette) ou 0.
static bool complet(const Garde* g, int n, int q, bool util) { const int i = chercherGarde(g, n, q, util); return i >= 0 && g[i].moities == 2; }
static int preparerVoisin(int sens, bool mouv) {
	const int p = perSel(); const int repos[5] = { 0, sens, -sens, 2 * sens, -2 * sens }, route[5] = { 0, sens, 2 * sens, 3 * sens, 0 };
	for (int i = 0; i < 5; i++) {
		const int d = mouv ? route[i] : repos[i];
		if (!enListe && p + d >= perMin - 1 && p + d <= perMax && !complet(gPan, NPAN, p + d, metUtil)) { cible(0); panneauGarde(p + d, true); return 1; }
		if (!complet(gCase, NCASE, p + d, false)) { cible(1); caseGarde(p + d); return 2; }
	}
	return 0;
}
static bool visiblesPrets() {   // tout ce que montre l'image à venir est déjà dessiné
	const int k = pos256 >> 8, c = perSel(); for (int q = c - 1; q <= c + 1; q++) if (!complet(gCase, NCASE, q, false)) return false;
	if (!enListe) for (int q = k - 1; q <= k + 2; q++) if (panVisible(q) && !complet(gPan, NPAN, q, metUtil)) return false;
	return true;
}
static void bFleches();
static void bBas() { zone(0, 172, 256, 192); fond(bas_stats_raw); texteA(p13, 74, 187, tr(T_RETOUR), BLANC, CENTRE, 76); texteA(p13, 191, 187, tr(enListe ? T_GRAPHIQUE : T_LISTE), BLANC, CENTRE, 116);
	if (appui(0, 173, 126, 19)) rect(0, 173, 126, 19, BLANC, 8); if (appui(127, 173, 129, 19)) rect(127, 173, 129, 19, BLANC, 8); zoneEntiere(); }
static int masque() { return appui(132, 6, 118, 22) | (appui(8, 126, 118, 36) || appui(130, 126, 118, 36) ? 1 + appui(130, 126, 118, 36) : 0) << 1 | appui(0, 173, 126, 19) << 3 | appui(127, 173, 129, 19) << 4; }
static void statsBas() {
	fond(bas_stats_raw);
	sprite(ech == JOUR ? cal00_spr : cal01_spr, 8, 7); sprite(ech == ANNEE ? cal10_spr : cal11_spr, 100, 7); texteA(p13, 64, 22, tr(T_PERIODES, ech), ENCRE, CENTRE, 66);
	bAujourdhui(); molette(); bFleches(); bBas();
}
static void bFleches() {
	zone(0, 118, 256, 172); fond(bas_stats_raw);
	if (enListe) {
		const bool hb = defil > 0, bb = defil + 5 < (int)liste.size();
		carte(8, 126, 118, 36, 4); carte(130, 126, 118, 36, 4); if (appui(8, 126, 118, 36) && hb) rond(8, 126, 118, 36, 4, C8(206,236,230)); if (appui(130, 126, 118, 36) && bb) rond(130, 126, 118, 36, 4, C8(206,236,230));
		triangle(67, 138, 12, false, hb ? VERT : C8(210,216,216)); triangle(189, 139, 12, true, bb ? VERT : C8(210,216,216));
	} else for (int i = 0; i < 2; i++) {   // temps de jeu à droite, comme sur la 3DS
		const int x = i ? 8 : 130; carte(x, 126, 118, 36, 4); if (metUtil == (i == 1)) { rond(x + 4, 134, 110, 20, 3, i ? BVERT : BCORAIL); }
		sprite(i ? jeu_spr : ds_spr, x + (i ? 6 : 8), 138); const char* s = tr(i ? T_UTILS : T_TEMPS); const Police* q = ajuste(p12, s, 91); texte(q, x + (i ? 67 : 66), q == p12 ? 149 : 148, s, ENCRE, CENTRE, 91);
	}
	zoneEntiere();
}

static void aller(Ecran e);
static void statsMaj(u32 t, u32 rep) {
	const int avant = perSel(), p0 = pos256;
	if (posé && dans(st0, 4, 36, 248, 80)) { glisse = true; posDep = pos256; vit = 0; }
	if (glisse && tenu) { int n = posDep - (st.px - st0.px) * 256 / 104; vit = (vit + (n - pos256)) / 2; pos256 = n; }
	else if (glisse) {
		glisse = false;
		if (depl < 5) { const int c = (st.px - 128 + 52 + 1040) / 104 - 10; vit = 0; if (c) { pos256 += c; posDep = perSel() + c; } else posDep = perSel(); }
		else posDep = perSel() + (vit > 256 || vit < -256 ? vit / 48 : vit > 20 ? (pos256 & 255) < 128 : vit < -20 ? -((pos256 & 255) >= 128) : 0);
	}
	if (!glisse) {
		if (rep & KEY_LEFT) posDep = (pos256 & 255 ? posDep : perSel()) - 1;
		else if (rep & KEY_RIGHT) posDep = (pos256 & 255 ? posDep : perSel()) + 1;
		else if (!(pos256 & 255) && !laché) posDep = pos256 >> 8;
		posDep = std::max(perMin, std::min(perMax, posDep));
		int d = (posDep << 8) - pos256; if (d) { int v = d / 4; if (!v) v = d > 0 ? 1 : -1; if (abs(d) < 6) v = d; pos256 += v; }
		else if (periodeDe(ech, selJour) != posDep) retenirJour();
	}
	const int lo = (perMin << 8) - 60, hi = (perMax << 8) + 60; if (pos256 < lo) pos256 = lo; if (pos256 > hi) pos256 = hi;
	if (perSel() < perMin) pos256 = perMin << 8; if (perSel() > perMax) pos256 = perMax << 8;
	if (pos256 != p0) { salM = true; if (!enListe) salG = true; }
	if (perSel() != avant) { SON(cran); defil = 0; if (enListe) salL = 0; else salT = true; salA |= (avant == perMax) != (perSel() == perMax); }
	int ne = ech; if (tape(4, 3, 30, 28) || t & KEY_L) ne--; if (tape(94, 3, 32, 28) || t & KEY_R) ne++;
	if (ne != ech && ne >= 0 && ne < 4) { if (ne > ech) SON(plus); else SON(moins); retenirJour(); ech = ne; reglerEchelle(); posDep = perSel(); }
	if (tape(132, 6, 118, 22) || t & KEY_START) { SON(bouton); selJour = aujourdhui; reglerEchelle(); posDep = perMax; }
	if (tape(127, 173, 129, 19) || t & KEY_X) { SON(bouton); enListe = !enListe; defil = 0; salH = salB = true; }
	if (enListe) {
		const int max = std::max(0, (int)liste.size() - 5); int d = defil;
		if (tape(8, 126, 118, 36) || rep & KEY_UP) d--; if (tape(130, 126, 118, 36) || rep & KEY_DOWN) d++;
		d = std::max(0, std::min(max, d)); if (d != defil) { defil = d; SON(crliste); salL = 0; }
	} else {
		int m = metUtil; if (tape(8, 126, 118, 36)) m = 1; if (tape(130, 126, 118, 36)) m = 0; if (t & KEY_Y) m = !m;
		if (m != metUtil) { metUtil = m; SON(prendre); salH = salB = true; }
	}
	if (tape(0, 173, 126, 19) || t & KEY_B) { retenirJour(); SON(annuler); aller(ACCUEIL); }
}

// ---------------------------------------------------------------- logithèque
static int livre, selPlace; static bool ordreModifie; static int porte = -1, attente;
static int titreEn(int place) { for (unsigned i = 0; i < titres.size(); i++) if (!titres[i]->cache && titres[i]->place == place) return i; return -1; }
static int nbLivres() { int m = 0; for (Titre* t : titres) if (!t->cache && t->place > m) m = t->place; return std::min(256, m / 16 + 2); }
static int caseX(int c) { return (c < 2 ? 20 : 45) + c * 40; }
static int caseY(int l) { return 5 + l * 40; }
static int caseSous(int x, int y) {   // place de la double page sous le stylet
	for (int l = 0; l < 4; l++) for (int c = 0; c < 4; c++) if (x >= caseX(c) - 2 && x < caseX(c) + 38 && y >= caseY(l) - 2 && y < caseY(l) + 38) return livre * 16 + (c / 2) * 8 + l * 2 + (c & 1);
	return -1;
}
static void dessinerCase(int x, int y, int t) { carte(x, y, 36, 36, 4); icone(t, x + 2, y + 2); }
static void logiBas() {
	fond(bas_logi_raw); const int sous = porte >= 0 && tenu ? caseSous(st.px, st.py) : -1;
	for (int l = 0; l < 4; l++) for (int c = 0; c < 4; c++) {
		const int p = livre * 16 + (c / 2) * 8 + l * 2 + (c & 1), x = caseX(c), y = caseY(l), t = titreEn(p);
		if (t >= 0 && t != porte) dessinerCase(x, y, t); else rond(x, y, 36, 36, 4, C8(236,239,240));
		if (porte >= 0 ? p == sous : p == selPlace) cadre(x - 2, y - 2, 40, 40, 6, 3, VERT);
	}
	texteA(p13, 72, 187, tr(T_RETOUR), BLANC, CENTRE, 76); texteA(p13, 177, 187, tr(T_CLASSEMENT), BLANC, CENTRE, 98);
	char s[12]; sprintf(s, "%d", livre * 2 + 1); texte(p9, 12, 164, s, VERT, CENTRE); sprintf(s, "%d", livre * 2 + 2); texte(p9, 209, 164, s, VERT, CENTRE);
	if (livre + 1 < nbLivres()) sprite(fleche_spr, 212, 80); if (livre) sprite(fleche_spr, 6, 80, true, 32, 9);
	if (appui(0, 173, 122, 19) && porte < 0) rect(0, 173, 122, 19, BLANC, 8); if (appui(123, 173, 109, 19) && porte < 0) rect(123, 173, 109, 19, BLANC, 8);
	if (porte >= 0 ? st.px >= 228 && st.py >= 168 : appui(233, 173, 23, 19)) rect(233, 173, 23, 19, C8(255,120,120), 14);
	if (porte >= 0) dessinerCase(st.px - 18, st.py - 22, porte);
}
static int aRetirer;
static bool ditOrdre;   // carte pleine ou bloquée : prévenir une fois par visite
static void garderOrdre() { ordreModifie = !sauverOrdre(); if (ordreModifie && !ditOrdre) { ditOrdre = true; message(NULL, "OK", NULL, tr(T_M_GARDE)); } }
static void retirer() { Titre* t = titres[aRetirer]; t->cache = true; t->cacheA = t->util; t->cacheD = t->derniere; ditOrdre = false; garderOrdre(); }
static void demanderRetrait(int i) {
	aRetirer = i; char m[700]; snprintf(m, 700, "%s\n%s", titres[i]->court, tr(T_M_RETRAIT)); message(retirer, tr(T_BOUTONS, 4), tr(T_BOUTONS, 5), m);
}
static void changerLivre(int d) { const int n = livre + d; if (n < 0 || n >= nbLivres()) return; livre = n; selPlace = -1; if (d > 0) SON(page_d); else SON(page_g); salB = true; if (porte < 0) salH = true; }
static const int TENIR = 15;   // un quart de seconde avant de saisir une icône
static void logiMaj(u32 t, u32 rep) {
	if (tenu && porte < 0 && depl <= 7 && pose == TENIR) { int p = caseSous(st0.px, st0.py); if (p >= 0 && (porte = titreEn(p)) >= 0) { selPlace = p; SON(prendre); salH = true; attente = 0; } }
	if (porte >= 0) {
		salB = true;
		if (tenu) { const int d = st.py < 168 ? (st.px > 222) - (st.px < 14) : 0; if (d && ++attente == 35) { changerLivre(d); attente = 0; } if (!d) attente = 0; }
		else {
			Titre* a = titres[porte]; const int p = caseSous(st.px, st.py); const int i = porte; porte = -1; salH = true;
			if (st.px >= 228 && st.py >= 168) { selPlace = a->place; demanderRetrait(i); return; }
			if (p >= 0 && p != a->place) { int o = titreEn(p); if (o >= 0) { titres[o]->place = a->place; SON(echange); } else SON(poser); a->place = p; garderOrdre(); } else SON(poser);
			selPlace = a->place; livre = selPlace / 16;
		}
		return;
	}
	if (laché && depl <= 7) {
		const int p = caseSous(st.px, st.py); if (p >= 0 && titreEn(p) >= 0) { if (p != selPlace) { selPlace = p; salH = true; } SON(choix); salB = true; }
		else if (dans(st, 206, 30, 50, 110)) changerLivre(1); else if (dans(st, 0, 30, 20, 110)) changerLivre(-1);
	}
	if (rep & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN)) {
		const int l0 = livre; if (selPlace < 0) selPlace = livre * 16;
		else {
			int q = selPlace % 16, l = q % 8 / 2, c = q / 8 * 2 + (q & 1);
			if (rep & KEY_UP) l = (l + 3) & 3; if (rep & KEY_DOWN) l = (l + 1) & 3; if (rep & KEY_LEFT) c--; if (rep & KEY_RIGHT) c++;
			if (c < 0) { if (livre) { livre--; c = 3; } else c = 0; } if (c > 3) { if (livre + 1 < nbLivres()) { livre++; c = 0; } else c = 3; }
			selPlace = livre * 16 + c / 2 * 8 + l * 2 + (c & 1);
		}
		if (livre > l0) SON(page_d); else if (livre < l0) SON(page_g); else SON(choix);
		salH = salB = true;
	}
	if (t & KEY_R) changerLivre(1); if (t & KEY_L) changerLivre(-1);
	const int i = selPlace >= 0 ? titreEn(selPlace) : -1;
	if ((tape(233, 173, 23, 19) || t & KEY_Y) && i >= 0) { demanderRetrait(i); return; }
	const bool cl = tape(123, 173, 109, 19) || t & KEY_X;
	if (cl || tape(0, 173, 122, 19) || t & KEY_B) {
		if (ordreModifie) { sauverOrdre(); ordreModifie = false; }
		if (cl) SON(bouton2); else SON(annuler); aller(cl ? CLASS : ACCUEIL);
	}
}

// ---------------------------------------------------------------- fenêtre des logiciels ajoutés
static std::vector<int> ajouts; static int pageAj; static bool ajVue; static const int PAR_PAGE = 8;
static void ouvrirAjouts() {
	ajouts.clear(); for (unsigned i = 0; i < titres.size(); i++) if (titres[i]->nouveau && !titres[i]->cache) ajouts.push_back(i);
	pageAj = 0; if (!ajouts.empty()) ajVue = salB = true;
}
static void bouton(int x, int y, const char* s, u16 c) { rond(x, y, 100, 22, 4, appui(x, y, 100, 22) ? VERTF : c); texteA(p12, x + 50, y + 15, s, BLANC, CENTRE, 94); }
static bool resteAj() { return (pageAj + 1) * PAR_PAGE < (int)ajouts.size(); }
static void dessinerAjouts() {
	const int tot = ajouts.size(), d = pageAj * PAR_PAGE, n = std::min(PAR_PAGE, tot - d); char s[64];
	rect(0, 0, 256, 192, C8(30,60,60), 15); carte(10, 12, 236, 168, 6); cadre(13, 15, 230, 162, 4, 1, TRAIT);
	{ char a[160]; snprintf(a, 160, tr(T_AJOUTS, tot > 1), tot); texteA(p12, 128, 34, a, ENCRE, CENTRE, tot > PAR_PAGE ? 160 : 216); } rect(24, 41, 208, 1, TRAIT);
	for (int k = 0; k < n; k++) {   // deux rangées de quatre, centrées
		const int l = k / 4, w = std::min(4, n - l * 4); dessinerCase(128 - w * 25 + (k % 4) * 50 + 7, (n > 4 ? 48 : 62) + l * 45, ajouts[d + k]);
	}
	if (tot == 1) texte(p12, 128, 122, titres[ajouts[0]]->court, ENCRE, CENTRE, 210);
	if (tot > PAR_PAGE) { snprintf(s, 64, "%d/%d", pageAj + 1, (tot + PAR_PAGE - 1) / PAR_PAGE); texte(p9, 232, 34, s, VERT, DROITE); }
	if (resteAj()) { bouton(22, 148, tr(T_BOUTONS, 6), C8(120,160,150)); bouton(134, 148, tr(T_BOUTONS, 7), VERT); } else bouton(78, 148, "OK", VERT);
}
static void gererAjouts(u32 t) {
	const bool reste = resteAj();
	if (reste && (tape(134, 148, 100, 22) || t & KEY_A)) { pageAj++; SON(page_d); salB = true; return; }
	if (!(t & KEY_B || (reste ? tape(22, 148, 100, 22) : tape(78, 148, 100, 22) || t & KEY_A))) return;
	SON(bouton); ajVue = false; salH = salB = true;
	for (int i : ajouts) titres[i]->nouveau = false;
	garderOrdre();   // en cas d'échec, nouvel essai en quittant la logithèque
}

// ---------------------------------------------------------------- classement
static int crit, selC; static int defC, defDep; static std::vector<int> cls;
static const int LH = 37, VUE = 146;
static void trier() {
	cls.clear(); for (unsigned i = 0; i < titres.size(); i++) if (titres[i]->util) cls.push_back(i);
	std::stable_sort(cls.begin(), cls.end(), [](int a, int b) { return comparable(titres[a], crit) > comparable(titres[b], crit); }); selC = 0; defC = 0;
}
static int defMax() { return std::max(0, (int)cls.size() * LH + 2 - VUE); }
static void classBas() {
	fond(bas_class_raw); texteA(p13, 74, 187, tr(T_RETOUR), BLANC, CENTRE, 76); texteA(p13, 191, 187, tr(T_ORDRE), BLANC, CENTRE, 116);
	texteA(p13, 8, 16, tr(T_CRITERES, crit), ENCRE, GAUCHE, 240); zone(0, 23, 256, 171);
	int r = 0;
	for (int k = 0; k < (int)cls.size(); k++) {
		if (!k || comparable(titres[cls[k]], crit) != comparable(titres[cls[k - 1]], crit)) r = k + 1;
		const int y = 24 + k * LH - defC; if (y > 171 || y + LH < 23) continue;
		const Titre* t = titres[cls[k]]; rect(4, y, 236, 35, PAPIER); rect(4, y + 35, 236, 1, TRAIT); rect(41, y + 17, 199, 1, C8(190,228,224), 20); icone(cls[k], 6, y + 1);
		char s[32]; snprintf(s, 32, tr(T_RANG), r); texte(p12, 44, y + 13, s, ENCRE);
		const u64 v = valeur(t, crit); const char* d = crit == CR_UTIL ? nombre(v) : crit >= CR_PREM ? (sansDate(t) ? "?" : dateTxt(v)) : sansDuree(t, crit) ? "?" : duree(v, crit == CR_TOTAL && t->inconnues);
		texte(p12, 236, y + 13, d, ENCRE, DROITE); texte(p12, 44, y + 31, t->court, ENCRE, GAUCHE, 192);
		if (k == selC) cadre(3, y - 1, 238, 37, 3, 2, VERT);
	}
	if (cls.empty()) texteA(p12, 122, 95, tr(T_AUCUN), GRIS, CENTRE, 200);
	zoneEntiere(); const int m = defMax(); const int h = m ? std::max(18, 140 * VUE / (m + VUE)) : 140; rond(244, 27 + (m ? defC * (140 - h) / m : 0), 8, h, 3, VERT, m ? 32 : 10);
	if (appui(0, 173, 126, 19)) rect(0, 173, 126, 19, BLANC, 8); if (appui(127, 173, 129, 19)) rect(127, 173, 129, 19, BLANC, 8);
}
static void classMaj(u32 t, u32 rep) {
	const int m = defMax(), d0 = defC;
	if (posé) defDep = defC;
	if (tenu && dans(st0, 241, 23, 15, 148)) { if (m) defC = (st.py - 36) * m / 120; }
	else if (tenu && dans(st0, 0, 23, 241, 148) && depl > 5) defC = defDep - (st.py - st0.py);
	if (laché && depl <= 5 && dans(st, 0, 23, 241, 148)) { int k = (st.py - 24 + defC) / LH; if (k < (int)cls.size()) { selC = k; SON(choix); salH = salB = true; } }
	int s = selC; if (rep & KEY_UP) s--; if (rep & KEY_DOWN) s++; s = std::max(0, std::min((int)cls.size() - 1, s));
	if (s != selC && !cls.empty()) { selC = s; SON(crliste); salH = salB = true; if (s * LH < defC) defC = s * LH; if ((s + 1) * LH + 2 > defC + VUE) defC = (s + 1) * LH + 2 - VUE; }
	defC = std::max(0, std::min(m, defC)); if (defC != d0) salB = true;
	if (tape(127, 173, 129, 19) || t & (KEY_X | KEY_R)) { crit = (crit + 1) % NCR; trier(); SON(bouton); salH = salB = true; }
	if (t & KEY_L) { crit = (crit + NCR - 1) % NCR; trier(); SON(bouton); salH = salB = true; }
	if (tape(0, 173, 126, 19) || t & KEY_B) { SON(annuler); aller(LOGI); }
}

// ---------------------------------------------------------------- enchaînement
static int langueManuelle = -1, selLangue; static bool langVue;   // -1 : automatique
static void dessinerLangues();
static void dessiner() {
	if (salH) { cible(0); switch (ecran) { case ACCUEIL: accueilHaut(); break; case STATS: statsHaut(); break;
		case LOGI: fiche(porte >= 0 ? porte : selPlace >= 0 ? titreEn(selPlace) : -1); break; case CLASS: fiche(cls.empty() ? -1 : cls[selC]); break; } }
	if (salB) { cible(1); switch (ecran) { case ACCUEIL: accueilBas(); if (langVue) dessinerLangues(); break; case STATS: statsBas(); break; case LOGI: logiBas(); if (ajVue) dessinerAjouts(); break; case CLASS: classBas(); break; } if (boite.vue) dessinerBoite(); }
}
static void montrer() {
	static int mAvant; const int mq = ecran == STATS ? masque() : 0, md = mq ^ mAvant; mAvant = mq;
	if (md & 1) salA = true; if (md & 6 && enListe) salF = true; if (md & 24) salP = true;   // bouton enfoncé ou relâché
	const bool simple = ecran == STATS && !boite.vue;
	if (!simple) { if (salT || salG || salL >= 0) salH = true; if (salM || salA || salF || salP || salL >= 0) salB = true; }   // écran entier
	const bool h = salH, b = salB; const bool mouv = salG || salM; int charge = mouv; int h0 = 192, h1 = 0, b0 = 192, b1 = 0;   // lignes à envoyer
	auto haut = [&](int a, int z) { h0 = std::min(h0, a); h1 = std::max(h1, z); }; auto bas = [&](int a, int z) { b0 = std::min(b0, a); b1 = std::max(b1, z); };
	noImage++; if (h || b) { centre = perSel(); dessiner(); }
	if (h) { haut(0, 192); salT = salG = false; salL = -1; } if (b) { bas(0, 192); salM = salA = salF = salP = false; }
	if (simple && !h && !b) {
		// Un seul gros dessin par image : ce qui est visible, puis le titre ou la liste, puis de l'avance
		int fait = 0; static int sens = 1, dernier; if (pos256 != dernier) sens = pos256 > dernier ? 1 : -1; dernier = pos256; centre = perSel() + (mouv ? sens : 0);
		if (visiblesPrets()) {
			if (salT) { cible(0); titreStats(false); charge = 2; haut(0, 46); salT = false; salG = true; }
			else if (salL >= 0) { cible(0); zone(0, salL * 48, 256, salL * 48 + 48); statsHaut(); zoneEntiere(); if (++salL == 4) { salL = -1; haut(0, 192); salF = true; } }
			else if ((fait = preparerVoisin(sens, mouv))) charge = 2;
		}
		if (salG) { cible(0); graphique(); haut(42, 184); } else if (fait == 1) { cible(0); graphique(); }
		if (salM) { cible(1); molette(); bas(40, 112); } else if (fait == 2) { cible(1); molette(); }
		cible(1); if (salA) { bAujourdhui(); bas(6, 28); } if (salF) { bFleches(); bas(118, 172); } if (salP) { bBas(); bas(172, 192); }
		salG = salM = salA = salF = salP = false;
	}
	musMaj(keysHeld() & KEY_LID, charge);
	swiWaitForVBlank();   // les images partent dès le retour du balayage : rien n'est coupé
	if (h0 < h1) presenter(0, h0, h1); if (b0 < b1) presenter(1, b0, b1);
	salH = salB = false;
}
static void aller(Ecran e) {
	musJouer(e == LOGI || e == CLASS ? MUS_LOGITHEQUE : MUS_PRINCIPALE);
	for (int i = 2; i <= 16; i += 2) { image(); setBrightness(3, i); }
	ecran = e; tenu = false; salH = salB = true;
	if (e == STATS) { reglerEchelle(); posDep = perSel(); enListe = false; }
	if (e == LOGI && selPlace < 0) livre = std::min(livre, nbLivres() - 1);
	if (e == CLASS) trier();
	montrer(); for (int i = 14; i >= 0; i -= 2) { image(); setBrightness(3, i); }
}
static void accueilMaj(u32 t) {
	if (tape(226, 164, 30, 28) || t & KEY_SELECT) { selLangue = langueManuelle + 1; langVue = true; salB = true; SON(bouton); return; }
	int s = selAcc; if (t & KEY_UP) s = 0; if (t & KEY_DOWN) s = s < 0 ? 0 : 1; if (s != selAcc) { selAcc = s; SON(touche); salB = true; }
	if (tape(14, 9, 216, 70) || (t & KEY_A && selAcc == 0)) { SON(btgraph); aller(STATS); }
	else if (tape(26, 89, 216, 70) || (t & KEY_A && selAcc == 1)) { SON(btlivre); aller(LOGI); SON(livre); ditOrdre = false; ouvrirAjouts(); }
	else if (t & KEY_START || tape(30, 166, 196, 26)) { SON(annuler); musJouer(SANS_MUSIQUE); for (int i = 1; i <= 16; i++) { image(); setBrightness(3, -i); } image(); exit(0); }
}
static bool voyelle(const char* n) {   // « d'Élodie », « d'Yves », mais « de Yanis »
	if (strchr("AEIOUaeiou", n[0])) return true;
	if (n[0] == 'Y' || n[0] == 'y') return n[1] && !voyelle(n + 1);
	if ((u8)n[0] == 0xC3) { const int c = n[1] & 0x1F; return c <= 6 || (c >= 8 && c <= 15) || (c >= 18 && c <= 22) || (c >= 25 && c <= 28); }   // À-Æ È-Ï Ò-Ö Ù-Ü, et minuscules
	return (u8)n[0] == 0xC5 && ((u8)n[1] == 0x92 || (u8)n[1] == 0x93);   // Œ œ
}
static void nommer() {
	char n[40], *o = n; for (int i = 0; i < PersonalData->nameLen && i < 10; i++) { u32 c = (u16)PersonalData->name[i]; if (c < 32) continue; if (c < 0x80) *o++ = c; else if (c < 0x800) { *o++ = 0xC0 | c >> 6; *o++ = 0x80 | (c & 63); } else { *o++ = 0xE0 | c >> 12; *o++ = 0x80 | (c >> 6 & 63); *o++ = 0x80 | (c & 63); } }
	*o = 0; if (!n[0]) strcpy(proprio, tr(T_PROPRIO, 1)); else snprintf(proprio, 80, !strcmp(LANGUES[langue].code, "fr") && voyelle(n) ? "Activités d'%s" : tr(T_PROPRIO), n);
}
// ---------------------------------------------------------------- langue
// Ordre : choix fait ici, puis réglage de TWiLight Menu++, puis langue de la console, sinon anglais.
static int langueAuto = 1;
static int parCode(const char* c) { for (int i = 0; i < NLANGUES; i++) if (!strcmp(LANGUES[i].code, c)) return i; return -1; }
static int automatique(int tw) {
	if (tw == 8) tw = 6; if (tw == 25) tw = 10;   // chinois traditionnel, portugais du Brésil : le plus proche
	for (int i = 0; i < NLANGUES && tw >= 0; i++) if (LANGUES[i].twilight == tw) return i;
	for (int i = 0; i < NLANGUES; i++) if (LANGUES[i].console == PersonalData->language) return i;
	return 1;
}
static void reglerLangue() { langue = langueManuelle >= 0 ? langueManuelle : langueAuto; nommer(); version++; salH = salB = true; }
static int langueY(int i) { return 30 + i / 2 * 18; }
static void dessinerLangues() {   // case 0 : automatique
	rect(0, 0, 256, 192, C8(30,60,60), 15); carte(6, 4, 244, 184, 6); texteA(p13, 128, 21, tr(T_LANGUE), VERTF, CENTRE, 180); texte(p10, 240, 20, "v" VERSION, GRIS, DROITE);
	for (int i = 0; i <= NLANGUES; i++) {
		const int x = i & 1 ? 130 : 12, y = langueY(i), w = 114; const bool ici = i == langueManuelle + 1;
		rond(x, y, w, 16, 3, ici ? VERT : appui(x, y, w, 16) ? C8(206,236,230) : C8(236,242,241)); if (i == selLangue) cadre(x - 1, y - 1, w + 2, 18, 4, 2, VERTF);
		char s[96]; if (!i) snprintf(s, 96, "%s (%s)", tr(T_LANGUE, 1), LANGUES[langueAuto].code);
		texteA(p12, x + w / 2, y + 13, i ? LANGUES[i - 1].nom : s, ici ? BLANC : ENCRE, CENTRE, w - 6);
	}
	bouton(137, 160, tr(T_BOUTONS, 6), C8(120,160,150));
}
static void gererLangues(u32 t, u32 rep) {
	int s = selLangue, c = -1; if (rep & KEY_LEFT) s--; if (rep & KEY_RIGHT) s++; if (rep & KEY_UP) s -= 2; if (rep & KEY_DOWN) s += 2;
	if (s != selLangue && s >= 0 && s <= NLANGUES) { selLangue = s; SON(touche); salB = true; }
	for (int i = 0; i <= NLANGUES; i++) if (tape(i & 1 ? 130 : 12, langueY(i), 114, 16)) c = selLangue = i;
	if (t & KEY_A) c = selLangue;
	if (c >= 0) {
		langVue = false; SON(bouton); const bool change = c - 1 != langueManuelle; langueManuelle = c - 1; reglerLangue();
		if (change && !ecrireLangue(c ? LANGUES[c - 1].code : "")) message(NULL, "OK", NULL, tr(T_M_GARDE));
	} else if (t & (KEY_B | KEY_SELECT) || tape(137, 160, 100, 22)) { langVue = false; salB = true; SON(annuler); }
}
static void heure() {
	const time_t t = std::max<time_t>(time(NULL), 946684800); const int j = t / 86400, h = t / 3600 % 24; if (j == aujourdhui && h == heureAct) return;
	const bool suivre = selJour == aujourdhui; aujourdhui = j; heureAct = h; if (suivre) selJour = j; if (ecran == STATS) reglerEchelle(), posDep = perSel(); salH = salB = true;
}
static void preparer() {   // dernier jeu joué, et sa place dans la logithèque
	selPlace = dernierJoue = listeCle = -1; livre = 0;
	u32 d = 0; for (unsigned i = 0; i < titres.size(); i++) { const Titre* t = titres[i]; if (!t->cache && t->place >= 0 && t->derniere >= d) { d = t->derniere; selPlace = t->place; } }
	d = 0; for (const Partie& p : parties) if (p.heure >= d) { d = p.heure; dernierJoue = p.t; } if (selPlace >= 0) livre = selPlace / 16;
}
static void echecCarte() { message(NULL, "OK", NULL, tr(T_M_ECHEC)); }
static void remettre() { const bool ok = remettreCopie(); chargerJournal(); preparer(); if (!ok) echecCarte(); }
static void oublier() { if (!oublierCopie()) echecCarte(); }
static void refuser() { message(oublier, tr(T_BOUTONS), tr(T_BOUTONS, 2), tr(T_M_REFUS)); }
static void repondreDates(bool ignorer) { const bool ok = choisirDates(ignorer); if (ignorer) { chargerJournal(); preparer(); reglerEchelle(); } if (!ok) message(NULL, "OK", NULL, tr(T_M_GARDE)); }
static void ignorerD() { repondreDates(true); }
static void garderD() { repondreDates(false); }
// Messages de l'ouverture, l'un après l'autre : le suivant attend que la fenêtre soit fermée
static bool lisible; static int etape;
static void annoncer() {
	char m[700];
	while (!boite.vue && etape < 7) switch (etape++) {
		case 0: if (!lisible) { message(NULL, "OK", NULL, tr(T_M_ILLISIBLE)); etape = 7; } break;
		case 1: if (chronoAbsent) message(NULL, "OK", NULL, tr(T_M_CHRONO)); break;
		case 2: if (perdues) { snprintf(m, 700, tr(T_M_PERDUES), perdues); message(NULL, "OK", NULL, m); } else if (enAttente) message(NULL, "OK", NULL, tr(T_M_ATTENTE)); break;
		case 3: if (manquantes) { snprintf(m, 700, tr(T_M_MANQUE), manquantes); message(remettre, tr(T_BOUTONS, 3), tr(T_BOUTONS, 1), m, refuser); } break;
		case 4: if (tropGros) message(NULL, "OK", NULL, tr(T_M_GROS)); break;
		case 5: if (horlogeFausse) message(NULL, "OK", NULL, tr(T_M_HORLOGE)); else if (demanderDates()) { snprintf(m, 700, tr(T_M_DATES), datesFausses); message(ignorerD, tr(T_BOUTONS), tr(T_BOUTONS, 1), m, garderD); } break;
		case 6: if (!chronoAbsent && std::none_of(titres.begin(), titres.end(), [](Titre* t) { return t->util; })) message(NULL, "OK", NULL, tr(T_M_VIDE)); break;
	}
}
int main() {
	gfxInit(); soundEnable(); keysSetRepeat(20, 5); heure(); selJour = aujourdhui; cible(0); rect(0, 0, 256, 192, PAPIER); cible(1); rect(0, 0, 256, 192, PAPIER); presenter(0); presenter(1);
	const int att = SON(attente); const bool fat = fatInitDefault(); char choix[4] = ""; int tw = -1; if (fat) tw = lireLangue(choix);
	langueManuelle = parCode(choix); langueAuto = automatique(tw); reglerLangue();
	texteA(p13, 128, 100, tr(T_LECTURE), VERT, CENTRE, 240); presenter(1); if (fat) chargerJournal();
	preparer();
	if (att >= 0) soundKill(att);
	if (fat) musOuvrir();
	musJouer(MUS_PRINCIPALE);
	lisible = fat && carteLue;
	while (1) {
		scanKeys(); const u32 t = keysDown(), rep = keysDownRepeat(), h = keysHeld(); const bool av = tenu;
		if (h & KEY_TOUCH) { touchPosition p; touchRead(&p); if (p.px || p.py) { st = p; if (!av) { st0 = st; depl = 0; } tenu = true; } } else tenu = false;
		posé = tenu && !av; laché = !tenu && av; if (tenu) depl = std::max(depl, abs(st.px - st0.px) + abs(st.py - st0.py)); if ((posé || laché) && (ecran != STATS || boite.vue)) salB = true;
		if (posé) pose = 0; else if (tenu && depl <= 7) pose++;
		heure();
		if (!boite.vue) annoncer();
		if (boite.vue) { if (tenu) salB = true; gererBoite(t); }
		else if (ajVue) { if (tenu) salB = true; gererAjouts(t); }
		else if (langVue) { if (tenu) salB = true; gererLangues(t, rep); }
		else switch (ecran) { case ACCUEIL: accueilMaj(t); if (tenu) salB = true; break; case STATS: statsMaj(t, rep); break; case LOGI: logiMaj(t, rep); break; case CLASS: classMaj(t, rep); break; }
		montrer();
	}
}
