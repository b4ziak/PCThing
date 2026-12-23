#!/bin/bash
# Uruchamiac w WSL: narzedzia/test.sh <test_tft_espi|test_lovyangfx> <27|40> [buduj|wgraj] [rysowanie]
# Buduje w /tmp, wgrywa i zapisuje wynik do surowe/. Z "buduj" tylko kompiluje, z "wgraj" pomija kompilacje.
# "rysowanie" jako 4. argument: tylko testy rysowania, osobny plik wynikow.
set -eo pipefail
KAT=$(cd "$(dirname "$0")/.." && pwd); P=$1; M=$2; W=$P-$M${4:+-$4}; R=/tmp/testy-bibliotek/$W
F=esp32:esp32:esp32:PartitionScheme=huge_app
if [ "$3" != wgraj ]; then
mkdir -p "$R/szkic/$P"; cp "$KAT/$P"/* "$R/szkic/$P/"
sed -i "s/-DSPI_FREQUENCY=.*/-DSPI_FREQUENCY=${M}000000/" "$R/szkic/$P/build_opt.h"
[ "$4" = rysowanie ] && printf -- "\n-DTYLKO_RYSOWANIE=1\n" >> "$R/szkic/$P/build_opt.h"
arduino-cli compile -b $F --library "$KAT/wspolne" --build-path "$R/build" "$R/szkic/$P" 2>&1 | tee "$KAT/surowe/$W-kompilacja.txt"
fi
[ "$3" = buduj ] && exit 0
arduino-cli upload -b $F -p /dev/ttyUSB0 --input-dir "$R/build" "$R/szkic/$P" 2>&1 | tail -4
python3 "$KAT/narzedzia/zapis_portu.py" "$KAT/surowe/$W.txt" 480 KONIEC
