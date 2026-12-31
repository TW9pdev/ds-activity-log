"""Transforme une COPIE de main.cpp : essaie les messages de l'ouverture l'un après l'autre, les prénoms, l'alerte de rangement
non gardé et la durée inconnue. Usage : messages.py main.cpp (le programme obtenu se lance dans un dossier avec une carte vide)"""
import sys
p = sys.argv[1]; s = open(p, encoding='utf8').read(); a = '	while (1) {\n		scanKeys();'; assert s.count(a) == 1
s = s.replace(a, '	exit(essais());\n' + a).replace('int main() {', r'''#include <sys/stat.h>
static int faux; static void ok(bool b, const char* q) { if (!b) faux++, printf("ECHEC : %s\n", q); }
static bool dit(Texte t) { char m[700], o[1200]; snprintf(m, 700, tr(t), 2); const char* l[9]; const int n = couper(p12, m, 220, o, sizeof(o), l, 9); if (!boite.vue || boite.n != n) return false; for (int i = 0; i < n; i++) if (strcmp(l[i], boite.l[i])) return false; return true; }
static void suite(u32 k) { gererBoite(k); annoncer(); }
static void appelle(const char* n, const char* attendu) { perso.nameLen = 0; for (const char* c = n; *c; ) { u32 x = (u8)*c++; if (x >= 0xC0) x = (x & 31) << 6 | (*c++ & 63); perso.name[perso.nameLen++] = x; } nommer(); if (strcmp(proprio, attendu)) faux++, printf("ECHEC : %s au lieu de %s\n", proprio, attendu); }
static int essais() {
	langueManuelle = 2; reglerLangue(); boite.vue = false;
	static const char* noms[][2] = { { "Paul", "Activités de Paul" }, { "Anna", "Activités d'Anna" }, { "Élodie", "Activités d'Élodie" }, { "élodie", "Activités d'élodie" }, { "Yanis", "Activités de Yanis" }, { "Yves", "Activités d'Yves" }, { "Ömer", "Activités d'Ömer" }, { "Çelik", "Activités de Çelik" }, { "Ñ", "Activités de Ñ" }, { "Y", "Activités de Y" }, { "", "Mes activités" } };
	for (auto& n : noms) appelle(n[0], n[1]);
	// tous les problèmes à la fois ; « Non » puis « Plus tard » à la question du journal
	lisible = true; chronoAbsent = true; perdues = 2; enAttente = 1; manquantes = 2; tropGros = true; datesFausses = 2; horlogeFausse = false; etape = 0; boite.vue = false;
	annoncer(); ok(dit(T_M_CHRONO), "1 chronometre"); annoncer(); ok(dit(T_M_CHRONO), "un message a la fois"); suite(KEY_A); ok(dit(T_M_PERDUES), "2 parties perdues"); suite(KEY_A); ok(dit(T_M_MANQUE), "3 parties a remettre"); suite(KEY_B); ok(dit(T_M_REFUS), "3 bis confirmation"); suite(KEY_B); ok(dit(T_M_GROS), "4 journal gros"); suite(KEY_A); ok(dit(T_M_DATES), "5 dates"); suite(KEY_B); ok(!boite.vue || dit(T_M_GARDE), "fin"); gererBoite(KEY_A); annoncer(); ok(!boite.vue, "plus rien");
	// « Remettre » relit le journal, puis la suite continue
	manquantes = 2; tropGros = false; horlogeFausse = false; chronoAbsent = false; etape = 3; annoncer(); ok(dit(T_M_MANQUE), "a remettre"); gererBoite(KEY_A); ok(!manquantes, "journal relu"); annoncer(); ok(etape == 7, "suite apres remettre"); boite.vue = false;
	lisible = false; etape = 0; chronoAbsent = true; annoncer(); ok(dit(T_M_ILLISIBLE), "carte illisible"); suite(KEY_A); ok(!boite.vue, "et rien d'autre");
	lisible = true; chronoAbsent = false; perdues = enAttente = manquantes = 0; horlogeFausse = true; etape = 0; annoncer(); ok(dit(T_M_HORLOGE), "horloge fausse"); boite.vue = false; horlogeFausse = false;
	// carte bloquée : une alerte par visite, et l'essai suivant réussit
	system("mkdir -p sd:/_nds/journal/ordre.dat.tmp/x"); chargerJournal(); ditOrdre = false; garderOrdre(); ok(dit(T_M_GARDE) && ordreModifie, "rangement non garde : alerte"); boite.vue = false; garderOrdre(); ok(!boite.vue && ordreModifie, "une seule fois"); system("rm -r sd:/_nds/journal/ordre.dat.tmp"); garderOrdre(); ok(!boite.vue && !ordreModifie, "puis garde");
	printf("messages et prenoms : %d echec(s)\n", faux); return faux != 0;
}
int main() {''', 1)
open(p, 'w', encoding='utf8').write(s)
