// Appuis au hasard, horloge et tailles contrôlées. Réglages par variables d'environnement.
#include <nds.h>
#include <stdio.h>
#include <unistd.h>
#include <new>
Perso perso; u16 faussevram[2][256 * 256]; u16 banqueB[65536], banqueD[65536], banqueE[32768], banqueF[8192], banqueG[8192], banqueH[16384], banqueI[8192];
static u32 g = 1, k0, k1, rep, vbl, maxi, cyc, trous; static touchPosition T; static int reste; static bool canal[16]; static volatile u32 somme;
static u32 h() { g ^= g << 13; g ^= g >> 17; g ^= g << 5; return g; }
static long env(const char* n, long d) { const char* s = getenv(n); return s ? atol(s) : d; }
extern "C" time_t faux_temps(time_t* t) { time_t r = env("HEURE", 1798660800) + vbl / 6 * env("VITE", 1); if (t) *t = r; return r; }
int app_main();
void swiWaitForVBlank() { cyc += 560190; if (++vbl >= maxi) { puts("FIN"); fflush(stdout); _exit(0); } if (trous && h() % 200 == 0) cyc += h() % 400000000; }
void scanKeys() {
	k1 = k0; if (reste-- > 0) { if (k0 & KEY_TOUCH) { if (h() % 3 == 0) { T.px = h() % 256; T.py = h() % 192; } else { T.px = (T.px + h() % 25 - 12) & 255; T.py = (T.py + h() % 25 - 12) % 192; } } rep = h() % 4 ? 0 : k0; return; }
	reste = h() % 4 ? h() % 4 : h() % 70; const u32 r = h() % 10; k0 = r < 4 ? 0 : r < 7 ? KEY_TOUCH : 1u << h() % 12; if (h() % 50 == 0) k0 |= h() & 8191; if (h() % 300 == 0) k0 |= KEY_LID;
	if (k0 & KEY_START && h() % 20) k0 &= ~KEY_START; T.px = h() % 256; T.py = h() % 192; rep = k0 & ~k1;
}
u32 keysDown() { return k0 & ~k1; } u32 keysHeld() { return k0; } u32 keysDownRepeat() { return rep; } void touchRead(touchPosition* t) { *t = T; }
void cpuStartTiming(int) { cyc = 0; } u32 cpuGetTiming() { return cyc; }
int soundPlaySample(const void* d, int, u32 n, u16, u8 v, u8 p, bool boucle, u16 pt) { if (v > 127 || p > 127) abort(); for (u32 i = 0; i < n + pt * 4u; i++) somme += ((const u8*)d)[i]; for (int c = 0; c < 16; c++) if (!canal[c]) { canal[c] = boucle || h() % 3 == 0; return c; } for (int c = 2; c < 16; c++) canal[c] = false; return -1; }
void soundKill(int c) { if (c < 0 || c > 15) abort(); canal[c] = false; } void soundSetVolume(int c, u8 v) { if (c < 0 || c > 15 || v > 127) abort(); }
bool fatInitDefaultFaux() { return env("CARTE", 1); }
int main() { g = env("GRAINE", 1) * 2654435761u | 1; maxi = env("IMAGES", 300); trous = env("TROUS", 0); for (u16& c : perso.name) c = h() % 3 ? 32 + h() % 95 : h(); perso.nameLen = h() % 5 ? h() % 11 : h(); perso.language = h() % 9 ? h() % 8 : h(); app_main(); }
