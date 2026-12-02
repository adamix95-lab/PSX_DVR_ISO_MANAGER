# PDIM XMB GAME INSTALLER 0.5A USB-FIRST — test na Sony PSX DESR-7000

**Wynik testu sprzętowego — 2026-12-02: USB-FIRST PASS (zgłoszenie użytkownika).** Użytkownik potwierdził na Sony PSX DESR-7000, że wariant USB-first działa. Dotyczy to działania testowanego wariantu aplikacji z plikami na pendrivie; nie otrzymaliśmy osobnego raportu wszystkich kodów SQUARE, poszczególnych pól R1, okładek ani operacji zapisu APA/PFS w 0.5A, dlatego nie oznaczamy tych podtestów indywidualnie jako zaliczone. Wersja 0.4 zachowuje osobny HARDWARE PASS dla tworzenia skrótów i startu BLACK/Killzone/Cold Fear z XMB (3/3).

## Jeden pendrive FAT32 — bez kopiowania GAME_DATA/ART na PP.DVRISO

Przykładowy katalog na pendrivie:

```text
USB (FAT32)/
└── PDIM_XMB/
    ├── PDIM_XMB_GAME_INSTALLER_v0.5A_USB_READ_ONLY.ELF
    ├── GAME_DATA/
    │   ├── SLES_538.86.TXT
    │   ├── SCUS_974.02.TXT
    │   └── SLUS_210.47.TXT
    ├── ART/
    │   ├── SLES_538.86_COV.png
    │   ├── SCUS_974.02_COV.png
    │   └── SLUS_210.47_COV.png
    ├── COVERS.IDX       (opcjonalny indeks ISO -> Game ID)
    ├── COVERS.BAK       (opcjonalny)
    └── COVER_SCAN.LOG   (opcjonalny)
```

Na konsoli katalog jest widoczny jako `mass0:/PDIM_XMB/`. Ten sam pendrive może zawierać `mass0:/DESR_DVR/` — już pobrane okładki i indeksy z PDIM 1.2 USB są używane jako **drugie** źródło, bez przenoszenia plików.

**Źródła w kolejności:** `mass0:/PDIM_XMB/` -> `mass0:/DESR_DVR/` -> (tylko dla indeksów/okładek) istniejące `PP.DVRISO` w trybie READ ONLY. R1 czyta metadane **wyłącznie z USB**, bez PFS. Nieprawidłowego pliku USB nie pomijamy w celu ukrycia błędu: należy go poprawić, nie nadpisujemy danych na HDD.

Okładki muszą być poprawnym PNG 140×200, w formacie akceptowanym przez dotychczasowy dekoder. Po instalacji są konwertowane na dwa PNG8 na **nowej partycji skrótu**, nigdy na PP.DVRISO.

## Pobieranie metadanych na Windows 11

Z repozytorium i Pythonem 3.10+ (przykładowa litera pendrive'a: `E:`):

```powershell
py pdim-xmb-game-installer\tools\fetch_psxdatacenter_meta.py SLES_538.86 --out-dir E:\PDIM_XMB\GAME_DATA
py pdim-xmb-game-installer\tools\fetch_psxdatacenter_meta.py SCUS_974.02 --out-dir E:\PDIM_XMB\GAME_DATA
py pdim-xmb-game-installer\tools\fetch_psxdatacenter_meta.py SLUS_210.47 --out-dir E:\PDIM_XMB\GAME_DATA
```

To narzędzie pobiera dane przez HTTPS na **komputerze**, nie na konsoli. Możesz również użyć gotowych, zweryfikowanych `.TXT` z poprzedniego testu 0.5A — wystarczy przenieść je z katalogu `GAME_DATA` na pendrive, nie trzeba ich kopiować na partycję HDD.

Jeśli `COVERS.IDX` nie jest obecny na USB, instalator spróbuje indeksów z istniejącego PP.DVRISO, a potem skanera ISO dla wybranej gry. Dla gier takich jak BLACK/Killzone, które korzystały wcześniej z indeksu przy ograniczeniach odczytu DVR, najlepiej umieścić na USB **oryginalny** `COVERS.IDX` odpowiadający dokładnym nazwom ISO. Nie zgadujemy Game ID po tytule gry.

## Test bez zapisu

1. Uruchom `PDIM_XMB_GAME_INSTALLER_v0.5A_USB_READ_ONLY.ELF` przez wLE-R3Z 4.80.
2. Sprawdź listę gier; w sekcji COVER powinien pojawić się status ART FOUND dla poprawnego PNG z USB lub kompatybilnego istniejącego źródła.
3. Wybierz BLACK, Killzone, Cold Fear, naciśnij **R1** i sprawdź `METADATA: VALID / SOURCE: PSXDatacenter` oraz dane gry. Gdy pliku brak, ma być `NO CACHED DATA`.
4. Dla wybranej gry użyj **SQUARE**. Weryfikacja pozostaje tylko do odczytu i musi zachować pozytywny wynik KELF. Wariant RO blokuje X i TRIANGLE.
5. **Odłącz USB tylko po wyjściu** i sprawdź, czy stare skróty z XMB nadal uruchamiają gry (ich działanie nie powinno zależeć od zawartości USB).

## Ważne rozróżnienie

Nie kopiujemy metadanych, okładek ani indeksów na `PP.DVRISO`. Jednak istniejące skróty XMB wciąż uruchamiają wspólne Neutrino i jego moduły z `PP.DVRISO`, a gry ISO pozostają na DVR. Dopóki świadomie nie przebudujemy całego łańcucha uruchamiania, tej istniejącej partycji **nie usuwamy**. Jedynymi zapisami HDD podczas instalacji nowej gry pozostają wymagane partycja `PP.<GAMEID>` i jej nagłówek XMB, po osobnym potwierdzeniu.

**Natywne HTTPS na konsoli** (bez PC) i automatyczne pobieranie brakujących okładek na USB pozostają kolejnym etapem 0.5B. Wariant 0.5A USB-FIRST wdraża bezpieczną obsługę plików USB, nie udaje że posiada ten downloader.
