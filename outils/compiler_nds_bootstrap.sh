#!/bin/bash
# Compile la version modifiée. Usage : compiler_nds_bootstrap.sh <source v2.17.0> <projet>
set -e
cd "$1"; git checkout -q -- . ; git clean -fdq retail/arm9/source retail/arm9/include
python3 "$2/outils/patch_nds_bootstrap.py" "$1" "$2/commun"
make -j10 -C retail nightly > /tmp/nb.log 2>&1 || make -j1 -C retail nightly > /tmp/nb.log 2>&1 || { grep -nE "error|overflow|undefined" /tmp/nb.log | head -30; exit 1; }
# Marque lue par l'application pour verifier que le chronometre est installe
printf JRNL | dd of=retail/bin/nds-bootstrap-nightly.nds bs=1 seek=368 conv=notrunc status=none
ls -l retail/bin
