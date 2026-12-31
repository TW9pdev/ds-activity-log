#!/usr/bin/env python3
"""Ajoute la mesure du temps de jeu à nds-bootstrap v2.17.0.
Usage : patch_nds_bootstrap.py <dossier nds-bootstrap> <dossier commun>"""
import sys, shutil, pathlib
nb, commun = map(pathlib.Path, sys.argv[1:3])
r = nb / "retail"

def sub(path, pairs):
    p = r / path
    s = p.read_bytes().decode("utf8")
    crlf = "\r\n" in s
    s = s.replace("\r\n", "\n")
    for old, new in pairs:
        assert s.count(old) == 1, (path, s.count(old), old[:70])
        s = s.replace(old, new)
    p.write_bytes((s.replace("\n", "\r\n") if crlf else s).encode("utf8"))

# 1. Chargeur ARM9 : début de session, titre, icône
shutil.copy(commun / "journal_core.c", r / "arm9/source/journal_core.c")
shutil.copy(commun / "journal_core.h", r / "arm9/include/journal_core.h")
sub("arm9/source/conf_sd.cpp", [
 ('#include "conf_sd.h"\n', '#include "conf_sd.h"\n#include "journal_core.h"\n'),
 ("	conf->donorFileOffset = 0;\n\n	if (romFSInited", """	// Journal d'activité
	if (getFileSize(srParamsFilePath.c_str()) < J_FILE_SIZE) {
		FILE* srParamsFile = fopen(srParamsFilePath.c_str(), "rb+");
		if (srParamsFile) {
			static const u8 zeros[J_FILE_SIZE - J_HEAD_OFF] = {0};
			fseek(srParamsFile, 0, SEEK_END);
			while (ftell(srParamsFile) < J_HEAD_OFF) fputc(0, srParamsFile);
			fseek(srParamsFile, J_HEAD_OFF, SEEK_SET);
			fwrite(zeros, 1, sizeof(zeros), srParamsFile);
			fclose(srParamsFile);
		}
	}
	jLaunch(srParamsFilePath.c_str(),
		(conf->sdFound && !conf->b4dsMode) ? (conf->gameOnFlashcard ? "sd:/_nds/nds-bootstrap/softResetParams.bin" : "fat:/_nds/nds-bootstrap/softResetParams.bin") : NULL,
		(conf->bootstrapOnFlashcard || conf->b4dsMode) ? "fat:/_nds/journal" : "sd:/_nds/journal",
		conf->ndsPath, conf->isDSiWare, conf->b4dsMode);

	conf->donorFileOffset = 0;

	if (romFSInited"""),
])

# 2. Mode DSi (cartes SD internes) : ARM7
sub("cardenginei/arm7/source/cardengine.c", [
 ("void returnToLoader(bool reboot) {\n", """// --- Journal d'activité : temps réellement passé en jeu ---
#include <nds/arm7/clock.h>
static u32 journalFrames = 0;

static void journalWrite(void) {
	// Ne pas couper un accès du jeu à l'horloge, ni une lecture SD en cours
	if (journalFrames == 0 || !driveInited || readOngoing || (*(vu8*)0x04000138 & BIT(2))) {
		return;
	}
	u8 t[8];
	rtcGetTimeAndDate(t);
	if (t[2] == 0 || t[2] > 31 || (t[4] & 0x3F) > 23) return;
	const u32 offset = 0x240 + ((t[2]-1)*24 + (t[4] & 0x3F))*4;
	const u32 tag = (t[0] << 4) | t[1];
	u32 entry = 0;
	const int oldIME = enterCriticalSection();
	fileRead((char*)&entry, &srParamsFile, offset, 4);
	if ((entry >> 18) != tag) entry = tag << 18;
	entry += journalFrames;
	if (fileWrite((char*)&entry, &srParamsFile, offset, 4)) journalFrames = 0;
	leaveCriticalSection(oldIME);
}

void returnToLoader(bool reboot) {
"""),
 # avant d'ouvrir le menu en jeu : tout est à jour si l'on quitte ensuite
 ("""		i2cWriteRegister(0x4A, 0x12, 0x00);
#endif
		inGameMenu();
""", """		i2cWriteRegister(0x4A, 0x12, 0x00);
#endif
		journalWrite();
		inGameMenu();
"""),
 ("""	if (0 == (REG_KEYINPUT & (KEY_L | KEY_R | KEY_DOWN | KEY_B))) {
		if (returnTimer == 60 * 2) {
""", """	journalFrames++;
	if ((journalFrames >= 3600 || returnTimer == 60 * 2) && saveTimer == 0) {
		if (tryLockMutex(&saveMutex)) {
			journalWrite();
			unlockMutex(&saveMutex);
		}
	}

	if (0 == (REG_KEYINPUT & (KEY_L | KEY_R | KEY_DOWN | KEY_B))) {
		if (returnTimer == 60 * 2) {
"""),
 ("""					REG_MASTER_VOLUME = 0;
					int oldIME = enterCriticalSection();
					forceGameReboot();
""", """					REG_MASTER_VOLUME = 0;
					journalWrite();
					int oldIME = enterCriticalSection();
					forceGameReboot();
"""),
 # déclarée plus haut pour journalWrite
 ("static bool readOngoing = false;\n//static bool sdReadOngoing", "//static bool sdReadOngoing"),
 ("static int saveMutex = 0;\n", "static int saveMutex = 0;\nstatic bool readOngoing = false;\n"),
])

# 3. DSiWare : le logiciel pilote lui-même la carte ; on n'écrit qu'en quittant
sub("cardenginei/arm7_dsiware/source/cardengine.c", [
 ("void loadInGameMenu(void) {\n", """// --- Journal d'activité ---
#include <nds/arm7/clock.h>
#define JOURNAL_HOURS 32
static u32 journalFrames = 0;
static struct { u16 slot, tag; u32 frames; } journalHour[JOURNAL_HOURS];
static int journalHours = 0;

static void journalSample(void) {
	if (journalFrames == 0 || (*(vu8*)0x04000138 & BIT(2))) return;
	u8 t[8];
	rtcGetTimeAndDate(t);
	if (t[2] == 0 || t[2] > 31 || (t[4] & 0x3F) > 23) return;
	const u16 slot = (t[2]-1)*24 + (t[4] & 0x3F);
	const u16 tag = (t[0] << 4) | t[1];
	if (journalHours == 0 || journalHour[journalHours-1].slot != slot) {
		if (journalHours == JOURNAL_HOURS) return;
		journalHour[journalHours].slot = slot;
		journalHour[journalHours].tag = tag;
		journalHour[journalHours++].frames = 0;
	}
	journalHour[journalHours-1].frames += journalFrames;
	journalFrames = 0;
}

static void journalWrite(void) {
	journalSample();
	for (int i = 0; i < journalHours; i++) {
		u32 entry = 0;
		const u32 offset = 0x240 + journalHour[i].slot*4;
		fileRead((char*)&entry, &srParamsFile, offset, 4);
		if ((entry >> 18) != journalHour[i].tag) entry = journalHour[i].tag << 18;
		entry += journalHour[i].frames;
		fileWrite((char*)&entry, &srParamsFile, offset, 4);
	}
	journalHours = 0;
}

void loadInGameMenu(void) {
	journalWrite();
"""),
 ("	if (language >= 0 && language <= 7 && languageTimer < 60*3) {\n", "	journalFrames++;\n	if (journalFrames >= 3600) journalSample();\n\n	if (language >= 0 && language <= 7 && languageTimer < 60*3) {\n"),
])

# 4. Mode linker (B4DS) : l'ARM7 compte, l'ARM9 écrit
sub("cardengine/arm7/source/clock.c", [
 ("""	command = READ_STATUS_REG1;
	rtcTransaction(&command, 1, &status, 1);

	if ( status & STATUS_24HRS ) {
		time[4] &= 0x3f;
	} else {

	}
""", "	time[4] &= 0x3f;\n"),
 ("	uint8 command, status;\n", "	uint8 command;\n"),
])
W = "while (REG_VCOUNT != 191) swiDelay(100);\n"
p = r / "cardengine/arm7/source/cardengine.c"
s = p.read_bytes().decode("utf8").replace("\r\n", "\n")
import re
frame = re.compile(r"while \(REG_VCOUNT != 191\) swiDelay\(100\);\n\s*while \(REG_VCOUNT == 191\) swiDelay\(100\);")
s = frame.sub("waitFrame();", s)
p.write_bytes(s.encode("utf8"))
p2 = r / "cardengine/arm7/source/inGameMenu.c"
s = p2.read_bytes().decode("utf8").replace("\r\n", "\n")
p2.write_bytes(frame.sub("waitFrame();", s).encode("utf8"))
sub("cardengine/arm7/source/inGameMenu.c", [("extern void rebootConsole(void);\n", "extern void rebootConsole(void);\nextern void waitFrame(void);\n")])
sub("cardengine/arm7/source/cardengine.c", [
 # compteurs <= 180 : un octet suffit
 ("static int swapTimer = 0;", "static u8 swapTimer = 0;"),
 ("static int languageTimer = 0;", "static u8 languageTimer = 0;"),
 ("static int volumeLevelTimer = 0;", "static u8 volumeLevelTimer = 0;"),
 ("static int wifiIrqTimer = 0;", "static u8 wifiIrqTimer = 0;"),
 ("static void waitForArm9(void) {\n", """// Regroupé pour gagner de la place
__attribute__((noinline)) void waitFrame(void) {
	while (REG_VCOUNT != 191) swiDelay(100);
	while (REG_VCOUNT == 191) swiDelay(100);
}

// --- Journal d'activité ---
extern void rtcGetTimeAndDate(uint8* time);
static u32 journalFrames = 0;
static u8 ipcBusy = 0; // évite d'écraser un message en attente vers l'ARM9

static void waitForArm9(void) {
	ipcBusy = 3;
"""),
 ("    if (IPC_GetSync() == 0x3) {\n", "    if (IPC_GetSync() == 0x3) {\n		ipcBusy = 3;\n"),
 ("	// Swap screens\n	if (mainScreen > 0 || screenIpc == 0x7) {\n", """	journalFrames++;
	if (ipcBusy) {
		ipcBusy--;
	} else if (journalFrames >= 900 && !((vu8*)(sharedAddr+7))[7] && !(*(vu8*)0x04000138 & BIT(2)) && !sharedAddr[3]) {
		journalFrames -= 900;
		rtcGetTimeAndDate((u8*)(sharedAddr+7));
		((vu8*)(sharedAddr+7))[7] = 1;
		screenIpc = 0x8;
	}

	// Swap screens
	if (mainScreen > 0 || screenIpc >= 0x7) {
"""),
])
sub("cardengine/arm9/source/cardengine.c", [
 # Le menu en jeu réutilise la zone d'échange : on écrit d'abord ce qui attend
 ("void inGameMenu(s32* exRegisters) {\n", "#ifndef GSDD\nstatic void journalWrite(void);\n#endif\n\nvoid inGameMenu(s32* exRegisters) {\n"),
 ("	if (!opened) {\n		opening = true;\n", "	#ifndef GSDD\n	journalWrite();\n	#endif\n\n	if (!opened) {\n		opening = true;\n"),
 ("//---------------------------------------------------------------------------------\nvoid myIrqHandlerIPC(void) {\n", """// --- Journal d'activité : ajoute un quart de minute à l'heure en cours ---
#ifndef GSDD
static void journalWrite(void) {
	vu8* t = (vu8*)(sharedAddr+7);
	if (t[7] != 1 || cardReadInProgress || !initialized) return;
	cardReadInProgress = true;
	const u16 exmemcnt = REG_EXMEMCNT;
	setDeviceOwner();
	const u32 offset = 0x240 + ((t[2]-1)*24 + t[4])*4;
	const u32 tag = (t[0] << 4) | t[1];
	u32 entry;
	fileRead((char*)&entry, &srParamsFile, offset, 4);
	if ((entry >> 18) != tag) entry = tag << 18;
	entry += 900;
	fileWrite((char*)&entry, &srParamsFile, offset, 4);
	REG_EXMEMCNT = exmemcnt;
	t[7] = 0;
	cardReadInProgress = false;
}
#endif

//---------------------------------------------------------------------------------
void myIrqHandlerIPC(void) {
"""),
 ("		case 0x9:\n			inGameMenu((s32*)0);\n", "		case 0x8:\n			journalWrite();\n			break;\n		case 0x9:\n			inGameMenu((s32*)0);\n"),
 ("""	#ifndef GSDD
	if (ce9->postCardReadCodeOffset) {
""", """	#ifndef GSDD
	journalWrite();
	if (ce9->postCardReadCodeOffset) {
"""),
 # le temps de jeu ne doit jamais s'écrire au milieu d'une sauvegarde
 ("	fileRead(memory, &savFile, (u32)flash, len);\n", "	cardReadInProgress = true;\n	fileRead(memory, &savFile, (u32)flash, len);\n	cardReadInProgress = false;\n"),
 ("	fileWrite(memory, &savFile, (u32)flash, len);\n", "	cardReadInProgress = true;\n	fileWrite(memory, &savFile, (u32)flash, len);\n	cardReadInProgress = false;\n"),
 ("	cardSave(src, dst, len, (src >= 0x01FF8000 && src < 0x03000000));\n", "	cardReadInProgress = true;\n	cardSave(src, dst, len, (src >= 0x01FF8000 && src < 0x03000000));\n	cardReadInProgress = false;\n"),
])
print("ok")
