# WSL: podglad.sh <katalog na obrazy>. Potem: python arkusz.py <katalog>
set -e
P=/mnt/d/Projects/Arduino/Spotify-player/firmware/esp32_spotify_player; L=~/Arduino/libraries/LovyanGFX/src; B=/tmp/podglad-pc; mkdir -p $B
OPT="-O2 -std=c++17 -DLGFX_LINUX_FB -I$L -I$P"
if [ ! -f $B/lgfx.a ]; then
 for f in $(find $L/lgfx/v1 $L/lgfx/utility $L/lgfx/Fonts -name '*.c' -o -name '*.cpp' | grep -v /platforms/) $(find $L/lgfx/v1/platforms/framebuffer -name '*.cpp'); do
  o=$B/$(echo $f | md5sum | cut -c1-12).o; case $f in *.c) gcc -O2 -I$L -c $f -o $o;; *) g++ $OPT -w -c $f -o $o;; esac & while [ $(jobs -r | wc -l) -ge 6 ]; do wait -n; done; done; wait; ar rcs $B/lgfx.a $B/*.o; fi
g++ $OPT -Wall -Wno-unused-function $P/narzedzia/podglad/podglad.cpp $P/DisplayManager.cpp $P/WidokiOdtwarzania.cpp $P/SuwakGlosnosci.cpp $P/Glosnosc.cpp $P/TabelaUstawien.cpp $P/Rysowanie.cpp $P/FakeSpotify.cpp $P/EkranZegara.cpp $B/lgfx.a -lpthread -o $B/podglad
$B/podglad "$1"
