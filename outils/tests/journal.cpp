// Essais du journal et de sa copie de secours : fabrique un vrai journal avec le vrai chronometre, l'abime, puis le lit avec la vraie application.
#include <time.h>
#include <nds.h>
#include <stdio.h>
#include <string>
#include <vector>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include "donnees.h"
#include "journal_core.h"
bool affichable(const char*) { return true; }   // les polices ne sont pas dans cet essai
Perso perso; u16 faussevram[2][256*256]; typedef std::vector<u8> V;
static time_t T0 = 1798660800; extern "C" time_t faux_temps(time_t* t) noexcept { if (t) *t = T0; return T0; }
#define P "sd:/_nds/nds-bootstrap/softResetParams.bin"
#define J "sd:/_nds/journal"
static V lit(std::string p) { V v; FILE* f = fopen(p.c_str(), "rb"); if (!f) return v; int c; while ((c = fgetc(f)) != EOF) v.push_back(c); fclose(f); return v; }
static void ec(std::string p, const V& v) { FILE* f = fopen(p.c_str(), "wb"); if (!v.empty()) fwrite(v.data(), 1, v.size(), f); fclose(f); }
static u32 g = 1; static u32 h() { g ^= g << 13; g ^= g >> 17; g ^= g << 5; return g; }
static void joue(const char* id, u32 im) { V r(0x3000); memcpy(&r[12], id, 4); ec("jeu", r); T0 += 7200; jLaunch(P, 0, J, "jeu", false, false); int a, m, j; dateDe(T0/86400, a, m, j); V v = lit(P); u32 e = ((a-2000) << 4 | m) << 18 | im; memcpy(&v[J_SLOT_OFF + ((j-1)*24 + T0/3600%24)*4], &e, 4); ec(P, v); }
static void carte(int n) { if (system("rm -rf sd: && mkdir -p sd:/_nds/journal sd:/_nds/nds-bootstrap")) exit(9); T0 = 1798660800; V b(512); memcpy(&b[0x170], "JRNL", 4); ec("sd:/_nds/nds-bootstrap-release.nds", b); V v(4096); memset(&v[0], 255, 4); ec(P, v); char id[5] = "AAAE"; for (int i = 0; i < n; i++) { id[0] = 'A' + i % 5; joue(id, 107687); } }   // 30 min chacune
struct R { double h; u32 util, inc; int manque, titres; bool chrono, ok; u32 cum; };
enum { LIRE, REMETTRE, OUBLIER };
static R lire(int f = LIRE) { int q[2]; if (pipe(q)) exit(9); if (!fork()) { chargerJournal(); R r = {}; r.ok = true; if (f == REMETTRE) { resume(ANNEE, 2026); r.ok = remettreCopie(); chargerJournal(); } if (f == OUBLIER) r.ok = oublierCopie(); for (Titre* t : titres) if (t->util) { r.h += t->images / 59.8261 / 3600; r.util += t->util; r.inc += t->inconnues; r.titres++; } r.manque = manquantes; r.chrono = chronoAbsent; r.cum = resume(ANNEE, 2030).cumUtil; if (write(q[1], &r, sizeof r)) {} _exit(0); } R r = {}; close(q[1]); if (read(q[0], &r, sizeof r) != sizeof r) { puts("ECHEC : application arretee"); exit(1); } close(q[0]); wait(0); return r; }
static void sect(std::string p, size_t o, size_t l = 512) { V v = lit(p); for (size_t i = o; i < o + l && i < v.size(); i++) v[i] = h(); ec(p, v); }
static int faute = 0; static void verif(bool ok, const char* s, const R& r) { if (!ok) { faute++; printf("ECHEC : %s (%u parties, %.2f h, manque %d)\n", s, r.util, r.h, r.manque); } }
#define DAT J "/sessions.dat"
#define BAK J "/sessions.bak"
// Rangement, dates et coupures : chaque essai échoue avec la version 7 (compiler avec -DVERSION7 pour le vérifier)
template<class F> static void dans(F f) { fflush(stdout); if (!fork()) { faute = 0; chargerJournal(); f(); fflush(stdout); _exit(faute > 99 ? 99 : faute); } int s; wait(&s); faute += WIFEXITED(s) ? WEXITSTATUS(s) : 1; }
static Titre* jeu(const char* id) { for (Titre* t : titres) if (!memcmp(t->tid, id, 4)) return t; return NULL; }
static bool visible(const char* id) { bool v = false; int q[2]; if (pipe(q)) exit(9); fflush(stdout); if (!fork()) { chargerJournal(); Titre* t = jeu(id); v = t && t->util && !t->cache; if (write(q[1], &v, 1)) {} _exit(0); } if (read(q[0], &v, 1)) {} close(q[0]); close(q[1]); wait(0); return v; }
static void retirer(const char* id) { dans([&] { Titre* t = jeu(id); t->cache = true; t->cacheA = t->util;
#ifndef VERSION7
	t->cacheD = t->derniere;
#endif
	verif(sauverOrdre(), "retrait garde", R{}); }); }
#define ORD J "/ordre.dat"
static V ordre1(u32 cacheA) { V o(4 + 12); memcpy(&o[0], "JRD1", 4); memcpy(&o[4], "AAAE", 4); o[10] = 7; memcpy(&o[12], &cacheA, 4); return o; }
static void nouveaux() {
	const R z{};
	// journal coupé n'importe où, puis des parties avant d'ouvrir l'application
	for (int c = 0; c < 40; c++) { carte(100); lire(); V v = lit(DAT); v.resize(2000 + c); ec(DAT, v); for (int k = 0; k < 3; k++) joue("CAAE", 107687); R r = lire(REMETTRE); verif(r.util == 103 && !r.manque, "journal coupe : les parties suivantes sont lisibles", r); }
	// parties déjà décalées par la version 7 : relues
	carte(5); lire(); { V v = lit(DAT), w(v.begin(), v.begin() + 32); V d = v; d.push_back(0); u32 k[8]; memcpy(k, &w[0], 32); k[1] += 99999; k[7] = jSum(k, 7); d.insert(d.end(), (u8*)k, (u8*)k + 32); ec(DAT, d); R r = lire(); verif(r.util == 6, "partie decalee relue", r); }
	// rangement
	carte(20); retirer("AAAE"); verif(!visible("AAAE") && visible("BAAE"), "jeu retire", z); joue("AAAE", 1000); joue("BAAE", 1000); verif(visible("AAAE"), "rejoue : il revient", z);
	carte(50); retirer("AAAE"); remove(DAT); joue("AAAE", 1000); lire(OUBLIER); verif(visible("AAAE"), "journal remis a zero : le jeu revient a la premiere partie", z);
	int perdu = 0, change = 0; for (int i = 0; i < 300; i++) { carte(20); dans([] { sauverOrdre(); }); dans([] { std::swap(titres[0]->place, titres[3]->place); sauverOrdre(); }); g = i * 7919 + 1; V v = lit(ORD); const int o = h() % v.size(), n = 1 + h() % 16; for (int k = o; k < o + n && k < (int)v.size(); k++) v[k] = h(); if (h() % 4 == 0) v.resize(o); ec(ORD, v);
		int q[2]; if (pipe(q)) exit(9); if (!fork()) { chargerJournal(); char b[2] = { 0, 0 }; for (Titre* t : titres) if (t->util) { b[0] |= t->cache; b[1] |= t->nouveau; } if (write(q[1], b, 2)) {} _exit(0); } char b[2] = { 1, 1 }; if (read(q[0], b, 2)) {} close(q[0]); close(q[1]); wait(0); perdu += b[0]; change += b[1]; }
	printf("rangement abime 300 fois : jeu disparu %d, rangement oublie %d\n", perdu, change); verif(!perdu && !change, "rangement abime", z);
	carte(20); ec(ORD, ordre1(4)); verif(!visible("AAAE"), "ancien rangement relu : jeu retire", z); ec(ORD, ordre1(0)); dans([] { verif(jeu("AAAE")->place == 7, "ancien rangement relu : place", R{}); }); ec(ORD, ordre1(0x7FFFFFFF)); verif(visible("AAAE"), "ancien rangement, valeur impossible : jeu visible", z);
	// coupures pendant le remplacement du rangement
	for (int k = 0; k < 4; k++) { carte(20); dans([] { sauverOrdre(); }); dans([] { jeu("AAAE")->place = 9; sauverOrdre(); }); V o = lit(ORD); if (k == 0) ec(ORD ".tmp", V(o.begin(), o.begin() + 30)); if (k == 1) { rename(ORD, ORD ".tmp"); } if (k == 2) { rename(ORD, ORD ".tmp"); remove(ORD ".bak"); } if (k == 3) { remove(ORD ".bak"); ec(ORD ".tmp", o); } dans([] { verif(jeu("AAAE")->place == 9, "coupure pendant le rangement", R{}); }); }
	// plus de 512 jeux
	carte(0); for (int i = 0; i < 600; i++) { char id[5]; sprintf(id, "%04d", i); joue(id, 1000); } dans([] { int n = 0; for (Titre* t : titres) n += t->util && !strcmp(t->nom, "jeu"); verif(n == 600, "600 jeux : tous ont leur nom", R{}); });
	// partie incomplète qui passe minuit
	{ carte(1); V r(0x3000); memcpy(&r[12], "KWAE", 4); ec("ware", r); T0 = 1798671000; jLaunch(P, 0, J, "ware", true, false); V v = lit(P); const time_t t = T0; for (int i = 0; i < 3; i++) { const time_t q = t + i * 3600; int a, m, j; dateDe(q / 86400, a, m, j); u32 e = ((a - 2000) << 4 | m) << 18 | 100000; memcpy(&v[J_SLOT_OFF + ((j - 1) * 24 + q / 3600 % 24) * 4], &e, 4); } ec(P, v); T0 += 9000;
		dans([&] { for (int d = 0; d < 2; d++) { const Resume& x = resume(JOUR, t / 86400 + d); verif(x.totImages && x.inconnue, "apres minuit, la duree reste incomplete", R{}); std::vector<Ligne> l; lignes(JOUR, t / 86400 + d, l); bool i = false; for (auto& y : l) i |= y.inconnue; verif(i, "et sa ligne aussi", R{}); } }); }
#ifndef VERSION7
	// dates impossibles : 2000, puis 2036
	carte(3); { const time_t t = T0; T0 = 946684800 + 86400; joue("DAAE", 107687); T0 = t + 86400L * 3650; joue("EAAE", 107687); T0 = t; joue("AAAE", 1000); joue("BAAE", 1000); }
	const V avant = lit(DAT);
	dans([] { verif(datesFausses == 2 && demanderDates() && !horlogeFausse && parties.size() == 7, "dates fausses reconnues", R{}); verif(choisirDates(true), "choix garde", R{}); chargerJournal(); u32 u = 0; u64 im = 0; for (Titre* t : titres) u += t->util, im += t->images; verif(u == 7 && im > 107687 * 4, "le temps reste dans les totaux", R{}); verif(parties.size() == 5 && jeu("DAAE")->premiere == ~0u && jeu("EAAE")->derniere == 0 && !demanderDates(), "dates ignorees", R{}); });
	dans([] { verif(parties.size() == 5 && !demanderDates(), "choix retrouve", R{}); }); verif(lit(DAT) == avant, "journal inchange", z);
	dans([] { choisirDates(false); chargerJournal(); verif(parties.size() == 7 && !demanderDates(), "non : garde aussi, reversible", R{}); }); dans([] { verif(parties.size() == 7 && !demanderDates(), "la question ne revient pas", R{}); });
	{ const time_t t = T0; T0 += 86400L * 3650; joue("EAAE", 1000); T0 = t; } dans([] { verif(datesFausses == 3 && demanderDates(), "nouvelle date fausse : la question revient", R{}); });
	// horloge fausse maintenant : rien n'est ignoré ni proposé, même après un « oui »
	dans([] { choisirDates(true); }); { const time_t t = T0; T0 = 946684800 + 5000; dans([] { verif(horlogeFausse && !demanderDates() && !datesFausses && parties.size() == 8, "horloge revenue en 2000", R{}); }); T0 = t; } dans([] { verif(parties.size() == 5, "horloge reglee : le choix s'applique de nouveau", R{}); });
	for (const char* x : { "", "oui", "oui -4", "bla 3", "oui 99999999999999999999" }) { ec(J "/dates.txt", V(x, x + strlen(x))); dans([] { verif(parties.size() == 8 || parties.size() == 5, "fichier des dates abime", R{}); }); }
#endif
}
int main(int nb, char**) {   // avec un argument : seulement les essais du rangement, des dates et des coupures
	if (nb > 1) { nouveaux(); printf("rangement, dates et coupures : %d echec(s)\n", faute); return faute != 0; }
	R r; carte(600); r = lire(); verif(r.util == 600 && !r.manque && lit(DAT) == lit(BAK), "journal sain, copie complete", r);
	for (size_t o : { 0, 4096, 9728, 18000 }) {   // début, milieu, fin
		carte(600); lire(); V ref = lit(DAT); sect(DAT, o); r = lire(); const int m = r.manque; verif(m > 0 && r.util + m == 600 && lit(BAK) == ref, "journal abime : signale, copie intacte", r);
		joue("AAAE", 107687); joue("BAAE", 107687); r = lire(); verif(r.manque == m && r.util == 602u - m, "journal abime puis deux parties", r);
		r = lire(REMETTRE); verif(r.ok && r.util == 602 && !r.manque && r.cum == 602, "tout est remis", r); r = lire(); verif(r.util == 602 && !r.manque, "la question ne revient pas", r);
		carte(600); lire(); ref = lit(DAT); sect(BAK, o); r = lire(); verif(!r.manque && r.util == 600 && lit(DAT) == ref, "copie abimee : journal non accuse", r); remove(DAT); r = lire(REMETTRE); verif(r.util == 600, "la copie s'est reparee toute seule", r);
	}
	carte(600); lire(); sect(DAT, 2048); sect(BAK, 12288); r = lire(REMETTRE); verif(r.util == 600 && !r.manque, "les deux abimes a des endroits differents", r); remove(DAT); r = lire(REMETTRE); verif(r.util == 600, "et la copie est redevenue complete", r);
	for (int c = 1; c < 33; c++) { carte(300); lire(); V v = lit(DAT); v.resize(5000 + c); ec(DAT, v); r = lire(REMETTRE); verif(r.util == 300 && !r.manque, "journal coupe", r); joue("CAAE", 107687); r = lire(); verif(r.util == 301 && !r.manque, "journal coupe puis une partie", r); }
	carte(300); lire(); { V b = lit(DAT); remove(DAT); joue("AAAE", 107687); joue("AAAE", 107687); r = lire(); verif(r.manque >= 299 && r.util == 3, "journal efface : question", r); r = lire(OUBLIER); verif(r.ok, "repartir de zero", r); r = lire(); verif(!r.manque && r.util == 3, "la question ne revient pas apres le refus", r); verif(lit(J "/sessions.o01") == lit(J "/sessions.o01") && lit(J "/sessions.o01").size() >= b.size(), "l'ancienne copie est gardee", r); remove(DAT); r = lire(); verif(r.manque == 2, "la nouvelle copie fonctionne", r); r = lire(OUBLIER); verif(r.ok && !lit(J "/sessions.o02").empty(), "deuxieme mise de cote", r); }
	carte(300); lire(); remove(DAT); mkdir(DAT, 0777); r = lire(REMETTRE); verif(!r.ok && lit(BAK).size() > 9000, "carte bloquee : echec annonce, copie intacte", r); rmdir(DAT); r = lire(REMETTRE); verif(r.util == 300, "puis tout revient", r);
	double tot = 0, mx = 0; int faux = 0; for (int i = 0; i < 1500; i++) { carte(1); g = i * 104729 + 1; sect(P, 0x200 + 512 * (1 + h() % 5), i % 3 ? 512 : 2560); r = lire(); const double f = r.h - .5; if (f > .01) faux++; if (f > mx) mx = f; if (f > 0) tot += f; } printf("mesure abimee : temps invente dans %d cas sur 1500, moyenne %.3f h, pire %.2f h\n", faux, tot / 1500, mx); verif(tot / 1500 < .03, "mesure abimee", r);
	carte(3); V b = lit("sd:/_nds/nds-bootstrap-release.nds"), n = b; n[0x170] = 0; ec("sd:/_nds/nds-bootstrap-nightly.nds", n); mkdir("sd:/_nds/TWiLightMenu", 0777);
	for (int k = 0; k < 2; k++) { std::string t = "[SRLOADER]\r\nX = 1\r\nBOOTSTRAP_FILE = " + std::to_string(k) + "\r\n"; ec("sd:/_nds/TWiLightMenu/settings.ini", V(t.begin(), t.end())); r = lire(); verif(r.chrono == (k == 1), "version choisie par TWiLight", r); }
	printf("journal et copie : %d echec(s)\n", faute); return faute != 0;
}
