#!/bin/bash
# Compile l'application. Usage : compiler_application.sh <projet> <dossier de travail>
set -e
mkdir -p "$2"; cp -r "$1/application" "$1/commun" "$2/"; cd "$2/application"; make clean; make -j8
python3 "$1/outils/titre.py" Journal_activite.nds
