# PDIM XMB GAME INSTALLER 0.4 — nowy skrót XMB: protokół testu na DESR-7000

## Potwierdzony punkt startowy

Raport z testu na fizycznym Sony PSX DESR-7000 (przekazany przez użytkownika, 2026-12-01):

| Kontrola | Wynik |
| --- | --- |
| Kompresja / KELF ZSOURCE | 190455 bajtów |
| KELF ZCHECK | PASS |
| KELF PINNED CRC32 | 60A08352 |
| KELF DECODE: INIT | 60A08352 |
| KELF DECODE: NOW | 60A08352 |
| Stary skrót Killzone / EXECUTE.ELF na HDD | CRC32 30F7B7EE, odczyt STABLE, 66 różnych bajtów |
| Uruchomienie starego Killzone z XMB | PASS (poprzedni test) |

**Wniosek:** naprawa mechanizmu rekonstrukcji skompresowanego, oryginalnego KELF została potwierdzona na sprzęcie. Kod instalatora 0.4 ma teraz wejść w osobny test **tworzenia NOWEGO skrótu**. Nie wynika z tego, że ścieżka zapisu APA/PFS 0.4 jest już HARDWARE PASS.

Stary Killzone ma odmienny, stabilnie odczytywany KELF i może nadal dawać `FAIL -61` przy porównaniu bajt-po-bajcie. **Nie naprawiać ani nie reinstalować Killzone**; działający skrót pozostawić nietknięty. To nie jest przyczyna blokowania nowego testu.

## Rozdzielenie buildów CI

Workflow `.github/workflows/build-pdim-xmb-game-installer.yml` generuje dwa nazwane pliki:

- `PDIM_XMB_GAME_INSTALLER_v0.4_READ_ONLY.ELF`: `SAFE_RO=1`; X i TRIANGLE wyłączone w kodzie; diagnostyka SQUARE.
- `PDIM_XMB_GAME_INSTALLER_v0.4_WRITE_BETA.ELF`: `SAFE_RO=0`; X i TRIANGLE dostępne tylko po preflight, weryfikacji KELF i dwustopniowym potwierdzeniu.

Artefakt testowy ze starego workflow nie może być pomylony z instalacyjnym: osobne katalogi, osobne nazwy, `make clean` pomiędzy kompilacjami. Pliki pobiera się z artefaktów udanego przebiegu [GitHub Actions — PDIM Standalone XMB Game Installer](https://github.com/adamix95-lab/PSX_DVR_ISO_MANAGER/actions/workflows/build-pdim-xmb-game-installer.yml) dla gałęzi `feature/xmb-v04-safe-test-v05-metadata-plan`. Jeśli nie ma zielonego przebiegu, nie traktuj pliku jako gotowego wydania.

## Test pojedynczego NOWEGO skrótu

**Warunek wejścia:** pełna kopia sektorowa całego HDD, sprawdzona możliwość odtworzenia, stabilne zasilanie; tester wyraża zgodę na ryzyko zapisu APA. Bez kopii test zatrzymać na SQUARE. Zapis jest ograniczony do potwierdzonego limitu LBA28: 268435456 sektorów po 512 B = 137,44 GB (128 GiB). Kontrola wymaga, aby **cała** nowa partycja 128 MiB mieściła się poniżej tej granicy. Nie dodajemy ograniczenia do 40 GB.

1. Pozostaw działające `PP.DVRISO`, ISO z `dvr_pfs0:/ISO/`, stare skróty ICO/Killzone oraz PDIM HDD 1.2 bez zmian.
2. Uruchom wyłącznie `PDIM_XMB_GAME_INSTALLER_v0.4_WRITE_BETA.ELF` z wLE-R3Z 4.80. Wybierz **inną, jeszcze nie instalowaną** grę, z poprawnym Game ID i okładką w `PP.DVRISO/ART`.
3. SQUARE: zapisz ISO, GAME ID, ID SOURCE, TARGET, wynik PASS/FAIL. Oczekiwane dla wolnej partycji i poprawnej grafiki: `PASS (3)`, `PASS (5)` lub `PASS (0)` (ID zgodne z ISO); KELF DECODE musi pokazywać `PASS` oraz `60A08352`. W przypadku `FAIL` wstrzymaj zapisy.
4. X: dwustopniowe potwierdzenie (ostatni ekran: przytrzymanie L1+R1 oraz X). Instalator tworzy **wyłącznie nową** 128 MiB partycję `PP.<GAMEID>` (np. `PP.SCUS97402`), formatuje PFS, kopiuje podpisany `EXECUTE.ELF`, `BOOT.ELF`, CNF, metadane, dwie grafiki PNG8 i `SHORTCUT.ID`; kończy kontrolą plików. Zanotuj wynik.
5. Po PASS instalacji wykonaj ponownie SQUARE i sprawdź, czy istniejąca partycja jest rozpoznana poprawnie. Nie próbuj X na już istniejącym celu.
6. TRIANGLE: dwustopniowe potwierdzenie i rejestracja wyłącznie trzech sektorów PPAA wybranej nowej partycji; zapisz wynik.
7. Uruchom ponownie XMB, sprawdź nowy skrót, uruchom grę i wyjdź. Zweryfikuj, że niezależne ICO/Killzone i PDIM 1.2 nadal działają.

**STOP/FAIL:** `FAIL -68` oznacza wykrytą istniejącą partycję starszego formatu z tym Game ID. Nie próbuj instalować kolejnego skrótu do tego serialu; stary Killzone pozostaje nienaruszony. Ręczna partycja `PP.ICO` nie zawiera identyfikatora w nazwie i nie może być pewnie wykryta wyłącznie po numerze Game ID; nie testuj na ICO. Nie wykonuj automatycznego kasowania, formatowania, ponownych zapisów lub naprawy po błędzie. Nie modyfikuj już istniejących partycji. Jeśli X przerwie się po utworzeniu partycji, pozostaw ją do diagnostyki.

## Granice wersji 0.4

- Okładka musi być wcześniej pobrana przez **PDIM 1.2 HTTPS** do `PP.DVRISO/ART/<GAME_ID>_COV.png`.
- Brak natywnego PSXDatacenter i brak pobierania opisów; `res/info.sys` korzysta z Game ID i nazwy pliku.
- Internetowe metadane oraz grafiki specjalnie dla skrótów XMB są zaplanowane **dopiero po HARDWARE PASS nowej instalacji** w etapie 0.5.

## Wyniki testów fizycznych — 2026-12-02 (od użytkownika)

Na DESR-7000 użytkownik sprawdził SQUARE przed instalacją oraz ponownie po wykonaniu instalacji plików nowego skrótu:

| Gra | Game ID | Docelowa nowa partycja | SQUARE przed | SQUARE po instalacji |
| --- | --- | --- | --- | --- |
| BLACK | `SLES_538.86` | `PP.SLES53886` | `PASS (3)` | `PASS (2)` |
| Killzone | `SCUS_974.02` | `PP.SCUS97402` | `PASS (3)` | `PASS (2)` |
| Cold Fear | `SLUS_210.47` | `PP.SLUS21047` | `PASS (0)` | `PASS (1)` |

Interpretacja: `PASS (3)` oznacza nowy cel i Game ID z indeksu; `PASS (2)` — pozytywnie zweryfikowane pliki zainstalowanego skrótu i indeksowe Game ID; `PASS (0)` oznacza nowy cel ze zgodnym Game ID odczytanym z ISO; `PASS (1)` — istniejący skrót zweryfikowany także pod względem identyfikatora odczytanego z ISO. Są to **udane weryfikacje preflight / PFS payload**, nie pełne potwierdzenie uruchamiania skrótów z XMB.

**AKTUALIZACJA — XMB BOOT HARDWARE PASS (2026-12-02).** Użytkownik potwierdził na fizycznym Sony PSX DESR-7000, że **każda z trzech gier (BLACK, Killzone, Cold Fear) jest widoczna w XMB i poprawnie uruchamia się z poziomu XMB**. W połączeniu z raportami SQUARE przed/po instalacji daje to **0.4 XMB SHORTCUT CORE END-TO-END HARDWARE PASS: 3/3** dla przetestowanych tytułów. Użytkownik nie podał osobno wyglądu okładek, szczegółowych wyników TRIANGLE ani testów niezależnej stabilności po wielu restartach, dlatego **nie oznaczamy jakości okładek lub dodatkowych testów regresji jako potwierdzonych**. Udział TRIANGLE i rejestracji nagłówków PPAA jest zgodny z działającą ścieżką instalacji XMB, ale bez odrębnego raportu ekranu nie zapisujemy liczbowego kodu PASS przy TRIANGLE.

| Gra | SQUARE przed | SQUARE po | Widoczność w XMB | Start gry z XMB |
| --- | --- | --- | --- | --- |
| BLACK / `SLES_538.86` | `PASS (3)` | `PASS (2)` | PASS | PASS |
| Killzone / `SCUS_974.02` | `PASS (3)` | `PASS (2)` | PASS | PASS |
| Cold Fear / `SLUS_210.47` | `PASS (0)` | `PASS (1)` | PASS | PASS |

**Decyzja rozwojowa:** instalator 0.4 przechodzi test kluczowego łańcucha nowa partycja → pliki PFS → skrót w XMB → uruchomienie gry na 3/3 tytułach. Można rozpocząć osobny etap **0.5 ONLINE METADATA & COVERS**, zachowując sprawdzony wariant 0.4 jako punkt odniesienia; oficjalne wydanie/tag i szersza kompatybilność wymagają osobnej decyzji. Nie nadpisywać istniejących skrótów ani nie zmieniać działającego PDIM 1.2.
