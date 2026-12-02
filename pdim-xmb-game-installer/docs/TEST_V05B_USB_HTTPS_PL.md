# PDIM XMB GAME INSTALLER 0.5B — HTTPS COVER -> USB (TEST)

**Status:** nowy, osobny etap testowy; 0.4 HDD XMB shortcuts (BLACK / Killzone / Cold Fear 3/3 PASS) i 0.5A USB-first pozostają bez zmian. Moduł pobierania HTTPS 0.5B nie ma jeszcze testu na fizycznym DESR-7000. Pakiet READ ONLY blokuje wyłącznie X/TRIANGLE (tworzenie i rejestracja partycji APA); R2 może zapisywać **nową okładkę na USB**.

## Jeden pendrive FAT32 — wszystko potrzebne do pobierania w PDIM_XMB

Rozpakuj ZIP do katalogu głównego pendrive'a:

```text
USB:/
  PDIM_XMB/
    PDIM_XMB_GAME_INSTALLER.ELF    <-- UI, R1 i R2, brak zapisu APA
    COVER_HTTPS_V05.ELF          <-- oddzielny sprawdzający HTTPS worker
    N4E.CA                       <-- przypięty CA z pakietu
    V12_NET.CNF                  <-- TWOJE ustawienia IP, samodzielnie przygotowane
    V12_NET.CNF.example          <-- dostarczony wzór, NIE jest konfiguracją
    ART/                         <-- nowe PNG 140x200
    GAME_DATA/                   <-- TXT z metadanymi (0.5A, odczyt R1)
    COVERS.IDX                   <-- opcjonalnie indeks z PDIM 1.2
```

Jeśli plik V12_NET.CNF masz w USB DESR_DVR z działającego PDIM 1.2, skopiuj go **na pendrivie** do `PDIM_XMB/V12_NET.CNF`. NIE kopiuj niczego do PP.DVRISO. Nigdy nie publikuj prywatnego adresu IP w repozytorium i nie używaj przykładowego pliku bez uzupełnienia. Ustawienia muszą odpowiadać Twojej sieci.

Okładki i metadane mogą także zostać w dawnym katalogu `mass0:/DESR_DVR/`, który program odczytuje jako fallback. Moduł HTTPS zapisuje nowe PNG tylko do `mass0:/PDIM_XMB/ART/`. `PP.DVRISO` jest nadal potrzebna działającym skrótom XMB jako partycja Neutrino; nie usuwaj jej.

## Test na DESR-7000

1. Uruchom `mass0:/PDIM_XMB/PDIM_XMB_GAME_INSTALLER.ELF` przez wLE-R3Z 4.80.
2. Potwierdź wyświetlenie gry w liście. Wybierz tytuł, dla którego nie ma pliku `<GAME_ID>_COV.png` na USB w obu katalogach. Game ID musi być ustalone z indeksu lub rozpoznane bezpośrednio w ISO. W razie braku ID przerywamy (nie zgadujemy).
3. Wciśnij **R2 — DOWNLOAD SELECTED COVER HTTPS -> USB**. Potwierdź X lub anuluj O. X w tym ekranie oznacza tylko pobranie okładki na USB — nie jest to potwierdzenie APA.
4. Worker uruchomi osobny zestaw modułów: DNS + UDP Roughtime TXRyan + dwustronne sprawdzenie certyfikatu TLS wolfSSL z CA i znanym czasem. Po HTTPS GET grafika jest normalizowana do PNG 140x200 i sprawdzana CRC.
5. Zapis odbywa się przez `<GAME_ID>_COV.png.PART` -> odczyt i weryfikację -> zmianę nazwy na `<GAME_ID>_COV.png`. Istniejąca okładka ani istniejący .PART nie są nadpisywane.
6. Po zakończeniu worker spróbuje uruchomić ponownie `PDIM_XMB_GAME_INSTALLER.ELF`. Obejrzyj komunikat sukcesu/błędu. Sprawdź plik USB `PDIM_XMB/ART/<GAME_ID>_COV.png`. Wróć do listy, wykonaj SQUARE. Nie używaj X/TRIANGLE do APA — w tym buildzie są blokowane.

## Zakres bezpieczeństwa i ograniczenia

- Nie modyfikujemy ISO na `dvr_pfs0:/ISO`, Neutrino, `PP.DVRISO`, istniejących skrótów XMB ani sektorów APA/PPAA. Worker otrzymuje **tylko jeden walidowany Game ID**. Bez ID lub uszkodzonej odpowiedzi HTTP/TLS nie zapisuje okładki.
- Bazujemy na R4/BATCH50 wolfSSL, CA, TXRyan, CPU entropy i FAT O_EXCL z PDIM 1.2; nie tworzymy nowego parsera TLS. Pomimo tego integracja dwóch ELF jest nowa i musi przejść test sprzętowy. Nie traktować jej jako wydania produkcyjnego.
- Jeśli w `PDIM_XMB/ART` jest już PNG albo `.PART`, nie usuwaj go automatycznie; najpierw sprawdź stan. Internet jest opcjonalny dla działania istniejących skrótów.
- **Metadane z PSXDatacenter:** w 0.5B R1 nadal odczytuje przygotowany plik TXT na USB. Natywne pobieranie TXT przez konsolę będzie kolejną, niezależnie weryfikowaną częścią 0.5B. Nie twierdzimy, że już działa. Nie dodajemy galerii, screenshotów ani opisów do XMB.

## Co raportować

Podaj tytuł i ID, wynik R2 (np. brak, sukces, kod błędu HTTPS), czy plik PNG pojawił się w ART, czy worker wrócił do listy gier i czy po SQUARE wynik jest PASS. Jeżeli wystąpią nietypowe problemy z USB lub TLS, nie testuj zapisu APA.
