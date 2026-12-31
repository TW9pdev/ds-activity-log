// Journal d'activité DS - lecture/écriture des fichiers. GPL-3.0-or-later.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include "journal_core.h"

typedef char jcheck[(sizeof(JTitle) == 4096 && sizeof(JHead) == 16
	&& J_SLOT_OFF + J_SLOTS * 4 == J_RES_OFF && J_RES_OFF + (J_RES_WORDS + 1) * 4 == J_FILE_SIZE) ? 1 : -1];

uint32_t jSum(const void* p, int words) {
	const uint32_t* w = (const uint32_t*)p;
	uint32_t s = 0x4A4F5552;
	while (words--) s = ((s << 5) | (s >> 27)) + *w++;
	return s;
}

bool jEntryOk(uint32_t hour, uint32_t frames) {
	static const uint8_t jours[12] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
	uint32_t a = hour >> 20;
	const uint32_t m = hour >> 16 & 15, j = hour >> 8 & 255, h = hour & 255;
	if (a < 100) a += 2000; // l'horloge de la console donne l'année sur deux chiffres
	return a >= 2000 && a < 2100 && m >= 1 && m <= 12 && j >= 1 && j <= jours[m - 1]
	    && (m != 2 || j < 29 || a % 4 == 0) && h < 24 && frames <= J_HOUR_MAX;
}

int32_t jHours(uint32_t hour) {
	int a = hour >> 20;
	const int m = hour >> 16 & 15, j = hour >> 8 & 255;
	if (a < 100) a += 2000;
	if (m <= 2) a--;
	return (a * 365 + a / 4 - a / 100 + a / 400 + (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + j - 1 - 719468) * 24 + (int)(hour & 255);
}

int jRecWords(const uint32_t* r, int reste) {
	if (reste < 6 || r[0] != J_SES_MAGIC || r[4] > (uint32_t)(reste - 6) / 2) return 0;
	const int n = 6 + r[4] * 2;
	return r[n - 1] == jSum(r, n - 1) ? n : 0;
}

int jReadReserve(const char* path, uint32_t* r, int* perdues) {
	int n = 0;
	*perdues = 0;
	memset(r, 0, (J_RES_WORDS + 1) * 4);
	FILE* f = fopen(path, "rb");
	if (!f) return 0;
	if (fseek(f, J_RES_OFF, SEEK_SET) == 0 && fread(r, 4, J_RES_WORDS + 1, f) == J_RES_WORDS + 1) {
		for (int k; (k = jRecWords(r + n, J_RES_WORDS - n)); ) n += k;
		if ((r[J_RES_WORDS] & 0xFFFF0000) == J_LOST_MAGIC) *perdues = r[J_RES_WORDS] & 0xFFFF;
	}
	fclose(f);
	return n;
}

static bool writeReserve(const char* path, uint32_t* r, int n, int perdues) {
	memset(r + n, 0, (J_RES_WORDS - n) * 4);
	r[J_RES_WORDS] = perdues ? J_LOST_MAGIC | perdues : 0;
	FILE* f = fopen(path, "rb+");
	if (!f) return false;
	bool ok = fseek(f, J_RES_OFF, SEEK_SET) == 0 && fwrite(r, 4, J_RES_WORDS + 1, f) == J_RES_WORDS + 1;
	if (fclose(f) != 0) ok = false;
	return ok;
}

static bool append(const char* dir, const uint32_t* rec, int n) {
	char path[96];
	snprintf(path, sizeof(path), "%s/sessions.dat", dir);
	FILE* f = fopen(path, "ab");
	if (!f) return false;
	// Fichier coupé au milieu d'un mot : on le complète, sinon les parties suivantes seraient décalées
	bool ok = fseek(f, 0, SEEK_END) == 0;
	for (long q = ok ? ftell(f) : 0; ok && (q & 3); q++) ok = fputc(0, f) != EOF;
	ok = ok && fwrite(rec, 4, n, f) == (size_t)n;
	if (fclose(f) != 0) ok = false;
	return ok;
}

int jReadPending(const char* path, JHead* h, JEntry* out, int max) {
	FILE* f = fopen(path, "rb");
	if (!f) return -1;
	int n = -1;
	uint32_t* slots = (uint32_t*)malloc(J_SLOTS * 4);
	if (slots && fseek(f, J_HEAD_OFF, SEEK_SET) == 0 && fread(h, sizeof(JHead), 1, f) == 1
	 && h->magic == J_HEAD_MAGIC && fseek(f, J_SLOT_OFF, SEEK_SET) == 0
	 && fread(slots, 4, J_SLOTS, f) == J_SLOTS) {
		n = 0;
		// Une heure jouée se place entre le début de la partie et maintenant. Marges : une heure
		// avant, un jour après (horloge un peu reculée), 31 jours si l'horloge est revenue avant le début.
		const int32_t deb = h->start / 3600, act = (uint32_t)time(NULL) / 3600, fin = act >= deb ? act + 24 : deb + J_SLOTS;
		for (int i = 0; i < J_SLOTS && n < max; i++) {
			const uint32_t frames = slots[i] & J_FRAME_MASK, tag = slots[i] >> 18;
			if (!frames) continue;
			out[n].hour = ((tag >> 4) << 20) | ((tag & 15) << 16) | ((i / 24 + 1) << 8) | (i % 24);
			// Case abîmée : jamais de temps inventé
			if (!jEntryOk(out[n].hour, frames) || jHours(out[n].hour) < deb - 1 || jHours(out[n].hour) > fin) { h->flags |= J_FLAG_PARTIEL; continue; }
			out[n++].frames = frames;
		}
		// Ordre chronologique (une session peut passer d'un mois à l'autre)
		for (int i = 1; i < n; i++) {
			JEntry e = out[i]; int j = i - 1;
			for (; j >= 0 && out[j].hour > e.hour; j--) out[j + 1] = out[j];
			out[j + 1] = e;
		}
	}
	free(slots);
	fclose(f);
	return n;
}

// Lit la session en cours sous forme d'enregistrement ; renvoie sa taille en mots, 0 si aucune.
static int pendingRecord(const char* pendingPath, uint32_t* rec) {
	const int n = jReadPending(pendingPath, (JHead*)rec, (JEntry*)(rec + 5), J_SLOTS);
	if (n < 0) return 0;
	rec[0] = J_SES_MAGIC;
	rec[4] = n;
	rec[5 + n * 2] = jSum(rec, 5 + n * 2);
	return 6 + n * 2;
}

bool jConsolidate(const char* pendingPath, const char* dir) {
	// D'abord les parties en attente, de la plus ancienne à la plus récente. Chacune
	// quitte la réserve dès qu'elle est rangée : une coupure donne au pire deux
	// exemplaires qui se suivent, que l'application reconnaît.
	uint32_t res[J_RES_WORDS + 1];
	int perdues, n = jReadReserve(pendingPath, res, &perdues);
	while (n > 0) {
		const int k = jRecWords(res, n);
		if (!append(dir, res, k)) return false;
		n -= k;
		memmove(res, res + k, n * 4);
		if (!writeReserve(pendingPath, res, n, n ? perdues : 0)) return false;
	}
	uint32_t* rec = (uint32_t*)malloc(24 + J_SLOTS * 8);
	if (!rec) return false;
	n = pendingRecord(pendingPath, rec);
	const bool ok = n == 0 || append(dir, rec, n);
	free(rec);
	if (ok && n && perdues) writeReserve(pendingPath, res, 0, 0);   // la carte accepte de nouveau : l'alerte s'arrête
	// La zone n'est vidée que si la session est bien rangée. Une coupure entre
	// les deux donne un doublon exact, que l'application ignore.
	if (ok && n) {
		const uint32_t zero = 0;
		FILE* f = fopen(pendingPath, "rb+");
		if (f) { fseek(f, J_HEAD_OFF, SEEK_SET); fwrite(&zero, 4, 1, f); fclose(f); }
	}
	return ok;
}

// sessions.dat refuse l'écriture : la partie est gardée dans la réserve
static void keepPending(const char* pendingPath) {
	uint32_t* rec = (uint32_t*)malloc(24 + J_SLOTS * 8);
	if (!rec) return;
	const int k = pendingRecord(pendingPath, rec);
	if (k) {
		uint32_t res[J_RES_WORDS + 1];
		int perdues, n = jReadReserve(pendingPath, res, &perdues);
		if (n + k <= J_RES_WORDS) {
			memcpy(res + n, rec, k * 4);
			n += k;
		} else if (perdues < 0xFFFF) perdues++;
		writeReserve(pendingPath, res, n, perdues);
	}
	free(rec);
}

static uint16_t crc16(uint16_t c, const void* d, int n) {
	for (const uint8_t* p = (const uint8_t*)d; n--; ) {
		c ^= *p++;
		for (int k = 0; k < 8; k++) c = c & 1 ? c >> 1 ^ 0xA001 : c >> 1;
	}
	return c;
}

static void addTitle(const char* dir, const JHead* h, FILE* rom, uint32_t bannerOff, const char* romPath) {
	char path[96];
	snprintf(path, sizeof(path), "%s/titles.dat", dir);
	JTitle* t = (JTitle*)calloc(2, sizeof(JTitle));   // la fiche lue dans le jeu, puis celle de la carte
	if (!t) return;
	memcpy(t->tid, h->tid, 4);
	t->crc = h->crc;
	const char* base = strrchr(romPath, '/');
	strncpy(t->file, base ? base + 1 : romPath, sizeof(t->file) - 1);
	uint16_t v[2] = {0, 0};   // version et somme de contrôle de la bannière
	bool sure = false;
	if (bannerOff && fseek(rom, bannerOff, SEEK_SET) == 0 && fread(v, 2, 2, rom) == 2 && v[0]) {
		int langs = 6;
		if ((v[0] & 0xFF) >= 2) langs = 7;
		if ((v[0] & 0xFF) >= 3) langs = 8;
		fseek(rom, bannerOff + 0x20, SEEK_SET);
		fread(t->icon, 1, 512, rom);
		fread(t->pal, 2, 16, rom);
		fread(t->name, 256, langs, rom);
		sure = crc16(crc16(crc16(0xFFFF, t->icon, 512), t->pal, 32), t->name, 6 * 256) == v[1];
	}
	FILE* f = fopen(path, "rb");
	int count = 0;
	bool connu = false;
	if (f) {
		JHead c;
		// Une fiche coupée (console éteinte pendant l'écriture) ne compte pas : elle est réécrite
		fseek(f, 0, SEEK_END);
		const long total = ftell(f) / (long)sizeof(JTitle);
		while (count < total && count < J_TITLE_MAX && fseek(f, count * sizeof(JTitle), SEEK_SET) == 0 && fread(&c, 8, 1, f) == 1) {
			if (memcmp(&c, h->tid, 4) == 0 && ((uint16_t*)&c)[2] == h->crc) { connu = true; break; }
			count++;
		}
		// Fiche abîmée : refaite, mais seulement si la bannière du jeu est sûre
		if (connu && (!sure || fseek(f, count * sizeof(JTitle), SEEK_SET) != 0 || fread(t + 1, sizeof(JTitle), 1, f) != 1
		 || memcmp(t, t + 1, sizeof(JTitle)) == 0)) { fclose(f); free(t); return; }
		fclose(f);
	}
	if (count < J_TITLE_MAX) {
		f = fopen(path, "rb+");
		if (!f) f = fopen(path, "ab");   // "ab" : ne vide jamais un fichier existant
		if (f) { if (fseek(f, count * sizeof(JTitle), SEEK_SET) == 0) fwrite(t, sizeof(JTitle), 1, f); fclose(f); }
	}
	free(t);
}

void jLaunch(const char* pendingPath, const char* otherPending, const char* dir,
             const char* romPath, bool dsiWare, bool linker) {
	mkdir(dir, 0777);
	FILE* rom = fopen(romPath, "rb");
	if (!rom) return;
	JHead h = { J_HEAD_MAGIC, (uint32_t)time(NULL), {0}, 0, 0 };
	uint32_t bannerOff = 0;
	fseek(rom, 0x0C, SEEK_SET);  fread(h.tid, 1, 4, rom);
	fseek(rom, 0x68, SEEK_SET);  fread(&bannerOff, 4, 1, rom);
	fseek(rom, 0x15E, SEEK_SET); fread(&h.crc, 2, 1, rom);
	// Golden Sun : Obscure Aurore n'a pas de chronomètre en mode carte flash
	if (dsiWare || (linker && memcmp(h.tid, "BO5", 3) == 0)) h.flags = J_FLAG_QUITONLY;

	// Redémarrage logiciel du même jeu : la session continue, ce n'est pas
	// une nouvelle utilisation.
	uint32_t w[4] = {0xFFFFFFFF, 0, 0, 0};
	JHead cur = {0};
	FILE* f = fopen(pendingPath, "rb");
	if (f) {
		fread(w, 4, 4, f);
		fseek(f, J_HEAD_OFF, SEEK_SET);
		fread(&cur, sizeof(cur), 1, f);
		fclose(f);
	}
	const bool softReset = w[0] != 0xFFFFFFFF || w[2] == 0x44414F4C || w[3] != 0;
	if (!(softReset && cur.magic == J_HEAD_MAGIC && memcmp(cur.tid, h.tid, 4) == 0 && cur.crc == h.crc)) {
		if (!jConsolidate(pendingPath, dir)) keepPending(pendingPath);
		if (otherPending) jConsolidate(otherPending, dir);
		addTitle(dir, &h, rom, bannerOff, romPath);
		uint8_t* z = (uint8_t*)calloc(1, J_RES_OFF - J_HEAD_OFF);   // sans toucher à la réserve
		f = z ? fopen(pendingPath, "rb+") : NULL;
		if (f) {
			memcpy(z, &h, sizeof(h));
			fseek(f, J_HEAD_OFF, SEEK_SET);
			fwrite(z, 1, J_RES_OFF - J_HEAD_OFF, f);
			fclose(f);
		}
		free(z);
	}
	fclose(rom);
}
