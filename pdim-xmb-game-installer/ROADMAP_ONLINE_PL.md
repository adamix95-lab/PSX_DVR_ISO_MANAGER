# Roadmap — ONLINE METADATA & COVERS (PDIM XMB Installer)

## Założenie i kolejność

- **0.4 BETA (obecny etap):** poprawny, podpisany KELF i nowe skróty XMB dla ISO znajdujących się już na `dvr_pfs0:/ISO/`. SQUARE, instalacja nowej PP.*, weryfikacja, rejestracja i uruchomienie gry z XMB (również po zimnym starcie) muszą przejść na fizycznym DESR-7000. Wymaga pełnej kopii sektorowej DVR HDD przed testem zapisu.
- **0.5A — ONLINE GAME METADATA:** wyszukiwanie danych wg **Game ID** (np. SCUS-97402 / SCUS97402), z zewnętrznego źródła takiego jak **PSXDatacenter** po sprawdzeniu formatu i warunków użycia. Pobierać tylko przydatne dane: prawdziwy tytuł, wydawcę, producenta, datę wydania (gdy dostępna). Zapis do lokalnego `res/info.sys` **NOWEGO** skrótu; brak niezbędnych danych nie powinien uniemożliwiać instalacji. Fallback do istniejącej nazwy ISO i `Unknown`. Nie tworzyć prywatnego serwera ani dodatkowych ekranów w XMB.
- **0.5B — HTTPS COVER FALLBACK:** jeśli brak `PP.DVRISO/ART/<GAME_ID>_COV.png`, umożliwić pobranie okładki przez HTTPS na podstawie Game ID. Preferować ponowne wykorzystanie **sprawdzonego w PDIM 1.2** mechanizmu (wolfSSL, Roughtime TXRyan, entropia, obsługa certyfikatów i limit BATCH50) zamiast nowej nieprzetestowanej biblioteki. W przyszłości można rozważyć dodatkowe źródło okładek (wcześniej omawiany SvenGDK/PSMT-Covers), pod warunkiem sprawdzenia licencji i trwałości źródła.
- **0.5C — połączenie z instalacją:** pobranie w trybie READ-ONLY, kontrola danych i PNG **przed utworzeniem APA**; ekran podglądu / potwierdzenia, nie zapisywać niczego na dotychczasowe partycje. Normalizacja grafiki do dwóch plików `res/jkt_001.png` (140×200) oraz `res/jkt_002.png` (74×108), PNG8; wynik XMB zgodny z aktualnie działającym minimalnym układem.

## Zakres ograniczony decyzją użytkownika

Sony PSX XMB standardowo wyświetla tylko podstawowe pozycje informacji (Title, Game Publisher, Game Disc Nr, Type, Creation Date/time, Size). Dlatego nie chcemy dodawać `res/man.xml`, galerii, screenshotów `res/image/` ani dużych opisów. Gra powinna pojawić się z własnym tytułem i dwoma jacketami; uruchomienie przez wspólne Neutrino z `PP.DVRISO` pozostaje bez zmian.

## Ograniczenia i ryzyka

- Nie ma potwierdzonego publicznego API PSXDatacenter; potrzebna ocena możliwości pobrania konkretnych danych po Game ID i warunków automatycznego wykorzystania.
- Internet ani serwer nie mogą być warunkiem uruchomienia gry z XMB. Dane pobrane online traktować jako nieufne: limity długości tekstu, walidacja kodowania Game ID, PNG i sum kontrolnych; nie wpisywać niezweryfikowanego HTML do `info.sys`.
- Brak dopasowania / błąd TLS / timeout → zachować tryb offline, metadane `Unknown`, okładkę z lokalnego ART, jeśli jest. Funkcja pobierania nie może zmieniać ani tworzyć partycji bez osobnego potwierdzenia.
- Nie ruszać oficjalnego PDIM HDD/USB 1.2, istniejących skrótów ICO/Killzone ani odłożonego testu NATIVE QUIT.

**Kolejność ma znaczenie:** 0.4 end-to-end na DESR → 0.5A metadata → 0.5B HTTPS fallback okładek → 0.5C integracja i testy. To harmonogram etapów, nie obietnica daty wydania.
