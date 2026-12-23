#!/bin/bash
# WSL: pogoda.sh <katalog na obrazy>. Najpierw raz podglad.sh, bo tworzy lgfx.a.
P=$(cd "$(dirname "$0")/../.." && pwd); L=~/Arduino/libraries/LovyanGFX/src; B=/tmp/podglad-pc
g++ -O2 -std=c++17 -DLGFX_LINUX_FB -Wall -Wno-unused-function -Wno-stringop-truncation -Wno-format-truncation -I$L -I$P $P/narzedzia/podglad/pogoda.cpp $P/EkranZegara.cpp $P/Rysowanie.cpp $B/lgfx.a -lpthread -o $B/pogoda && $B/pogoda "$1"
