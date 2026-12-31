// Journal d'activité DS - lecture du journal et calculs. GPL-3.0-or-later.
#include "donnees.h"
#include "journal_core.h"
#include "gfx.h"
#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

std::vector<Titre*> titres; std::vector<Tranche> tranches; std::vector<Partie> parties;
bool carteLue, chronoAbsent, tropGros; int enAttente, perdues, manquantes; static bool cacheVide = true;
static const char* racine[2] = { "sd:/", "fat:/" };
static char fichierOrdre[80];
static const u32 AN2000 = 10957 * 24;   // l'horloge d'une DS commence en 2000
// Dates impossibles : avant le 1er décembre 2026 (le chronomètre n'existait pas) ou après aujourd'hui
static const u32 DEBUT = 20788 * 24;
int datesFausses; bool horlogeFausse; static u32 finJour; static bool ignorerDates; static int datesVues;   // datesVues : nombre lors de la réponse, -1 : jamais demandé
static bool dateFausse(u32 h) { return !horlogeFausse && (h < DEBUT || h >= finJour); }

// Agrandit la liste seulement si la mémoire suffit (sans exceptions, vector arrêterait l'application)
template<class T> static bool ajouterA(std::vector<T>& v, const T& x) {
	if (v.size() == v.capacity()) {
		const size_t n = v.size() + std::max<size_t>(256, v.size() / 2); void* essai = malloc(n * sizeof(T) + 65536);
		if (!essai) { tropGros = true; return false; }
		free(essai); v.reserve(n);
	}
	v.push_back(x); return true;
}

u32 minutes(u64 im) { return im * 1000 / 3589566; }   // 59,8261 images/s

int jourDe(int a, int m, int j) {   // calendrier grégorien -> jours depuis 1970
	a -= m <= 2; int e = a / 400, y = a - e * 400, d = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + j - 1;
	return e * 146097 + y * 365 + y / 4 - y / 100 + d - 719468;
}
void dateDe(int z, int& a, int& m, int& j) {
	z += 719468; int e = z / 146097, d = z - e * 146097, y = (d - d / 1460 + d / 36524 - d / 146096) / 365;
	d -= 365 * y + y / 4 - y / 100; int p = (5 * d + 2) / 153;
	j = d - (153 * p + 2) / 5 + 1; m = p + (p < 10 ? 3 : -9); a = y + e * 400 + (m <= 2);
}
int periodeDe(int e, int jour) {
	if (e == JOUR) return jour;
	if (e == SEMAINE) return (jour + 3) / 7;   // semaines commençant le lundi
	int a, m, j; dateDe(jour, a, m, j); return e == MOIS ? a * 12 + m - 1 : a;
}
void bornes(int e, int p, int& a, int& b) {
	if (e == JOUR) { a = p; b = p + 1; }
	else if (e == SEMAINE) { a = p * 7 - 3; b = a + 7; }
	else if (e == MOIS) { a = jourDe(p / 12, p % 12 + 1, 1); p++; b = jourDe(p / 12, p % 12 + 1, 1); }
	else { a = jourDe(p, 1, 1); b = jourDe(p + 1, 1, 1); }
}

static char* utf8(const u16* s, int max) {
	char* r = (char*)malloc(max * 3 + 1), *o = r; if (!r) return r;
	for (int i = 0; i < max && s[i]; i++) {
		u32 c = s[i]; if (c == '\r') continue;
		if (c < 0x80) *o++ = c;
		else if (c < 0x800) { *o++ = 0xC0 | c >> 6; *o++ = 0x80 | (c & 63); }
		else { *o++ = 0xE0 | c >> 12; *o++ = 0x80 | (c >> 6 & 63); *o++ = 0x80 | (c & 63); }
	}
	*o = 0; return r;
}
static int trouver(const char* tid, u16 crc) {
	for (unsigned i = 0; i < titres.size(); i++) if (titres[i]->crc == crc && !memcmp(titres[i]->tid, tid, 4)) return i;
	return -1;
}
static Titre* nouveau(const char* tid, u16 crc) {
	if (titres.size() >= 2048) { tropGros = true; return NULL; }
	Titre* t = (Titre*)calloc(1, sizeof(Titre)); if (!t) { tropGros = true; return NULL; }
	memcpy(t->tid, tid, 4); t->crc = crc; t->place = -1; t->premiere = ~0u;
	if (!ajouterA(titres, t)) { free(t); return NULL; }
	return t;
}
static void nomCourt(Titre* t) {   // « titre / sous-titre / éditeur » : on retire l'éditeur
	if (!t->nom) t->nom = (char*)"";
	char b[400]; strncpy(b, t->nom, 399); b[399] = 0;
	char* d = strrchr(b, '\n'); if (d) *d = 0;
	for (char* c = b; *c; c++) if (*c == '\n') *c = ' ';
	int n = strlen(b); if (n > 99) { n = 99; while (n && (b[n] & 0xC0) == 0x80) n--; }
	memcpy(t->court, b, n); t->court[n] = 0;
}
static void lireTitres(const char* dir) {
	char c[80]; snprintf(c, 80, "%s/titles.dat", dir); FILE* f = fopen(c, "rb"); if (!f) return;
	JTitle* j = (JTitle*)malloc(sizeof(JTitle)); if (!j) { fclose(f); return; }
	int lang = PersonalData->language; if (lang > 7) lang = 1;
	for (int k = 0; k < J_TITLE_MAX && fread(j, sizeof(JTitle), 1, f) == 1; k++) {
		if (trouver(j->tid, j->crc) >= 0) continue;
		Titre* t = nouveau(j->tid, j->crc); if (!t) break;
		const u16* n = j->name[lang][0] ? j->name[lang] : j->name[1][0] ? j->name[1] : j->name[0];
		if (n[0]) t->nom = utf8(n, 128);
		if (n[0] && n != j->name[1] && j->name[1][0] && t->nom && !affichable(t->nom)) { free(t->nom); t->nom = utf8(j->name[1], 128); }   // caractères absents : nom anglais
		if (!n[0]) { j->file[127] = 0; t->nom = strdup(j->file); }
		memcpy(t->icone, j->icon, 512); memcpy(t->pal, j->pal, 32);
		for (int i = 0; i < 512 && !t->aIcone; i++) t->aIcone = t->icone[i];
	}
	free(j); fclose(f);
}
static JHead precedente;
static void ajouter(const JHead& h, const JEntry* e, int n) {
	// Coupure pendant le rangement : la même session peut figurer deux fois de suite
	if (h.start == precedente.start && h.crc == precedente.crc && !memcmp(h.tid, precedente.tid, 4)) return;
	precedente = h;
	int i = trouver(h.tid, h.crc);
	if (i < 0) { i = titres.size(); Titre* t = nouveau(h.tid, h.crc); if (!t) return; t->nom = (char*)calloc(1, 5); if (t->nom) memcpy(t->nom, h.tid, 4); }
	bool inc = h.flags & (J_FLAG_QUITONLY | J_FLAG_PARTIEL); for (int k = 0; k < n; k++) inc |= !jEntryOk(e[k].hour, e[k].frames);
	Titre* t = titres[i]; const u32 deb = std::max<u32>(h.start / 3600, AN2000); u32 fin = 0, prem = ~0u;
	const bool fausse = dateFausse(deb); if (fausse) datesFausses++;
	if (!(fausse && ignorerDates) && !ajouterA(parties, Partie{ deb, (u16)i, inc })) return;
	t->util++; t->inconnues += inc;
	for (int k = 0; k < n; k++) {
		if (!jEntryOk(e[k].hour, e[k].frames)) continue;   // case abîmée : refusée, la durée devient « au moins »
		int an = e[k].hour >> 20; if (an < 100) an += 2000;   // l'horloge de la console donne l'année sur deux chiffres
		const u32 u = jourDe(an, e[k].hour >> 16 & 15, e[k].hour >> 8 & 255) * 24 + (e[k].hour & 255);
		const bool sans = ignorerDates && dateFausse(u);   // le temps compte dans les totaux, pas à cette date
		if (!sans && !ajouterA(tranches, Tranche{ u, e[k].frames, (u16)i, inc })) break;
		t->images += e[k].frames; if (!inc) t->sures += e[k].frames; if (!sans) { if (u > fin) fin = u; if (u < prem) prem = u; }
	}
	if (!(fausse && ignorerDates)) { prem = deb; fin = std::max(fin, deb); }
	if (prem < t->premiere) t->premiere = prem;
	if (fin > t->derniere) t->derniere = fin;
}
// Donne à « fait » chaque enregistrement intact du fichier (faux : mémoire insuffisante, ou arrêt demandé)
template<class F> static bool parcourir(const char* c, F fait) {
	FILE* f = fopen(c, "rb"); if (!f) return true;
	setvbuf(f, NULL, _IOFBF, 32768); bool ok = true;
	u32* r = (u32*)malloc(24 + J_SLOTS * 8); long pos = 0; if (!r) { fclose(f); return false; }
	while (ok && fread(r, 4, 5, f) == 5) {
		const u32 n = r[4];
		if (r[0] == J_SES_MAGIC && n <= J_SLOTS && fread(r + 5, 4, n * 2 + 1, f) == n * 2 + 1 && r[5 + n * 2] == jSum(r, 5 + n * 2)) {
			ok = fait(r, 6 + n * 2); pos += 24 + n * 8; continue;
		}
		// Enregistrement abîmé : on avance octet par octet jusqu'au suivant (le fichier a pu être coupé n'importe où)
		pos++; u32 m = 0; int o; if (fseek(f, pos, SEEK_SET)) break;
		while (m != J_SES_MAGIC && (o = fgetc(f)) != EOF) { m = m >> 8 | (u32)o << 24; pos++; }
		pos -= 4; if (m != J_SES_MAGIC || fseek(f, pos, SEEK_SET)) break;
	}
	free(r); fclose(f); return ok;
}
static void lireSessions(const char* dir) {
	char c[80]; snprintf(c, 80, "%s/sessions.dat", dir);
	if (!parcourir(c, [](u32* r, int) { ajouter(*(JHead*)r, (JEntry*)(r + 5), r[4]); return true; })) tropGros = true;
}
static void lireReserve(const char* c) {   // parties que la carte pleine n'a pas pu ranger
	static u32 r[J_RES_WORDS + 1]; int p, n = jReadReserve(c, r, &p), k; perdues += p;
	for (int i = 0; i < n; i += k) { k = jRecWords(r + i, n - i); if (!k) break; ajouter(*(JHead*)(r + i), (JEntry*)(r + i + 5), r[i + 4]); enAttente++; }
}
static long taille(FILE* f) { return fseek(f, 0, SEEK_END) ? -1 : ftell(f); }
// Copie de secours. D'habitude sessions.dat a seulement grandi : on ajoute la suite. Sinon l'un des deux
// est abîmé ou effacé : on compare partie par partie, grâce à la somme de contrôle de chacune.
static u64 cle(const u32* r, int n) { return (u64)r[1] << 32 | r[n - 1]; }
static bool cles(const char* c, std::vector<u64>& v) {
	const bool gros = tropGros, ok = parcourir(c, [&](u32* r, int n) { return ajouterA(v, cle(r, n)); }); tropGros = gros;
	std::sort(v.begin(), v.end()); return ok;
}
// Compte les parties de « de » absentes de « deja » et les ajoute à la fin de « vers » (NULL : compte seulement). -1 : échec
static int completer(const char* de, const char* vers, const std::vector<u64>& deja) {
	FILE* s = NULL; int n = 0; u64 avant = 0; bool ok = parcourir(de, [&](u32* r, int k) {
		const u64 x = cle(r, k); if (x == avant || std::binary_search(deja.begin(), deja.end(), x)) return true;
		avant = x; n++; if (!vers) return true;
		if (!s) { if (!(s = fopen(vers, "ab"))) return false; for (long q = taille(s); q & 3; q++) if (fputc(0, s) == EOF) return false; }
		return fwrite(r, 4, k, s) == (size_t)k;
	});
	if (s && fclose(s)) ok = false;
	return ok ? n : -1;
}
static void noms(const char* dir, char* c, char* d) { snprintf(c, 80, "%s/sessions.dat", dir); snprintf(d, 80, "%s/sessions.bak", dir); }
static void copieSecours(const char* dir) {
	char c[80], d[80]; noms(dir, c, d);
	FILE *a = fopen(c, "rb"), *b = fopen(d, "rb"); const long tb = b ? taille(b) : 0, ta = a ? taille(a) : 0; const int M = 16384;
	char* t = (char*)malloc(M * 2); bool debut = t && ta >= tb;
	if (debut && tb > 0) { rewind(a); rewind(b); }
	for (long r = tb; debut && r > 0; ) { const size_t n = std::min<long>(r, M); debut = fread(t, 1, n, a) == n && fread(t + M, 1, n, b) == n && !memcmp(t, t + M, n); r -= n; }
	if (b) fclose(b);
	if (debut && ta > tb && !fseek(a, tb, SEEK_SET)) {
		FILE* s = fopen(d, "ab");
		if (s) { for (long r = ta - tb; r > 0; ) { const size_t n = std::min<long>(r, M); if (fread(t, 1, n, a) != n || fwrite(t, 1, n, s) != n) break; r -= n; } fclose(s); }
	}
	if (a) fclose(a);
	free(t); if (debut || !t) return;
	std::vector<u64> A, B; if (!cles(c, A) || !cles(d, B)) return;
	completer(c, d, B); const int n = completer(d, NULL, A); if (n > 0) manquantes += n;
}
template<class F> static bool dossiers(F fait) {
	bool ok = true; char c[64];
	for (const char* r : racine) { snprintf(c, 64, "%s_nds/journal", r); if (!access(c, F_OK)) ok &= fait(c); }
	return ok;
}
bool remettreCopie() {
	return dossiers([](const char* dir) { char c[80], d[80]; noms(dir, c, d); std::vector<u64> A; return cles(c, A) && completer(d, c, A) >= 0; });
}
bool oublierCopie() {   // rien n'est effacé : sessions.bak devient sessions.o01, .o02...
	return dossiers([](const char* dir) {
		char c[80], d[80], v[80]; noms(dir, c, d); std::vector<u64> A; if (!cles(c, A)) return false;
		if (completer(d, NULL, A) <= 0) return true;
		for (int i = 1; i < 100; i++) { snprintf(v, 80, "%s/sessions.o%02d", dir, i); if (access(v, F_OK)) { if (rename(d, v)) return false; copieSecours(dir); return true; } }
		return false;
	});
}
// Choix de langue : deux lettres dans un petit fichier à part. Absent ou abîmé : automatique.
int lireLangue(char* choix) {
	choix[0] = 0; int tw = -1; bool vu = false;
	for (const char* r : racine) {
		char c[80], m[128]; if (access(r, F_OK)) continue;
		if (!choix[0]) for (int k = 0; k < 2 && !choix[0]; k++) {   // coupure pendant le remplacement : l'autre fichier est entier
			snprintf(c, 80, "%s_nds/journal_langue.%s", r, k ? "tmp" : "txt"); FILE* f = fopen(c, "rb"); if (!f) continue;
			if (fread(m, 1, 3, f) == 2 && m[0] >= 'a' && m[0] <= 'z' && m[1] >= 'a' && m[1] <= 'z') { choix[0] = m[0]; choix[1] = m[1]; choix[2] = 0; } fclose(f);
		}
		snprintf(c, 80, "%s_nds/TWiLightMenu/settings.ini", r); FILE* f = vu ? NULL : fopen(c, "rb"); if (!f) continue;
		bool ici = false; vu = true;   // la section des jeux a une clé du même nom
		while (fgets(m, sizeof(m), f)) {
			if (m[0] == '[') ici = !strncmp(m, "[SRLOADER]", 10);
			const char* e = strchr(m, '='); if (ici && e && !strncmp(m, "LANGUAGE", 8) && (m[8] == ' ' || m[8] == '=')) tw = atoi(e + 1);
		}
		fclose(f);
	}
	return tw;
}
// Écrit à côté puis remplace : une coupure laisse toujours un des deux fichiers entier. Base sans extension.
static bool remplacer(const char* base, const char* texte) {
	char c[80], t[80]; snprintf(c, 80, "%s.txt", base); snprintf(t, 80, "%s.tmp", base);
	FILE* f = fopen(t, "wb"); if (!f) return false;
	const size_t n = strlen(texte); const bool ok = fwrite(texte, 1, n, f) == n; if (fclose(f) || !ok) { remove(t); return false; }
	remove(c); return rename(t, c) == 0;
}
bool ecrireLangue(const char* choix) {
	for (const char* r : racine) {
		char b[64], c[80], t[80]; snprintf(c, 80, "%s_nds", r); if (access(c, F_OK)) continue;
		snprintf(b, 64, "%s_nds/journal_langue", r); snprintf(c, 80, "%s.txt", b); snprintf(t, 80, "%s.tmp", b);
		if (!choix[0]) { remove(t); remove(c); return access(c, F_OK) && access(t, F_OK); }
		return remplacer(b, choix);
	}
	return false;
}
// Dates impossibles : _nds/journal/dates.txt contient « oui » ou « non », puis le nombre de parties lors de la réponse
static char dossierDates[64];
static void lireDates() {
	const time_t t = time(NULL); finJour = (u32)(t / 86400 + 1) * 24; horlogeFausse = t < (time_t)DEBUT * 3600;
	datesFausses = 0; dossierDates[0] = 0;
	for (const char* r : racine) { char c[64]; snprintf(c, 64, "%s_nds/journal", r); if (!access(c, F_OK)) { strcpy(dossierDates, c); break; } }
	static bool lu; if (lu) return;   // déjà lu, ou réponse donnée depuis l'ouverture
	lu = true; ignorerDates = false; datesVues = -1; if (!dossierDates[0]) return;
	for (const char* x : { "txt", "tmp" }) {
		char c[80], m[24] = "", mot[4] = ""; int n = -1; snprintf(c, 80, "%s/dates.%s", dossierDates, x); FILE* f = fopen(c, "rb"); if (!f) continue;
		m[fread(m, 1, 23, f)] = 0; fclose(f);
		if (sscanf(m, "%3s %d", mot, &n) == 2 && n >= 0 && (!strcmp(mot, "oui") || !strcmp(mot, "non"))) { ignorerDates = mot[0] == 'o'; datesVues = n; return; }
	}
}
bool demanderDates() { return !horlogeFausse && datesFausses > std::max(datesVues, 0); }
bool choisirDates(bool ignorer) {
	ignorerDates = ignorer; datesVues = datesFausses; if (!dossierDates[0]) return false;
	char b[80], m[24]; snprintf(b, 80, "%s/dates", dossierDates); snprintf(m, 24, "%s %d\n", ignorer ? "oui" : "non", datesVues); return remplacer(b, m);
}
static bool verifierChrono(const char* rac) {   // la version modifiée de nds-bootstrap porte une marque
	char c[80], m[128]; bool nightly = false; snprintf(c, 80, "%s_nds/TWiLightMenu/settings.ini", rac);
	FILE* f = fopen(c, "rb");   // TWiLight Menu++ choisit entre deux fichiers
	if (f) {
		while (fgets(m, sizeof(m), f)) { const char* e = strchr(m, '='); if (e && !strncmp(m, "BOOTSTRAP_FILE", 14) && (m[14] == ' ' || m[14] == '=')) nightly = atoi(e + 1) == 1; }
		fclose(f);
	}
	snprintf(c, 80, "%s_nds/nds-bootstrap-%s.nds", rac, nightly ? "nightly" : "release");
	f = fopen(c, "rb"); if (!f) return false;
	setvbuf(f, NULL, _IOFBF, 512); fseek(f, 0x170, SEEK_SET);
	chronoAbsent = fread(m, 1, 4, f) != 4 || memcmp(m, "JRNL", 4); fclose(f); return true;
}

// Rangement de la logithèque : ordre.dat = marque, nombre, rangs, somme de contrôle. ordre.bak est la version d'avant.
// cacheA != 0 : retiré ; il revient dès qu'il a plus d'utilisations, ou une partie plus récente (journal remis à zéro).
struct Rang { char tid[4]; u16 crc; s16 place; u32 cacheA, cacheD; };
static const u32 ORDRE1 = 0x3144524A, ORDRE2 = 0x3244524A; static const int RANGS = 4096;   // ORDRE1 : versions 7 et avant, sans somme
static std::vector<Rang> gardes;   // rangs de jeux absents du journal pour l'instant : conservés tels quels
static bool ordreSain;             // ordre.dat est intact : il peut devenir la copie
static bool rangOk(const Rang& r) { return r.place >= -1 && r.place < RANGS; }
static bool lireRangs(const char* c, std::vector<Rang>& v) {
	FILE* f = fopen(c, "rb"); if (!f) return false;
	u32 m = 0, n = 0, s; Rang r; v.clear(); bool ok = false;
	if (fread(&m, 4, 1, f) == 1 && m == ORDRE2 && fread(&n, 4, 1, f) == 1 && n <= (u32)RANGS) {
		u32 som = ORDRE2 + n; ok = true;
		for (u32 k = 0; ok && k < n; k++) { ok = fread(&r, sizeof(r), 1, f) == 1 && rangOk(r) && ajouterA(v, r); som = som * 31 + jSum(&r, sizeof(r) / 4); }
		ok = ok && fread(&s, 4, 1, f) == 1 && s == som;
	} else if (m == ORDRE1) {
		const u32 act = std::max<u32>(time(NULL) / 3600, AN2000); ok = true;
		for (int k = 0; k < RANGS && fread(&r, 12, 1, f) == 1; k++) {
			if (!rangOk(r)) continue; r.cacheD = act;
			const int i = trouver(r.tid, r.crc); if (i >= 0 && titres[i]->util && titres[i]->util < r.cacheA) { r.cacheA = 0; r.place = -1; }   // valeur impossible : le jeu reste visible
			 if (!ajouterA(v, r)) break;
		}
	}
	fclose(f); if (!ok) v.clear(); return ok;
}
static void lireOrdre() {
	for (Titre* t : titres) t->nouveau = !t->cache && fichierOrdre[0];
	std::vector<Rang> v; ordreSain = false;
	if (fichierOrdre[0]) {
		ordreSain = lireRangs(fichierOrdre, v); char c[84];
		for (const char* x : { "tmp", "bak" }) { if (ordreSain || !v.empty()) break; snprintf(c, 84, "%s.%s", fichierOrdre, x); lireRangs(c, v); }   // coupure, ou fichier abîmé
	}
	for (const Rang& r : v) {
		int i = trouver(r.tid, r.crc); if (i < 0 || !titres[i]->util) { ajouterA(gardes, r); continue; }
		Titre* t = titres[i]; t->nouveau = false; t->place = r.place;
		t->cache = r.cacheA && t->util <= r.cacheA && t->derniere <= r.cacheD; t->cacheA = t->cache ? r.cacheA : 0; t->cacheD = r.cacheD;
		if (r.cacheA && !t->cache) t->place = -1;   // rejoué : il revient
	}
	std::vector<bool> pris(RANGS);
	for (Titre* t : titres) if (!t->cache && t->place >= 0) { if (t->place >= RANGS || pris[t->place]) t->place = -1; else pris[t->place] = true; }
	int l = 0;
	for (Titre* t : titres) if (!t->cache && t->place < 0) { while (pris[l]) l++; pris[l] = true; t->place = l; }
}
bool sauverOrdre() {   // écrit à côté puis remplace : une coupure ne perd pas le rangement
	if (!fichierOrdre[0]) return false;
	char tmp[84], bak[84]; snprintf(tmp, 84, "%s.tmp", fichierOrdre); snprintf(bak, 84, "%s.bak", fichierOrdre);
	u32 n = 0; for (Titre* t : titres) n += t->util != 0;
	const u32 g = std::min<u32>(gardes.size(), RANGS - std::min<u32>(n, RANGS)); n += g;
	FILE* f = fopen(tmp, "wb"); if (!f) return false;
	u32 som = ORDRE2 + n; bool ok = fwrite(&ORDRE2, 4, 1, f) == 1 && fwrite(&n, 4, 1, f) == 1;
	auto un = [&](const Rang& r) { ok = ok && fwrite(&r, sizeof(r), 1, f) == 1; som = som * 31 + jSum(&r, sizeof(r) / 4); };
	for (u32 k = 0; k < g; k++) un(gardes[k]);
	for (Titre* t : titres) if (t->util) { Rang r; memcpy(r.tid, t->tid, 4); r.crc = t->crc; r.place = t->place; r.cacheA = t->cache ? t->cacheA : 0; r.cacheD = t->cache ? t->cacheD : 0; un(r); }
	ok = ok && fwrite(&som, 4, 1, f) == 1;
	if (fclose(f) || !ok) { remove(tmp); return false; }
	if (ordreSain) { remove(bak); if (rename(fichierOrdre, bak)) remove(fichierOrdre); } else remove(fichierOrdre);
	return ordreSain = rename(tmp, fichierOrdre) == 0;
}

void chargerJournal() {
	JEntry* e = (JEntry*)malloc(J_SLOTS * sizeof(JEntry)); char c[64]; bool aBoot = false;
	for (Titre* t : titres) free(t);
	titres.clear(); tranches.clear(); parties.clear(); gardes.clear(); precedente = JHead(); fichierOrdre[0] = 0; cacheVide = true;
	lireDates(); enAttente = perdues = manquantes = 0; tropGros = chronoAbsent = carteLue = false; if (!e) { tropGros = true; return; }
	for (int d = 0; d < 2; d++) {
		if (access(racine[d], F_OK)) continue;
		carteLue = true; snprintf(c, 64, "%s_nds/journal", racine[d]);
		if (!access(c, F_OK) && !fichierOrdre[0]) snprintf(fichierOrdre, 80, "%s/ordre.dat", c);
		lireTitres(c); lireSessions(c); if (!access(c, F_OK)) copieSecours(c);
		JHead h; snprintf(c, 64, "%s_nds/nds-bootstrap/softResetParams.bin", racine[d]);
		lireReserve(c); int n = jReadPending(c, &h, e, J_SLOTS); if (n >= 0) ajouter(h, e, n);
		if (!aBoot) aBoot = verifierChrono(racine[d]);
	}
	free(e); if (!aBoot) chronoAbsent = true;
	for (Titre* t : titres) nomCourt(t);
	// Un titre sans aucune partie (journal effacé à la main) n'est pas affiché
	std::stable_sort(tranches.begin(), tranches.end(), [](const Tranche& a, const Tranche& b) { return a.heure < b.heure; });
	std::stable_sort(parties.begin(), parties.end(), [](const Partie& a, const Partie& b) { return a.heure < b.heure; });
	for (Titre* t : titres) if (!t->util) { t->cache = true; }
	lireOrdre();
	for (Titre* t : titres) if (!t->util) { t->cache = true; t->cacheA = 1; t->place = -1; }
}

template<class T> static auto deb(std::vector<T>& v, u32 h) { return std::lower_bound(v.begin(), v.end(), h, [](const T& a, u32 b) { return a.heure < b; }); }
static int casier(int ech, int per, int j0, u32 h) {
	if (ech == JOUR) return h % 24;
	if (ech != ANNEE) return h / 24 - j0;
	int a, m, j; dateDe(h / 24, a, m, j); return m - 1;
}
void lignes(int ech, int per, std::vector<Ligne>& l) {
	int j0, j1; bornes(ech, per, j0, j1); l.clear();
	if (titres.empty()) return;
	std::vector<Ligne> v(titres.size()); for (unsigned i = 0; i < v.size(); i++) v[i] = { (u16)i, 0, 0, false };
	for (auto i = deb(tranches, j0 * 24); i != tranches.end() && i->heure < (u32)j1 * 24; ++i) { v[i->t].images += i->images; v[i->t].inconnue |= i->inconnue; }
	for (auto i = deb(parties, j0 * 24); i != parties.end() && i->heure < (u32)j1 * 24; ++i) { v[i->t].util++; v[i->t].inconnue |= i->inconnue; }
	for (auto& x : v) if (x.images || x.util) l.push_back(x);
	std::stable_sort(l.begin(), l.end(), [](const Ligne& a, const Ligne& b) { return a.images != b.images ? a.images > b.images : a.util > b.util; });
}
const Resume& resume(int ech, int per) {
	static Resume c[8]; static int suiv = 0;
	if (cacheVide) { for (auto& r : c) r.ech = -1; cacheVide = false; }
	for (auto& r : c) if (r.ech == ech && r.per == per) return r;
	Resume& r = c[suiv]; suiv = (suiv + 1) & 7; memset(&r, 0, sizeof(r));
	int j0, j1; bornes(ech, per, j0, j1); r.ech = ech; r.per = per; r.n = ech == JOUR ? 24 : ech == ANNEE ? 12 : j1 - j0;
	auto t = tranches.begin(); auto p = parties.begin();
	for (; t != tranches.end() && t->heure < (u32)j1 * 24; ++t) {
		if (t->heure < (u32)j0 * 24) continue;
		r.images[casier(ech, per, j0, t->heure)] += t->images; r.totImages += t->images; r.inconnue |= t->inconnue;
	}
	for (; p != parties.end() && p->heure < (u32)j1 * 24; ++p) {
		r.cumUtil++; if (p->heure < (u32)j0 * 24) continue;
		r.util[casier(ech, per, j0, p->heure)]++; r.totUtil++; r.inconnue |= p->inconnue;
	}
	std::vector<Ligne> l; lignes(ech, per, l); r.logiciels = l.size(); r.favori = l.empty() ? -1 : l[0].t;
	r.lance = -1; u32 m = 0; for (const Ligne& x : l) if (x.util > m) { m = x.util; r.lance = x.t; }   // à égalité : le plus long temps
	return r;
}
