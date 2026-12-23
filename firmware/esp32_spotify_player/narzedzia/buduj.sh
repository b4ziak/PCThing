#!/bin/bash
# WSL: narzedzia/buduj.sh <buduj|wgraj> [test|serwer|proba]. Kompiluje w /tmp, z "wgraj" takze wgrywa na /dev/ttyUSB0.
# Bez drugiego slowa: prawdziwe Spotify. test: zmyslone dane. serwer: udawany serwer z komputera.
# proba: prawdziwe Spotify tylko do odczytu.
set -eo pipefail
K=$(cd "$(dirname "$0")/.." && pwd); N=esp32_spotify_player; R=/tmp/$N${2:+-$2}; D=; [ "$2" = test ] && D=-DZRODLO_TESTOWE=1; [ "$2" = serwer ] && D=-DTEST_SERWER=1; [ "$2" = proba ] && D=-DTEST_PROBA=1; F=esp32:esp32:esp32:PartitionScheme=huge_app
mkdir -p $R/szkic/$N; cp -u "$K"/*.ino "$K"/*.h "$K"/*.cpp $R/szkic/$N/
arduino-cli compile -b $F --warnings default --build-property "compiler.cpp.extra_flags=$D" --build-path $R/build $R/szkic/$N 2>&1 | grep -v "libraries/" | tail -25
[ "$1" = wgraj ] || exit 0
arduino-cli upload -b $F -p /dev/ttyUSB0 --input-dir $R/build $R/szkic/$N 2>&1 | tail -3
