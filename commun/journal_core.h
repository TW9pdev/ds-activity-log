// Journal d'activité DS - format de fichiers partagé entre nds-bootstrap
// (qui mesure) et l'application (qui affiche). Licence : GPL-3.0-or-later.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif

// --- Session en cours : zone ajoutée à la fin de softResetParams.bin ---
// 0x000-0x04F : données d'origine de nds-bootstrap (inchangées)
// 0x200       : JHead
// 0x240       : 744 mots, un par heure du mois ((jour-1)*24+heure)
//               mot = ((annee<<4 | mois) << 18) | images_affichees
// 0xDE0       : réserve : parties que sessions.dat n'a pas pu recevoir (carte pleine),
//               au même format ; cette place existe déjà, elle ne demande rien à la carte
// 0xFFC       : J_LOST_MAGIC | nombre de parties perdues faute de place dans la réserve
#define J_FILE_SIZE   0x1000
#define J_HEAD_OFF    0x200
#define J_SLOT_OFF    0x240
#define J_SLOTS       (31*24)
#define J_RES_OFF     0xDE0
#define J_RES_WORDS   135
#define J_LOST_MAGIC  0x50450000
#define J_FRAME_MASK  0x3FFFF
#define J_HEAD_MAGIC  0x314E524A // 'JRN1'
#define J_SES_MAGIC   0x3153524A // 'JRS1'
#define J_FPS_X10000  598261     // 59,8261 images par seconde (DS)

#define J_FLAG_QUITONLY 1 // durée jamais sûre (DSiWare : écrite seulement en ouvrant le menu)
#define J_FLAG_PARTIEL  2 // des cases impossibles ont été refusées : durée réelle inconnue
#define J_HOUR_MAX 240000 // images : une heure (215 374) et une bonne marge

typedef struct { uint32_t magic, start; char tid[4]; uint16_t crc, flags; } JHead;

// sessions.dat : JHead(magic=J_SES_MAGIC), n, n*{hourKey, frames}, somme
typedef struct { uint32_t hour, frames; } JEntry; // hour = a<<20|m<<16|j<<8|h

// titles.dat : enregistrements de taille fixe
#define J_TITLE_MAX 1024
typedef struct {
	char tid[4]; uint16_t crc, flags;
	uint16_t name[8][128];   // titres de la bannière (ja,en,fr,de,it,es,zh,ko)
	uint8_t  icon[512]; uint16_t pal[16];
	char     file[128];      // nom de fichier de secours
	uint8_t  pad[4096 - 2728];
} JTitle; // 4096 octets

// Une heure de jeu plausible ? (date qui existe, pas plus d'une heure environ)
bool jEntryOk(uint32_t hour, uint32_t frames);
// Même heure, comptée depuis 1970.
int32_t jHours(uint32_t hour);
// Lit la réserve (J_RES_WORDS + 1 mots) ; renvoie le nombre de mots valides et les parties perdues.
int  jReadReserve(const char* path, uint32_t* r, int* perdues);
// Taille en mots de l'enregistrement valide placé en r, 0 sinon.
int  jRecWords(const uint32_t* r, int reste);
// Lit la session en cours ; renvoie le nombre d'entrées, -1 si aucune.
int  jReadPending(const char* path, JHead* h, JEntry* out, int max);
// Range la réserve puis la session en cours dans sessions.dat et vide la zone.
// Renvoie false si la session en cours n'a pas pu être rangée (elle est alors intacte).
bool jConsolidate(const char* pendingPath, const char* dir);
// Appelé par nds-bootstrap juste avant de lancer un jeu.
void jLaunch(const char* pendingPath, const char* otherPending, const char* dir,
             const char* romPath, bool dsiWare, bool linker);
uint32_t jSum(const void* p, int words);
#ifdef __cplusplus
}
#endif
