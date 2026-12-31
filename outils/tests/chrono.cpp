// Essais de la partie chronomètre (commun/journal_core.c) : fichiers abîmés, coupures, lancements répétés.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <string>
#include <time.h>
#include <unistd.h>
#include <vector>
#include "journal_core.h"
typedef std::vector<uint8_t> V; static uint32_t g = 1; static uint32_t h() { g ^= g << 13; g ^= g >> 17; g ^= g << 5; return g; }
static uint32_t h_() { return h(); }
static V lit(const char* p) { V v; FILE* f = fopen(p, "rb"); if (!f) return v; int c; while ((c = fgetc(f)) != EOF) v.push_back(c); fclose(f); return v; }
static void ecrit(const char* p, const V& v) { FILE* f = fopen(p, "wb"); fwrite(v.data(), 1, v.size(), f); fclose(f); }
static bool connu(const char* id, uint16_t crc) { V t = lit("j/titles.dat"); for (size_t i = 0; i + 4096 <= t.size(); i += 4096) if (!memcmp(&t[i], id, 4) && (t[i + 4] | t[i + 5] << 8) == crc) return true; return false; }
static void rom(const char* p, const char* id, uint16_t crc) {
	V r(0x3000); for (auto& b : r) b = h(); memcpy(&r[12], id, 4); uint32_t b = h() % 5 ? 0x1000 : h() % 3 ? h() : 0; memcpy(&r[0x68], &b, 4); memcpy(&r[0x15E], &crc, 2); r[0x1000] = h() % 5; r[0x1001] = 1; if (h() % 8 == 0) r.resize(h() % r.size()); ecrit(p, r);
}
static void abimer(const char* p) { V v = lit(p); if (v.empty()) return; int k = h() % 4; if (k == 0) v.resize(h() % v.size()); else if (k == 1) for (int i = 0; i < 20; i++) v[h() % v.size()] = h(); else if (k == 2) { size_t s = h() % v.size() / 512 * 512; for (size_t i = s; i < s + 512 && i < v.size(); i++) v[i] = h(); } else v.clear(); ecrit(p, v); }
// Lit tout ce qui est rangé puis en réserve, comme l'application ; renvoie les images comptées
struct S { std::string tid; uint32_t start, images, flags; };
static std::vector<S> toutes(bool res = true) {
	std::vector<S> r; V v = lit("j/sessions.dat"); std::vector<uint32_t> w(v.size() / 4 + 1); if (!v.empty()) memcpy(w.data(), v.data(), v.size() / 4 * 4); int n = v.size() / 4, p;
	auto un = [&](const uint32_t* q, int k) { S s; s.tid.assign((const char*)(q + 2), 4); s.start = q[1]; s.flags = q[3] >> 16; s.images = 0; for (uint32_t i = 0; i < q[4]; i++) s.images += q[6 + 2 * i]; if (r.empty() || r.back().tid != s.tid || r.back().start != s.start) r.push_back(s); };
	for (int i = 0; i < n; ) { int k = jRecWords(&w[i], n - i); if (k) un(&w[i], k), i += k; else i++; }
	if (res) { uint32_t q[J_RES_WORDS + 1]; int m = jReadReserve("p", q, &p); for (int i = 0; i < m; ) { int k = jRecWords(q + i, m - i); un(q + i, k); i += k; } }
	return r;
}
static uint32_t maintenant = 1798660800; extern "C" time_t faux_temps(time_t*) { return maintenant += 7; }
static void petite(const char* p, const char* id) { V r(0x3000); memcpy(&r[12], id, 4); ecrit(p, r); }
// Écrit une heure de jeu à l'heure actuelle, comme le chronomètre
static void joue(int, uint32_t im) { maintenant += 3600; time_t t = maintenant; struct tm d; gmtime_r(&t, &d); V v = lit("p"); uint32_t e = ((d.tm_year - 100u) << 4 | (d.tm_mon + 1)) << 18 | im; memcpy(&v[J_SLOT_OFF + ((d.tm_mday - 1) * 24 + d.tm_hour) * 4], &e, 4); ecrit("p", v); }
static int faute = 0; static void verif(bool ok, const char* q) { if (!ok) { faute++; printf("ECHEC : %s\n", q); } }
static void neuf() { rmdir("j/sessions.dat"); remove("j/sessions.dat"); remove("j/titles.dat"); V v(4096); memset(&v[0], 255, 4); ecrit("p", v); }
static void precis() {
	const char* id[] = { "AAAE", "BBBE", "CCCE", "DDDE" }; for (auto x : id) petite(x, x); petite("gs", "BO5P");
	// carte pleine pendant n parties, puis place retrouvée
	for (int n = 1; n < 40; n++) { neuf(); mkdir("j/sessions.dat", 0777); uint32_t attendu = 0; int perd = 0;
		for (int i = 0; i < n; i++) { jLaunch("p", 0, "j", id[i & 3], false, false); joue(24 * 5 + i % 20, 1000 + i); attendu += 1000 + i; }
		jLaunch("p", 0, "j", "gs", false, false); uint32_t q[J_RES_WORDS + 1]; jReadReserve("p", q, &perd); auto a = toutes(); verif((int)a.size() + perd == n, "carte pleine : chaque partie est gardee ou signalee perdue"); verif(perd == (n > 16 ? n - 16 : 0), "16 parties courtes tiennent dans la reserve");
		rmdir("j/sessions.dat"); jLaunch("p", 0, "j", "AAAE", false, false); auto b = toutes(false); uint32_t s = 0; for (auto& x : b) s += x.images; uint32_t g = 0; for (auto& x : a) g += x.images; verif(s == g && b.size() == a.size() + 1, "place retrouvee : tout est range"); verif(perd || s == attendu, "aucune minute perdue"); jReadReserve("p", q, &perd); verif(!perd && jReadReserve("p", q, &perd) == 0, "reserve videe"); }
	// coupure entre le rangement et l'effacement de la réserve : aucun double compte
	for (int n = 1; n < 8; n++) for (int cut = 0; cut < n; cut++) { neuf(); mkdir("j/sessions.dat", 0777); uint32_t s0 = 0; for (int i = 0; i < n; i++) { jLaunch("p", 0, "j", id[i & 3], false, false); joue(50 + i, 5000 + i); s0 += 5000 + i; } jLaunch("p", 0, "j", "gs", false, false); rmdir("j/sessions.dat");
		uint32_t q[J_RES_WORDS + 1]; int p, m = jReadReserve("p", q, &p), o = 0; V plein = lit("p"); FILE* f = fopen("j/sessions.dat", "ab"); for (int i = 0; i <= cut; i++) { int k = jRecWords(q + o, m - o); fwrite(q + o, 4, k, f); if (i < cut) o += k; } fclose(f);
		memset(&plein[J_RES_OFF], 0, 540); memcpy(&plein[J_RES_OFF], q + o, (m - o) * 4); ecrit("p", plein); jLaunch("p", 0, "j", "AAAE", false, false); uint32_t s = 0; for (auto& x : toutes()) s += x.images; verif(s == s0, "coupure : ni perte ni double compte"); }
	// cases impossibles
	JHead h; static JEntry e[J_SLOTS]; auto lu = [&](uint32_t mot, int case_, uint32_t quand = 1796900400) { neuf(); maintenant = quand; jLaunch("p", 0, "j", "AAAE", false, false); joue(10, 60000); V v = lit("p"); memcpy(&v[J_SLOT_OFF + case_ * 4], &mot, 4); ecrit("p", v); int n = jReadPending("p", &h, e, J_SLOTS); uint32_t s = 0; for (int i = 0; i < n; i++) s += e[i].frames; return s; };
	auto mot = [](uint32_t a, uint32_t m, uint32_t im) { return (a << 4 | m) << 18 | im; };
	verif(lu(0xFFFFFFFF, 20) == 60000 && h.flags & J_FLAG_PARTIEL, "case FF refusee et signalee"); verif(lu(mot(26, 13, 100), 20) == 60000 && h.flags & J_FLAG_PARTIEL, "mois 13 refuse"); verif(lu(mot(26, 0, 100), 20) == 60000, "mois 0 refuse"); verif(lu(mot(26, 2, 100), 24 * 30) == 60000, "31 fevrier refuse"); verif(!jEntryOk(27 << 20 | 2 << 16 | 29 << 8, 100), "29 fevrier 2027 refuse"); verif(jEntryOk(28 << 20 | 2 << 16 | 29 << 8, 100), "29 fevrier 2028 accepte");
	// départ le 10/12/2026 à 11 h, une heure jouée à 12 h (case 9*24+12) ; la case voisine est à 13 h
	const int c = 9 * 24 + 13; verif(lu(mot(26, 12, 240001), c) == 60000, "plus d'une heure refuse"); verif(lu(mot(26, 12, 215374), c) == 275374 && !(h.flags & J_FLAG_PARTIEL), "heure pleine acceptee"); verif(lu(mot(26, 12, 219000), c) == 279000 && !h.flags, "heure un peu depassee acceptee");
	verif(lu(mot(26, 12, 100), c - 4) == 60000 && h.flags & J_FLAG_PARTIEL, "avant le debut de la partie : refuse"); verif(lu(mot(26, 12, 100), c + 48) == 60000 && h.flags & J_FLAG_PARTIEL, "apres maintenant : refuse"); verif(lu(mot(25, 12, 100), c) == 60000, "autre annee refusee");
	// horloge remise en arrière après la partie, d'une heure puis de trois ans : le temps joué reste compté
	for (uint32_t recul : { 3600u, 86400u * 1096 }) { neuf(); maintenant = 1796900400; jLaunch("p", 0, "j", "AAAE", false, false); joue(0, 60000); joue(0, 50000); maintenant -= recul; int n = jReadPending("p", &h, e, J_SLOTS); verif(n == 2 && !h.flags && e[0].frames + e[1].frames == 110000, "horloge reculee : rien n'est perdu"); }
	// veille de 40 jours au milieu d'une partie, et passage à la nouvelle année
	neuf(); maintenant = 1798750800; jLaunch("p", 0, "j", "AAAE", false, false); for (int i = 0; i < 6; i++) joue(0, 1000); maintenant += 86400 * 40; joue(0, 1000); verif(jReadPending("p", &h, e, J_SLOTS) == 7 && !h.flags, "longue veille et nouvelle annee");
	// calendrier : comparé à celui de l'ordinateur
	for (int k = 0; k < 36500; k++) { time_t t = 946684800 + k * 86400L; struct tm d; gmtime_r(&t, &d); if (jHours((d.tm_year + 1900) << 20 | (d.tm_mon + 1) << 16 | d.tm_mday << 8 | 5) != t / 3600 + 5) { verif(false, "calendrier"); break; } }
	// icône abîmée : réparée au lancement suivant, sauf si la bannière du jeu n'est pas sûre
	for (int bonne = 0; bonne < 2; bonne++) { neuf(); V r(0x3000); memcpy(&r[12], "ICOE", 4); r[0x69] = 0x10; r[0x1000] = 1; for (int i = 0x1020; i < 0x1840; i++) r[i] = h_(); uint16_t s = 0xFFFF; for (int i = 0x1020; i < 0x1840; i++) { s ^= r[i]; for (int b = 0; b < 8; b++) s = s & 1 ? s >> 1 ^ 0xA001 : s >> 1; } s ^= !bonne; memcpy(&r[0x1002], &s, 2); ecrit("ico", r);
		jLaunch("p", 0, "j", "AAAE", false, false); jLaunch("p", 0, "j", "ico", false, false); jLaunch("p", 0, "j", "BBBE", false, false); V t = lit("j/titles.dat"), u = t; for (int i = 4096 + 2100; i < 4096 + 2500; i++) u[i] ^= 85; ecrit("j/titles.dat", u); jLaunch("p", 0, "j", "ico", false, false); verif(lit("j/titles.dat") == (bonne ? t : u), "icone abimee"); }
	// durées jamais sûres
	auto dr = [&](const char* r, bool w, bool l) { neuf(); jLaunch("p", 0, "j", r, w, l); jReadPending("p", &h, e, J_SLOTS); return h.flags; };
	verif(dr("AAAE", true, false) == 1 && dr("gs", false, true) == 1 && dr("gs", false, false) == 0 && dr("AAAE", false, true) == 0 && dr("AAAE", false, false) == 0, "marque duree jamais sure");
	printf("essais precis : %d echec(s)\n", faute); neuf();
}
int main(int, char** a) {
	int mauvais = 0, coupures = 0; const int N = atoi(a[1]); mkdir("j", 0777); precis();
	// 1. Coupure à chaque longueur possible pendant l'ajout d'un jeu : les suivants doivent rester lisibles
	for (int n = 1; n < 4096; n += 37) { remove("j/titles.dat"); remove("j/sessions.dat"); ecrit("p", V(4096)); rom("a.nds", "AAAE", 1); V r = lit("a.nds"); r.resize(0x3000); memcpy(&r[12], "AAAE", 4); r[0x15E] = 1; r[0x15F] = 0; ecrit("a.nds", r); memcpy(&r[12], "BBBE", 4); ecrit("b.nds", r); memcpy(&r[12], "CCCE", 4); ecrit("c.nds", r);
		jLaunch("p", 0, "j", "a.nds", false, false); jLaunch("p", 0, "j", "b.nds", false, false); V t = lit("j/titles.dat"); t.resize(4096 + n); ecrit("j/titles.dat", t);
		jLaunch("p", 0, "j", "c.nds", false, false); jLaunch("p", 0, "j", "b.nds", false, false); coupures++; if (!connu("AAAE", 1) || !connu("BBBE", 1) || !connu("CCCE", 1)) mauvais++; }
	printf("coupures simulees %d, jeux perdus dans %d cas\n", coupures, mauvais);
	// 2. Au hasard
	for (int i = 0; i < N; i++) { char id[5]; for (int k = 0; k < 4; k++) id[k] = 'A' + h() % 6; id[4] = 0; rom("r.nds", id, h() % 3);
		if (h() % 3 == 0) abimer("p"); if (h() % 6 == 0) abimer("q"); if (h() % 6 == 0) abimer("j/titles.dat"); if (h() % 6 == 0) abimer("j/sessions.dat"); if (h() % 9 == 0) ecrit("p", V(4096, h() % 2 ? 255 : 0)); if (h() % 30 == 0) remove("j/titles.dat"), remove("j/sessions.dat");
		jLaunch("p", h() % 2 ? "q" : 0, "j", h() % 40 ? "r.nds" : "absent.nds", h() % 2, h() % 2); }
	printf("%d lancements au hasard termines\n", N); return faute || mauvais;
}
