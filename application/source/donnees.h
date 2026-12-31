// Journal d'activité DS - lecture du journal et calculs. GPL-3.0-or-later.
#pragma once
#include <nds.h>
#include <vector>
struct Titre {
	char tid[4]; u16 crc; char* nom;        // UTF-8, lignes séparées par \n
	u8 icone[512]; u16 pal[16]; bool aIcone;
	u64 images, sures;                      // sures : temps des parties entièrement mesurées
	u32 util, inconnues;                    // parties dont la durée est inconnue ou incomplète
	u32 premiere, derniere;                 // heures depuis 1970 ; premiere = ~0 : aucune date sûre
	int place; bool cache, nouveau; u32 cacheA, cacheD;   // logithèque ; retiré : utilisations et dernière heure à ce moment
	char court[100];                        // nom sur une ligne, sans l'éditeur
};
struct Tranche { u32 heure, images; u16 t; bool inconnue; };   // temps joué dans une heure donnée ; inconnue : partie incomplète
struct Partie  { u32 heure; u16 t; bool inconnue; };
extern std::vector<Titre*> titres;
extern std::vector<Tranche> tranches;
extern std::vector<Partie> parties;
extern int enAttente, perdues;    // carte pleine : parties gardées dans la réserve, et parties perdues
extern int manquantes;            // parties présentes dans la copie de secours mais plus dans le journal
extern bool carteLue, chronoAbsent, tropGros;   // tropGros : tout n'a pas pu être lu, faute de mémoire

void chargerJournal();             // peut être rappelée : tout est relu
bool remettreCopie();              // remet dans le journal les parties manquantes
bool oublierCopie();               // met l'ancienne copie de côté et en commence une autre
bool sauverOrdre();
extern int datesFausses;          // parties datées du futur, ou d'avant l'existence du chronomètre
extern bool horlogeFausse;        // la date actuelle de la console est elle-même impossible
bool demanderDates();             // faut-il proposer d'ignorer ces dates ?
bool choisirDates(bool ignorer);  // garde la réponse ; le journal n'est pas modifié. À suivre d'un chargerJournal()
int  lireLangue(char* choix);      // langue choisie dans l'application (« fr ») ou "" ; renvoie celle de TWiLight Menu++, -1 si automatique
bool ecrireLangue(const char* choix);

enum { JOUR, SEMAINE, MOIS, ANNEE };
int  jourDe(int a, int m, int j);
void dateDe(int jour, int& a, int& m, int& j);
int  periodeDe(int ech, int jour);
void bornes(int ech, int per, int& j0, int& j1);   // j1 exclu

struct Ligne { u16 t; u32 images, util; bool inconnue; };
struct Resume {   // favori : logiciel au plus long temps ; lance : le plus lancé (-1 : aucun)
	int ech, per, n, logiciels, favori, lance; bool inconnue;
	u32 images[31], util[31], totImages, totUtil;
	u32 cumUtil;
};
const Resume& resume(int ech, int per);
void lignes(int ech, int per, std::vector<Ligne>& l);
u32 minutes(u64 images);
