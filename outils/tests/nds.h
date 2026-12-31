// Fausse console pour faire tourner l'application sur PC sous détecteur d'erreurs mémoire.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;
enum { KEY_A = 1, KEY_B = 2, KEY_SELECT = 4, KEY_START = 8, KEY_RIGHT = 16, KEY_LEFT = 32, KEY_UP = 64, KEY_DOWN = 128, KEY_R = 256, KEY_L = 512, KEY_X = 1024, KEY_Y = 2048, KEY_TOUCH = 4096, KEY_LID = 8192 };
struct touchPosition { u16 rawx, rawy, px, py, z1, z2; };
struct Perso { u16 name[10], nameLen; u8 language; }; extern Perso perso;
#define PersonalData (&perso)
enum { MODE_5_2D, VRAM_A_MAIN_BG, VRAM_C_SUB_BG, BgType_Bmp16, BgSize_B16_256x256, SoundFormat_16Bit, SoundFormat_ADPCM };
extern u16 faussevram[2][256 * 256];
inline void videoSetMode(int) {} inline void videoSetModeSub(int) {} inline void vramSetBankA(int) {} inline void vramSetBankC(int) {}
enum { VRAM_B_LCD, VRAM_D_LCD, VRAM_E_LCD, VRAM_F_LCD, VRAM_G_LCD, VRAM_H_LCD, VRAM_I_LCD };
extern u16 banqueB[65536], banqueD[65536], banqueE[32768], banqueF[8192], banqueG[8192], banqueH[16384], banqueI[8192];
#define VRAM_B banqueB
#define VRAM_D banqueD
#define VRAM_E banqueE
#define VRAM_F banqueF
#define VRAM_G banqueG
#define VRAM_H banqueH
#define VRAM_I banqueI
inline void vramSetBankB(int) {} inline void vramSetBankD(int) {} inline void vramSetBankE(int) {} inline void vramSetBankF(int) {} inline void vramSetBankG(int) {} inline void vramSetBankH(int) {} inline void vramSetBankI(int) {}
 inline void lcdMainOnTop() {}
inline int bgInit(int, int, int, int, int) { return 0; } inline int bgInitSub(int, int, int, int, int) { return 1; } inline u16* bgGetGfxPtr(int i) { return faussevram[i]; }
inline void DC_FlushRange(const void*, u32) {} inline void dmaCopyWords(int, const void* s, void* d, u32 n) { if ((n | (uintptr_t)s | (uintptr_t)d) & 3) abort(); memcpy(d, s, n); } inline void dmaCopyHalfWords(int, const void* s, void* d, u32 n) { if (n & 1 || ((uintptr_t)s | (uintptr_t)d) & 1) abort(); memcpy(d, s, n); } inline void setBrightness(int, int) {}
void swiWaitForVBlank(); void scanKeys(); u32 keysDown(); u32 keysHeld(); u32 keysDownRepeat(); void touchRead(touchPosition*); inline void keysSetRepeat(int, int) {}
void cpuStartTiming(int); u32 cpuGetTiming(); inline void soundEnable() {}
int soundPlaySample(const void*, int, u32, u16, u8, u8, bool, u16); void soundKill(int); void soundSetVolume(int, u8); bool fatInitDefaultFaux();
