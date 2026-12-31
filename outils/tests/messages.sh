#!/bin/bash
# Usage : messages.sh <projet> <dossier de travail neuf>   (messages de l'ouverture, prénoms, rangement non gardé)
P="$1"; W="$2"; mkdir -p "$W"; cp -r "$P/application" "$P/commun" "$P/outils/tests" "$W/"; cd "$W"
python3 tests/messages.py application/source/main.cpp; python3 tests/binaires.py $PWD/application/data bin
F="-g -O1 -fsanitize=address,undefined -fno-sanitize=alignment -w -Itests -Ibin -Iapplication/source -Icommun -Dtime=faux_temps"
for f in application/source/*.cpp; do g++ -std=gnu++17 $F -DARM9 -Dmain=app_main -c $f & done; gcc $F -c commun/journal_core.c & g++ -std=gnu++17 -g -O1 -fsanitize=address,undefined -Itests -c tests/console.cpp & g++ -c bin/donnees_bin.S & wait
g++ -fsanitize=address,undefined *.o -o appli || exit 1
mkdir -p "c/sd:/_nds/journal"; cd c; ASAN_OPTIONS=detect_leaks=0 GRAINE=3 IMAGES=99999 HEURE=1798732800 setarch x86_64 -R ../appli 2>&1 | tail -20
