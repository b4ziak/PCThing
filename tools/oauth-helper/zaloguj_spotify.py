"""Jednorazowe logowanie do Spotify dla ESP32 (OAuth 2.0 PKCE, bez Client Secret).

Uruchom:  python zaloguj_spotify.py
Client ID bierze z firmware/esp32_spotify_player/Prywatne.h albo o niego pyta.
Skrypt otworzy przegladarke, zapisze refresh token do pliku refresh_token.txt
obok siebie i sprawdzi (tylko odczytem), czy dzialaja potrzebne czesci API.
Nie uruchamia, nie zatrzymuje i nie polubia zadnej muzyki.
"""
import base64
import hashlib
import http.server
import json
import pathlib
import re
import secrets
import sys
import traceback
import urllib.error
import urllib.parse
import urllib.request
import webbrowser

PRYWATNE = pathlib.Path(__file__).resolve().parents[2] / "firmware/esp32_spotify_player/Prywatne.h"
REDIRECT_URI = "http://127.0.0.1:8888/callback"
SCOPES = " ".join([
    "user-read-playback-state",
    "user-modify-playback-state",
    "user-read-currently-playing",
    "user-read-recently-played",
    "user-library-read",
    "user-library-modify",
])
AUTH_URL = "https://accounts.spotify.com/authorize"
TOKEN_URL = "https://accounts.spotify.com/api/token"
API = "https://api.spotify.com/v1"
PLIK = pathlib.Path(__file__).resolve().parent / "refresh_token.txt"


def zapytanie(url, token=None, dane=None):
    """Zwraca (kod HTTP, tresc jako bytes)."""
    naglowki = {"Authorization": f"Bearer {token}"} if token else {}
    tresc = urllib.parse.urlencode(dane).encode() if dane else None
    try:
        with urllib.request.urlopen(
                urllib.request.Request(url, data=tresc, headers=naglowki), timeout=20) as r:
            return r.status, r.read()
    except urllib.error.HTTPError as e:
        if e.code == 429:
            sys.exit("Spotify zglasza za duzo zapytan (429). Koncze i nic wiecej nie wysylam.\n"
                     f"Sprobuj ponownie najwczesniej za {e.headers.get('Retry-After', '?')} s.")
        return e.code, e.read()


def wczytaj_client_id():
    """Client ID z Prywatne.h (nie ma go w repozytorium), a gdy go brak, pyta."""
    wzor = r"[0-9a-f]{32}"
    if PRYWATNE.is_file():
        m = re.search(rf'MOJ_CLIENT_ID\s+"({wzor})"', PRYWATNE.read_text(encoding="utf-8"))
        if m:
            return m[1]
    client_id = input("Client ID ze Spotify Developer Dashboard: ").strip().lower()
    if not re.fullmatch(wzor, client_id):
        sys.exit("Client ID powinien miec 32 znaki: cyfry i litery a-f.")
    return client_id


def pkce():
    verifier = secrets.token_urlsafe(64)
    skrot = hashlib.sha256(verifier.encode()).digest()
    return verifier, base64.urlsafe_b64encode(skrot).rstrip(b"=").decode()


def odbierz_kod(stan, adres_logowania):
    wynik = {}

    class Odbiornik(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            url = urllib.parse.urlparse(self.path)
            q = {k: v[0] for k, v in urllib.parse.parse_qs(url.query).items()}
            if url.path != "/callback" or q.get("state") != stan:
                self.send_error(404)
                return
            wynik.update(q)
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.end_headers()
            self.wfile.write("Gotowe. Zamknij tę kartę i wróć do okna skryptu.".encode())

        def log_message(self, *_):
            pass  # adres zawiera kod logowania, wiec go nie wypisujemy

    with http.server.HTTPServer(("127.0.0.1", 8888), Odbiornik) as serwer:
        print("Otwieram przegladarke. Jesli sie nie otworzy, wejdz na:\n" + adres_logowania + "\n")
        webbrowser.open(adres_logowania)
        while not wynik:
            serwer.handle_request()
    if "code" not in wynik:
        sys.exit(f"Spotify nie wydal zgody: {wynik.get('error', 'nieznany blad')}")
    return wynik["code"]


def rodzaj_jpeg(b):
    """Dekoder na ESP32 czyta tylko zwykly (baseline) JPEG, nie progresywny."""
    i = 2
    while i + 4 <= len(b) and b[i] == 0xFF:
        if b[i + 1] in (0xC0, 0xC1):
            return "zwykly, OK dla ESP32"
        if b[i + 1] == 0xC2:
            return "PROGRESYWNY, ESP32 go nie odczyta"
        i += 2 + int.from_bytes(b[i + 2:i + 4], "big")
    return "nierozpoznany"


def sprawdz(token):
    print("\nSprawdzam API (tylko odczyt):")

    def test(nazwa, sciezka):
        kod, tresc = zapytanie(API + sciezka, token)
        opis = {200: "OK", 204: "OK, nic teraz nie gra"}.get(kod, "BLAD")
        print(f"  {nazwa}: {kod} {opis}")
        if opis == "BLAD":
            print("    " + tresc[:200].decode(errors="replace"))
        return json.loads(tresc) if kod == 200 and tresc else None

    test("stan odtwarzania", "/me/player?market=PL")
    urzadzenia = test("urzadzenia", "/me/player/devices")
    if urzadzenia is not None:
        print(f"    widocznych urzadzen: {len(urzadzenia['devices'])}")
    ostatnie = test("ostatnio sluchane", "/me/player/recently-played?limit=50&market=PL")
    pozycje = (ostatnie or {}).get("items", [])
    if not pozycje:
        return
    albumy = {p["track"]["album"]["id"]: p["track"]["album"] for p in pozycje}
    print(f"    utworow: {len(pozycje)}, roznych albumow: {len(albumy)}")
    utwor = pozycje[0]["track"]
    test("utwory albumu", f"/albums/{utwor['album']['id']}/tracks?limit=20&market=PL")
    test("polubienie", "/me/library/contains?uris=" + urllib.parse.quote(utwor["uri"]))
    for obraz in utwor["album"].get("images", []):
        kod, dane = zapytanie(obraz["url"])
        opis = f"{len(dane) / 1000:.0f} KB, {rodzaj_jpeg(dane)}" if kod == 200 else "BLAD"
        print(f"  okladka {obraz.get('width')}x{obraz.get('height')}: {kod} {opis}")


def main():
    client_id = wczytaj_client_id()
    verifier, challenge = pkce()
    stan = secrets.token_urlsafe(16)
    kod = odbierz_kod(stan, AUTH_URL + "?" + urllib.parse.urlencode({
        "client_id": client_id, "response_type": "code", "redirect_uri": REDIRECT_URI,
        "scope": SCOPES, "state": stan,
        "code_challenge_method": "S256", "code_challenge": challenge,
    }))
    status, tresc = zapytanie(TOKEN_URL, dane={
        "grant_type": "authorization_code", "code": kod, "redirect_uri": REDIRECT_URI,
        "client_id": client_id, "code_verifier": verifier,
    })
    if status != 200:
        sys.exit(f"Logowanie nieudane ({status}): {tresc[:300].decode(errors='replace')}")
    tokeny = json.loads(tresc)
    PLIK.write_text(tokeny["refresh_token"], encoding="utf-8")
    print(f"Zalogowano. Token zapisany w: {PLIK}")
    print("To jak haslo do sterowania Twoim Spotify: nie wysylaj go nikomu ani na czat.")
    sprawdz(tokeny["access_token"])


if __name__ == "__main__":
    sys.stdout.reconfigure(errors="replace")
    try:
        main()
    except SystemExit as e:
        print(e)
    except BaseException:
        traceback.print_exc()
    finally:
        input("\nNacisnij Enter, zeby zamknac okno.")
