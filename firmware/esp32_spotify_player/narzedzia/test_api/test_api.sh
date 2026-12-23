#!/bin/bash
# WSL: test_api.sh <katalog z 300.jpg i 64.jpg>. Najpierw raz podglad.sh, bo tworzy lgfx.a. Testy ida rownolegle, kazdy z wlasnym serwerem.
P=$(cd "$(dirname "$0")/../.." && pwd); L=~/Arduino/libraries/LovyanGFX/src; B=/tmp/test-api; mkdir -p $B; O="-O2 -std=c++17 -DLGFX_LINUX_FB -I$L -I$P"
for f in SpotifyWorker Glosnosc SpotifyClient AuthManager HttpKlient JsonStrumien OkladkaJpg Rysowanie narzedzia/test_api/test_api; do g++ $O -Wall -Wno-stringop-truncation -Wno-format-truncation -Wno-mismatched-new-delete -c $P/$f.cpp -o $B/$(basename $f).o & done; wait
g++ $B/*.o /tmp/podglad-pc/lgfx.a -lpthread -o $B/test_api || exit 1
for t in podstawy listy rodzaje limit seria cisza 5xx logowanie odmowy glosnosc wifi pogoda okladki; do timeout 110 $B/test_api $t "$1" > $B/$t.txt 2>&1 & done; wait
grep -h "sprawdzen" $B/*.txt; grep "ZLE " $B/*.txt; for t in podstawy listy rodzaje limit seria cisza 5xx logowanie odmowy glosnosc wifi pogoda okladki; do grep -q sprawdzen $B/$t.txt || { echo "PRZERWANY $t"; tail -3 $B/$t.txt; }; done
