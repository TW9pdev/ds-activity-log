#!/bin/bash
# Usage : lancer.sh <projet> <dossier de travail neuf> [nombre images graine]   (compile, puis essaie des cartes abîmées)
set -e; W="$2"; mkdir -p "$W"; cp -r "$1/application" "$1/commun" "$1/outils/tests" "$W/"; M="$1/A_COPIER_SUR_LA_SD/_nds/journal_musiques.bin"; if [ -f "$M" ]; then cp "$M" "$W/"; else : > "$W/journal_musiques.bin"; fi; cd "$W"   # sans musique : fichier vide
[ -z "$ECRAN" ] || python3 tests/ecran.py application/source/main.cpp   # ECRAN=1 : contrôle aussi l'affichage rapide des Statistiques
python3 tests/binaires.py "$PWD/application/data" bin
F="-g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize=alignment -w -Itests -Ibin -Iapplication/source -Icommun -Dtime=faux_temps"
for f in application/source/*.cpp; do g++ -std=gnu++17 $F -DARM9 -Dmain=app_main -c $f & done
gcc $F -c commun/journal_core.c & g++ -std=gnu++17 -g -O1 -fsanitize=address,undefined -Itests -c tests/console.cpp & g++ -c bin/donnees_bin.S & wait
g++ -fsanitize=address,undefined *.o -o appli
# Essais précis du journal, de sa copie et du chronomètre
cp application/source/donnees.* commun/* tests/; (cd tests; G="${F//-I/-I../} -I."; gcc $G -c journal_core.c -o jc.o; g++ -std=gnu++17 -fpermissive $G journal.cpp donnees.cpp jc.o -o journal & g++ ${G/-Dtime=faux_temps/} chrono.cpp jc.o -o chrono & wait
export ASAN_OPTIONS=detect_leaks=0; mkdir -p a b c; (cd a; setarch x86_64 -R ../journal) & (cd c; setarch x86_64 -R ../journal 2) & (cd b; setarch x86_64 -R ../chrono 20000) & wait)
if [ -n "$3" ]; then python3 tests/abimer.py ./appli "$3" "$5" "$4" journal_musiques.bin; fi
