// Journal d'activité DS - dessin logiciel 16 bits avec lissage. GPL-3.0-or-later.
#pragma once
#include <nds.h>
#define C8(r,g,b) ((u16)(0x8000|((b)>>3)<<10|((g)>>3)<<5|((r)>>3)))
enum { GAUCHE, CENTRE, DROITE };
struct Police;
extern const Police *p9, *p10, *p11, *p12, *p13, *p15, *p16, *p19;   // p11, p16 et p19 : quelques titres seulement
void gfxInit();
void cible(int ecran);                       // 0 = haut, 1 = bas
void zone(int x0, int y0, int x1, int y1);   // découpe ; zone() entière avec fond()
void zoneEntiere();
void fond(const void* image);
void rect(int x, int y, int w, int h, u16 c, int a = 32);
void rond(int x, int y, int w, int h, int r, u16 c, int a = 32);
void cadre(int x, int y, int w, int h, int r, int ep, u16 c);
void carte(int x, int y, int w, int h, int r);
void bandeau(int x, int y, int w, int h, u16 c);
void triangle(int cx, int y, int demi, bool bas, u16 c);
void sprite(const void* spr, int x, int y, bool miroir = false, int a = 32, int wmax = 999);
int  largeur(const Police* p, const char* t);
void texte(const Police* p, int x, int y, const char* t, u16 c, int al = GAUCHE, int maxw = 999, int a = 32);
const Police* ajuste(const Police* p, const char* t, int w);   // la plus grande police, à partir de p, où t tient dans w
void texteA(const Police* p, int x, int y, const char* t, u16 c, int al, int w);   // texte ajusté à la largeur w
bool affichable(const char* t);              // tous les caractères existent
int  couper(const Police* p, const char* t, int w, char* o, int taille, const char** l, int max);   // retours à la ligne ; renvoie le nombre de lignes
void icone32(const u8* tuiles, const u16* pal, int x, int y);
void icone16(const u8* tuiles, const u16* pal, int x, int y);
void iconePhoto(const u8* tuiles, const u16* pal, int cx, int cy, int echelle256, int cos4096, int sin4096);
void presenter(int ecran, int y0 = 0, int y1 = 192);   // envoie ces lignes à l'écran
// Images gardées en mémoire vidéo : dessinées une fois, puis simplement déplacées
enum { GPL = 208, GPH = 138, CASEL = 104, CASEH = 72, NPAN = 5, NCASE = 5 };
u16* reserve(bool panneau, int i);
void garder(u16* r, int x, int y, int w, int h);        // de l'écran en cours vers la réserve
void nettoyer(int y0, int y1);                          // à appeler avant une série de reposer()
void reposer(const u16* r, int x, int y, int w, int h);
void assombrir(int x, int y, int w, int h, u16 c);      // moitié c ; x et w pairs
void voile(int x, int y, int w, int h, u16 c, const u8* a, u16 papier);   // a : force par colonne ; x et w pairs
