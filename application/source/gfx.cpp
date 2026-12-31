// Journal d'activité DS - dessin logiciel. GPL-3.0-or-later.
#include "gfx.h"
#include <string.h>
#include <algorithm>
#include "p9_fnt.h"
#include "p10_fnt.h"
#include "p11_fnt.h"
#include "p12_fnt.h"
#include "p13_fnt.h"
#include "p15_fnt.h"
#include "p16_fnt.h"
#include "p19_fnt.h"

struct Glyphe { u16 code; s8 dx; u8 w, y, h; u8 av[2]; u8 off[4]; };
struct Police { u16 n; u8 h, asc; Glyphe g[1]; };
static_assert(sizeof(Glyphe) == 12, "glyphe");
const Police *p9 = (const Police*)p9_fnt, *p10 = (const Police*)p10_fnt, *p12 = (const Police*)p12_fnt,
             *p13 = (const Police*)p13_fnt, *p15 = (const Police*)p15_fnt, *p11 = (const Police*)p11_fnt, *p16 = (const Police*)p16_fnt, *p19 = (const Police*)p19_fnt;

static u16 tampon[2][256 * 192] __attribute__((aligned(32)));
static u16* D = tampon[0];
static int zx0, zy0, zx1 = 256, zy1 = 192;
static u16* vram[2];

void gfxInit() {
	videoSetMode(MODE_5_2D); videoSetModeSub(MODE_5_2D);
	vramSetBankA(VRAM_A_MAIN_BG); vramSetBankC(VRAM_C_SUB_BG);
	vram[0] = bgGetGfxPtr(bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0));
	vram[1] = bgGetGfxPtr(bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0));
	vramSetBankB(VRAM_B_LCD); vramSetBankD(VRAM_D_LCD); vramSetBankE(VRAM_E_LCD); vramSetBankF(VRAM_F_LCD); vramSetBankG(VRAM_G_LCD); vramSetBankH(VRAM_H_LCD); vramSetBankI(VRAM_I_LCD);
	lcdMainOnTop();
}
void presenter(int e, int y0, int y1) {
	const u32 o = y0 * 256, n = (y1 - y0) * 512;
	DC_FlushRange(tampon[e] + o, n); dmaCopyWords(3, tampon[e] + o, vram[e] + o, n);
}
u16* reserve(bool p, int i) {   // banques libres : B et D (2 panneaux chacune), E (1), F, G, H (2) et I pour les cases
	static_assert(GPL * GPH * 4 <= 128 << 10 && CASEL * CASEH * 2 <= 16 << 10, "banque");
	static u16* const P[NPAN] = { VRAM_B, VRAM_B + GPL * GPH, VRAM_D, VRAM_D + GPL * GPH, VRAM_E }, *const C[NCASE] = { VRAM_F, VRAM_G, VRAM_H, VRAM_H + 8192, VRAM_I };
	return p ? P[i] : C[i];
}
void nettoyer(int y0, int y1) { DC_FlushRange(D + y0 * 256, (y1 - y0) * 512); }
void garder(u16* r, int x, int y, int w, int h) { nettoyer(y, y + h); for (int j = 0; j < h; j++) dmaCopyHalfWords(3, D + (y + j) * 256 + x, r + j * w, w * 2); }
void reposer(const u16* r, int x, int y, int w, int h) {
	const int a = x < zx0 ? zx0 : x, b = x + w > zx1 ? zx1 : x + w; if (a >= b) return;
	for (int j = 0; j < h; j++) dmaCopyHalfWords(3, r + j * w + a - x, D + (y + j) * 256 + a, (b - a) * 2);
}
void assombrir(int x, int y, int w, int h, u16 c) {
	const u32 k = ((c >> 1 & 0x3DEF) * 0x10001u) | 0x80008000;
	for (int j = 0; j < h; j++) { u32* p = (u32*)(D + (y + j) * 256 + x); for (int i = 0; i < w; i += 2, p++) *p = ((*p >> 1) & 0x3DEF3DEF) + k; }
}
void cible(int e) { D = tampon[e]; zoneEntiere(); }
void zoneEntiere() { zx0 = zy0 = 0; zx1 = 256; zy1 = 192; }
void zone(int a, int b, int c, int d) { zx0 = a < 0 ? 0 : a; zy0 = b < 0 ? 0 : b; zx1 = c > 256 ? 256 : c; zy1 = d > 192 ? 192 : d; }
void fond(const void* im) { if (zx1 - zx0 == 256) memcpy(D + zy0 * 256, (const u16*)im + zy0 * 256, (zy1 - zy0) * 512); else for (int y = zy0; y < zy1; y++) memcpy(D + y * 256 + zx0, (const u16*)im + y * 256 + zx0, (zx1 - zx0) * 2); }

static inline u16 mel(u16 d, u16 s, int a) {
	u32 x = (d | d << 16) & 0x03E07C1F, y = (s | s << 16) & 0x03E07C1F;
	x = (x + (((y - x) * a) >> 5)) & 0x03E07C1F;
	return 0x8000 | x | x >> 16;
}
static inline void px(int x, int y, u16 c, int a) {
	if (a <= 0 || x < zx0 || x >= zx1 || y < zy0 || y >= zy1) return;
	u16* p = D + y * 256 + x; *p = a >= 32 ? c : mel(*p, c, a);
}
void voile(int x, int y, int w, int h, u16 c, const u8* a, u16 papier) {   // le papier, presque partout, est calculé une fois par colonne
	u16 t[256] __attribute__((aligned(4))); for (int i = 0; i < w; i++) t[i] = mel(papier, c, a[i]); const u32 pp = papier * 0x10001u;
	for (int j = 0; j < h; j++) { u16* p = D + (y + j) * 256 + x; for (int i = 0; i < w; i += 2, p += 2) if (*(u32*)p == pp) *(u32*)p = *(u32*)(t + i); else { p[0] = mel(p[0], c, a[i]); p[1] = mel(p[1], c, a[i + 1]); } }
}
void rect(int x, int y, int w, int h, u16 c, int a) {
	int x1 = x + w, y1 = y + h;
	if (x < zx0) x = zx0; if (y < zy0) y = zy0; if (x1 > zx1) x1 = zx1; if (y1 > zy1) y1 = zy1;
	if (x >= x1 || a <= 0) return;
	if (a >= 32) { const u32 cc = c * 0x10001u; for (; y < y1; y++) {   // plein : deux pixels à la fois
		u16 *p = D + y * 256 + x, *f = D + y * 256 + x1; if ((uintptr_t)p & 2) *p++ = c;
		for (; f - p >= 8; p += 8) { u32* q = (u32*)p; q[0] = cc; q[1] = cc; q[2] = cc; q[3] = cc; }
		for (; f - p >= 2; p += 2) *(u32*)p = cc; if (p < f) *p = c;
	} return; }
	for (; y < y1; y++) { u16* p = D + y * 256 + x; for (int k = x; k < x1; k++, p++) *p = mel(*p, c, a); }
}
// Couverture (0-16) d'un pixel de coin de rayon r, (i,j) mesurés depuis le coin
static int coin(int i, int j, int r) {
	if (i >= r || j >= r) return 16;
	int n = 0;
	for (int a = 0; a < 4; a++) for (int b = 0; b < 4; b++) {
		int dx = 8 * (r - i) - 2 * a - 1, dy = 8 * (r - j) - 2 * b - 1;
		n += dx * dx + dy * dy <= 64 * r * r;
	}
	return n;
}
void rond(int x, int y, int w, int h, int r, u16 c, int a) {
	rect(x, y + r, w, h - 2 * r, c, a);
	rect(x + r, y, w - 2 * r, r, c, a); rect(x + r, y + h - r, w - 2 * r, r, c, a);
	for (int j = 0; j < r; j++) for (int i = 0; i < r; i++) {
		int k = coin(i, j, r) * a >> 4;
		px(x + i, y + j, c, k); px(x + w - 1 - i, y + j, c, k); px(x + i, y + h - 1 - j, c, k); px(x + w - 1 - i, y + h - 1 - j, c, k);
	}
}
void cadre(int x, int y, int w, int h, int r, int ep, u16 c) {
	rect(x + r, y, w - 2 * r, ep, c); rect(x + r, y + h - ep, w - 2 * r, ep, c);
	rect(x, y + r, ep, h - 2 * r, c); rect(x + w - ep, y + r, ep, h - 2 * r, c);
	for (int j = 0; j < r; j++) for (int i = 0; i < r; i++) {
		int k = coin(i, j, r); if (i >= ep && j >= ep) k -= coin(i - ep, j - ep, r - ep);
		k *= 2; px(x + i, y + j, c, k); px(x + w - 1 - i, y + j, c, k); px(x + i, y + h - 1 - j, c, k); px(x + w - 1 - i, y + h - 1 - j, c, k);
	}
}
void carte(int x, int y, int w, int h, int r) {
	const u16 o = C8(70, 95, 100);
	rond(x - 1, y, w + 2, h + 3, r + 1, o, 4); rond(x, y + 1, w, h + 1, r, o, 6);
	rond(x, y, w, h, r, C8(255, 255, 255));
}
void bandeau(int x, int y, int w, int h, u16 c) {
	for (int k = 0; k < w; k++) { int m = k < w - 1 - k ? k : w - 1 - k; rect(x + k, y, 1, h, c, m * 9 * 32 / w); }
}
void triangle(int cx, int y, int demi, bool bas, u16 c) {
	for (int j = 0; j < demi; j++) { int d = bas ? demi - 1 - j : j; rect(cx - d, y + j, 2 * d + 1, 1, c); }
}
void sprite(const void* s, int x, int y, bool miroir, int a, int wmax) {
	const u16* q = (const u16*)s; const int w = q[0], h = q[1]; const u16* c = q + 2; const u8* al = (const u8*)(c + w * h);
	if (y < zy0) { const int s = std::min(zy0 - y, h); c += s * w; al += s * w; }
	for (int j = std::max(0, zy0 - y); j < h && y + j < zy1; j++) for (int i = 0; i < w; i++, c++, al++)
		if (*al && i < wmax) px(miroir ? x + (wmax < w ? wmax : w) - 1 - i : x + i, y + j, *c | 0x8000, *al * a >> 5);
}

static u32 lire(const char*& t) { // UTF-8
	u32 c = (u8)*t++;
	if (c < 0x80) return c;
	int n = c >= 0xE0 ? 2 : 1; c &= c >= 0xE0 ? 15 : 31;
	while (n-- && (*t & 0xC0) == 0x80) c = c << 6 | (*t++ & 63);
	return c;
}
static const Glyphe* chercher(const Police* p, u32 c) {
	int a = 0, b = p->n - 1;
	while (a <= b) { int m = (a + b) / 2; if (p->g[m].code == c) return &p->g[m]; if (p->g[m].code < c) a = m + 1; else b = m - 1; }
	return NULL;
}
static const Glyphe* glyphe(const Police*& p, u32 c) {
	const Glyphe* g = chercher(p, c);
	if (!g && p != p10) { g = chercher(p10, c); if (g) p = p10; }
	return g ? g : chercher(p, 0x25A1);
}
static inline int av(const Glyphe* g) { return g->av[0] | g->av[1] << 8; }
static int larg16(const Police* p, const char* t) {
	int w = 0; while (*t) { const Police* q = p; w += av(glyphe(q, lire(t))); } return w;
}
int largeur(const Police* p, const char* t) { return (larg16(p, t) + 8) >> 4; }
static void poser(const Police* p, const Glyphe* g, int x, int y, u16 c, int a) {
	const u8* d = (const u8*)&p->g[p->n] + (g->off[0] | g->off[1] << 8 | g->off[2] << 16);
	x += g->dx; y += g->y - p->asc;
	for (int j = 0; j < g->h; j++, d += (g->w + 1) >> 1) for (int i = 0; i < g->w; i++) {
		int v = (d[i >> 1] >> (i & 1) * 4) & 15; if (v) px(x + i, y + j, c, (v * 34 >> 4) * a >> 5);
	}
}
void texte(const Police* p, int x, int y, const char* t, u16 c, int al, int maxw, int a) {
	if (y - 20 >= zy1 || y + 8 < zy0) return;   // hors de la zone
	int w = larg16(p, t), lim = 1 << 30;
	if (w > maxw * 16) { const Police* q = p; lim = maxw * 16 - av(glyphe(q, 0x2026)); w = maxw * 16; }
	int X = x * 16 - (al == CENTRE ? w / 2 : al == DROITE ? w : 0), x0 = X;
	while (*t) {
		const Police* q = p; const Glyphe* g = glyphe(q, lire(t));
		if (X - x0 + av(g) > lim) { q = p; g = glyphe(q, 0x2026); poser(q, g, (X + 8) >> 4, y, c, a); return; }
		poser(q, g, (X + 8) >> 4, y, c, a); X += av(g);
	}
}

const Police* ajuste(const Police* p, const char* t, int w) {
	const Police* const s[] = { p, p15, p13, p12, p10, p9 }; for (const Police* q : s) if (q->asc <= p->asc && largeur(q, t) <= w) return q;
	return p9;
}
void texteA(const Police* p, int x, int y, const char* t, u16 c, int al, int w) { texte(ajuste(p, t, w), x, y, t, c, al, w); }
bool affichable(const char* t) { while (*t) { const u32 c = lire(t); if (c >= 32 && !chercher(p10, c)) return false; } return true; }
static bool asie(u32 c) { return c >= 0x2E80 && !(c >= 0xAC00 && c <= 0xD7A3); }   // coupure possible entre deux caractères (le coréen se coupe aux espaces)
static bool jamaisDebut(u32 c) {   // signes qui restent avec ce qui précède
	static const u16 s[] = { ':', ';', '?', '!', '%', ')', '.', ',', 0x3001, 0x3002, 0xFF0C, 0xFF1A, 0xFF1F, 0xFF01, 0xFF09, 0x300D, 0x30FC, 0x2026, 0x3083, 0x3085, 0x3087, 0x3063, 0x30C3, 0x30E3, 0x30E5, 0x30E7, 0x30A1, 0x30A3, 0x30A7, 0x30A9 };
	for (u16 x : s) if (x == c) return true; return false;
}
static const char* ligneFin(const Police* p, const char* t, int w, const char*& suite) {   // fin d'une ligne de largeur w, et début de la suivante
	const char *a = t, *coupe = NULL; int x = 0; u32 avant = 0; suite = NULL;
	while (*a && *a != '\n') {
		const char* b = a; const u32 c = lire(b); const Police* q = p; const int v = av(glyphe(q, c)); const char* d = b;
		if (avant && !jamaisDebut(c) && (asie(c) || asie(avant)) && c != ' ' && avant != '(') coupe = suite = a;
		if (c == ' ' && *d && !jamaisDebut(lire(d))) { coupe = a; suite = b; }
		if (x + v > w * 16 && c != ' ') { if (coupe) return coupe; if (a == t) a = b; return suite = a; }
		x += v; avant = c; a = b;
	}
	suite = *a ? a + 1 : a; return a;
}
static int compter(const Police* p, const char* t, int w) { int n = 0; const char* s; do { n++; t = ligneFin(p, t, w, s); if (!*t || *t == '\n') return n; t = s; } while (1); }
int couper(const Police* p, const char* t, int w, char* o, int taille, const char** l, int max) {
	int n = 0; char* const fin = o + taille - 1;
	while (*t && n < max && o < fin) {   // un paragraphe : lignes de longueurs proches, sans mot seul à la fin
		int e = w; const int k = compter(p, t, w); while (k > 1 && e > w / 2 && compter(p, t, e - 6) == k) e -= 6;
		for (bool suivant = false; !suivant && *t && n < max && o < fin;) {
			const char *s, *c = ligneFin(p, t, e, s); suivant = !*c || *c == '\n';
			const int m = std::min<int>(c - t, fin - o); memcpy(o, t, m); l[n++] = o; o += m; *o++ = 0; t = s;
		}
	}
	return n;
}

static inline int indice(const u8* t, int x, int y) {
	return (t[((y >> 3) * 4 + (x >> 3)) * 32 + (y & 7) * 4 + ((x & 7) >> 1)] >> (x & 1) * 4) & 15;
}
void icone32(const u8* t, const u16* pal, int x, int y) {
	if (y >= zy1 || y + 32 <= zy0) return;
	for (int j = 0; j < 32; j++) for (int i = 0; i < 32; i++) { int k = indice(t, i, j); if (k) px(x + i, y + j, pal[k] | 0x8000, 32); }
}
void icone16(const u8* t, const u16* pal, int x, int y) {
	if (y >= zy1 || y + 32 <= zy0) return;
	for (int j = 0; j < 16; j++) for (int i = 0; i < 16; i++) {
		int r = 0, g = 0, b = 0, n = 0;
		for (int k = 0; k < 4; k++) { int v = indice(t, i * 2 + (k & 1), j * 2 + (k >> 1)); if (v) { u16 c = pal[v]; r += c & 31; g += c >> 5 & 31; b += c >> 10 & 31; n++; } }
		if (n) px(x + i, y + j, 0x8000 | (b / n) << 10 | (g / n) << 5 | (r / n), n * 8);
	}
}
void iconePhoto(const u8* t, const u16* pal, int cx, int cy, int ech, int co, int si) {
	const int R = (24 * ech >> 8) + 1; co = co * 256 / ech; si = si * 256 / ech;   // une seule division
	for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
		int r = 0, g = 0, b = 0, n = 0;
		for (int k = 0; k < 4; k++) {
			int dx = i * 4 + (k & 1) * 2 - 1, dy = j * 4 + (k >> 1) * 2 - 1;   // quarts de pixel
			int u = ((dx * co + dy * si) >> 14) + 16, v = ((dy * co - dx * si) >> 14) + 16;
			if (u < 0 || v < 0 || u > 31 || v > 31) continue;
			int q = indice(t, u, v); if (!q) continue;
			u16 c = pal[q]; r += c & 31; g += c >> 5 & 31; b += c >> 10 & 31; n++;
		}
		if (n) px(cx + i, cy + j, 0x8000 | (b / n) << 10 | (g / n) << 5 | (r / n), n * 8);
	}
}
