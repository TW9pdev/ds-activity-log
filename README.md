# DS Activity Log

A play-time journal for the Nintendo DS and DSi, in the style of the 3DS Activity Log: what you played, when, and for how long. It works with [TWiLight Menu++](https://github.com/DS-Homebrew/TWiLightMenu).

![Home screen, monthly play time, monthly number of launches, and the list of games](docs/screens-1.png)

![Software library, charts, weekly view and language window](docs/screens-2.png)

*Screens drawn by the app running on a PC test bench, with invented games.*

**Unofficial project, not affiliated with or endorsed by Nintendo.** The screens were redrawn; no Nintendo graphics, sounds or music are included.

# (The version with sound is in the release and in the code, but shh—Nintendo's spies are everywhere)

## How it works

The DS and DSi do not record play time, so the project has two parts:

```
TWiLight Menu++ ──► modified nds-bootstrap ──► SD card ──► Activity Log app
                    (runs the game and         (_nds/      (shows the graphs,
                     measures the time)         journal)    library and charts)
```

- `application/` is the app you open to see your play time.
- `outils/patch_nds_bootstrap.py` adds the stopwatch to [nds-bootstrap](https://github.com/DS-Homebrew/nds-bootstrap) 2.17.0. The changes can be read in [journal.patch](nds-bootstrap-journal/journal.patch).

## What it does

- Play time and number of launches by day, week, month and year, as a graph or a list.
- A library where you can rearrange your games, and five charts.
- 14 languages: English, French, German, Italian, Spanish, Japanese, Simplified Chinese, Korean, Polish, Portuguese, Russian, Swedish, Turkish and Dutch. The translations have not been reviewed by native speakers.
- No invented numbers: a time that is only partly known is shown with “≥”, and an unknown one with “?”.
- A backup of the journal on the card. Nothing is sent over the Internet.

## Limits

- Only DS games started by TWiLight Menu++ **with nds-bootstrap** are measured. Cartridges, GBA games and homebrew are not.
- For DSiWare, launches are counted but the time is incomplete.
- Time played before the installation cannot be recovered.
- Switching the console off with POWER can lose up to about a minute.
- Tried on one real DSi XL. DSiWare, real flashcards and long-term use have not been tested.

## Install

You need TWiLight Menu++ on the SD card, set to start games with nds-bootstrap (release version).

Download the zip from the [latest release](https://github.com/TW9pdev/ds-activity-log/releases/latest). It has no sound. This silent build has only been tried in an emulator; the version tried on a real DSi XL has the same code, plus sounds that cannot be shared.

1. **Copy your whole SD card to your PC**, saves included. The stopwatch replaces the program that starts your games.
2. Copy everything inside `COPY_TO_SD` to the root of the card, and accept to replace `_nds/nds-bootstrap-release.nds`.
3. Eject the card properly, then try it first with a game that does not matter: play for two minutes, save, quit, then check that the save is still there.

An update of TWiLight Menu++ may replace the modified nds-bootstrap. The app warns you when that happens. To remove the stopwatch, put the original `nds-bootstrap-release.nds` back.

The full guide is in French: [GUIDE.md](GUIDE.md).

## Build

You need Linux or WSL, Python 3, and devkitARM r65 with **libnds 1.8.3** and libfat 1.1.5. Other versions have not been tried.

The app (the second argument is a new work folder):

```bash
export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM
bash outils/compiler_application.sh "$PWD" /tmp/activity-log
# result: /tmp/activity-log/application/Journal_activite.nds
```

The stopwatch also needs the tools listed in the [nds-bootstrap instructions](https://github.com/DS-Homebrew/nds-bootstrap#compiling), `lzss` included. The script resets the nds-bootstrap folder, so use a fresh clone:

```bash
git clone --branch v2.17.0 https://github.com/DS-Homebrew/nds-bootstrap.git /tmp/nds-bootstrap
bash outils/compiler_nds_bootstrap.sh /tmp/nds-bootstrap "$PWD"
# result: /tmp/nds-bootstrap/retail/bin/nds-bootstrap-nightly.nds
# copy it to the card as _nds/nds-bootstrap-release.nds
```

**Sound:** without sound files, the app builds and runs silently. `outils/convertir_sons.py` converts sounds you have the right to use; it expects the file names listed at its top.

## Tests

The tests run on a PC with g++ and its memory-error detectors:

```bash
bash outils/tests/lancer.sh "$PWD" /tmp/test-1 300 1      # journal, stopwatch, damaged cards
bash outils/tests/messages.sh "$PWD" /tmp/test-2          # messages shown at startup
```

The history of the tests is in [ESSAIS.md](ESSAIS.md), in French. The code, its comments and the file names are in French too.

## License

[GPL-3.0](LICENSE), like nds-bootstrap, whose authors did the hard part. Fonts: M PLUS 1p, Noto Sans SC and Noto Sans KR, under the SIL Open Font License (texts next to the fonts).
