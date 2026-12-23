#!/bin/sh
# Szuka prywatnych danych. Uzycie: sprawdz.sh --cached | sprawdz.sh <commit>. Wypisuje tylko nazwy plikow, nigdy znalezionych wartosci.
cd "$(git rev-parse --show-toplevel)" || exit 1
zle=0
blad() { echo "STOP, prywatne dane ($1):" >&2; echo "$2" | sed 's/^/   /' >&2; zle=1; }

if [ "$1" = --cached ]; then nazwy=$(git -c core.quotepath=off ls-files); else nazwy=$(git -c core.quotepath=off ls-tree -r --name-only "$1"); fi || exit 1
n=$(echo "$nazwy" | grep -iE '(^|/)(Prywatne\.h|\.env(\..*)?|secrets\..*|token[^/]*\.(json|txt)|[^/]*(refresh|access)_token[^/]*|[^/]*\.(pem|key))$')
[ -n "$n" ] && blad "plik, ktory ma zostac na dysku" "$n"

szukaj() { git -c core.quotepath=off grep -I -l "$@"; }
# tokeny Spotify, GitHub i klucze prywatne
n=$(szukaj -E -e '(AQ|BQ)[A-Za-z0-9_-]{80,}' -e 'gh[pousr]_[A-Za-z0-9]{30,}' -e 'github_pat_[A-Za-z0-9_]{30,}' -e '-----BEGIN [A-Z ]*PRIVATE KEY' $1); [ $? -gt 1 ] && exit 1
[ -n "$n" ] && blad "token lub klucz" "$n"

# dokladne wartosci z prywatnych plikow na tym komputerze
wzory=$( { find . -path ./.git -prune -o -type f -iname '*refresh_token*' -exec cat {} + ; find . -path ./.git -prune -o -type f -name Prywatne.h -exec sed -n 's/^#define[^"]*"\(.*\)".*/\1/p' {} + ; } | tr -d '\r' | grep -E '.{16,}')
if [ -n "$wzory" ]; then
  n=$(printf '%s\n' "$wzory" | szukaj -F -f - $1); [ $? -gt 1 ] && exit 1
  [ -n "$n" ] && blad "wartosc z prywatnego pliku" "$n"
fi
exit $zle
