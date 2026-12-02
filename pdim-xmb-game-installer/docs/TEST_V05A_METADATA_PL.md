# PDIM XMB GAME INSTALLER 0.5A — ONLINE METADATA (M1)

**Status:** prototyp rozwojowy, nie wydanie. Test 0.4 na DESR-7000 zakończył się uruchomieniem 3/3 gier z XMB. Wersja 0.5A zachowuje działającą ścieżkę instalacji, ale nie została jeszcze przetestowana na konsoli.

## Co zrobiono

- Narzędzie na Windows/Linux pobiera HTML PSXDatacenter **po Game ID**, sprawdza dokładny numer seryjny, wyciąga tytuł, wydawcę, producenta, gatunek, region i datę wydania.
- Na PC tworzy mały plik PDIM_META_V1. Nie zastępuje już istniejącego pliku i odrzuca zbyt duże odpowiedzi, nieprawidłowe ID oraz przekierowania poza źródło.
- W instalatorze **R1 — GAME INFO FROM CACHE** pokazuje dane odczytane tylko do odczytu z PP.DVRISO/GAME_DATA. Zły lub brakujący wpis nie blokuje uruchamiania gier.
- Parser na konsoli nie przetwarza HTML; odczytuje wyłącznie mały, ściśle sformatowany plik tekstowy. Nie wprowadzono zmian do istniejących BOOT.CNF, EXECUTE.ELF, SHORTCUT.ID, APA/PPAA ani kodu formatowania.

## Jak przygotować dane na PC (Windows 11)

Z katalogu repozytorium i Pythonem 3.10+ uruchom w PowerShell:

```powershell
py pdim-xmb-game-installer\tools\fetch_psxdatacenter_meta.py SLES_538.86 --out-dir E:\GAME_DATA
py pdim-xmb-game-installer\tools\fetch_psxdatacenter_meta.py SCUS_974.02 --out-dir E:\GAME_DATA
py pdim-xmb-game-installer\tools\fetch_psxdatacenter_meta.py SLUS_210.47 --out-dir E:\GAME_DATA
```

Narzędzie odpyta PSXDatacenter tylko na polecenie użytkownika i zapisze pliki SLES_538.86.TXT, SCUS_974.02.TXT, SLUS_210.47.TXT. Nie skanuje hurtowo całej bazy. Należy podać atrybucję: https://psxdatacenter.com/main.html.

Następnie skopiuj pliki .TXT przez wLE-R3Z do **istniejącej** partycji:

```text
PP.DVRISO/GAME_DATA/SLES_538.86.TXT
PP.DVRISO/GAME_DATA/SCUS_974.02.TXT
PP.DVRISO/GAME_DATA/SLUS_210.47.TXT
```

Nie twórz dodatkowej partycji APA, nie przenoś ISO i nie zmieniaj COVERS.IDX. W 0.5A użyj R1 dla trzech gier. Poprawny wpis powinien pokazać METADATA: VALID / SOURCE: PSXDatacenter. Brak pliku: NO CACHED DATA.

## Przykład rekordu (Killzone)

```text
PDIM_META_V1
ID=SCUS_974.02
TITLE=Killzone
PUBLISHER=Sony
DEVELOPER=Guerrilla
GENRE=First Person Shooter
DATE=2004-11-02
REGION=NTSC-U
SOURCE=PSXDatacenter
END
```

## Bezpieczeństwo i ograniczenia

- Ograniczenia: źródłowy HTML na PC maksymalnie 512 KiB, plik cache maksymalnie 768 bajtów, Game ID musi dokładnie pasować.
- R1 jest tylko do odczytu; brak metadanych to bezpieczny fallback. **Nie aktualizuje jeszcze XMB res/info.sys ani nie pobiera okładki przez HTTPS na konsoli.**
- Native HTTPS wolfSSL/Roughtime z PDIM 1.2 i pobieranie brakujących okładek będą osobnym etapem 0.5B po sprzętowym potwierdzeniu parsera i ekranów 0.5A.
- Pliki graficzne XMB nadal pochodzą z istniejącego PP.DVRISO/ART i podlegają sprawdzeniu PNG8 z 0.4.
