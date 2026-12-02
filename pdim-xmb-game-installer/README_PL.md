# PDIM XMB GAME INSTALLER 0.5B — HTTPS COVER -> USB (test)

**Nowa gałąź testowa:** `feature/xmb-v05b-usb-https-cover-worker`. W menu dodano **R2 — pobierz brakującą okładkę wybranej gry bezpośrednio na pendrive**. HTTPS działa w osobnym ELF, korzystając z kodu wolfSSL, Roughtime TXRyan, entropii CPU i bezpiecznego zapisu FAT z przetestowanego PDIM USB 1.2.

**Pierwszy build jest APA READ ONLY:** przyciski X i TRIANGLE pozostają zablokowane; R2 zapisuje tylko nowy PNG do `mass0:/PDIM_XMB/ART/`. `PP.DVRISO` i ISO nie są modyfikowane. Pod R1 nadal odczytujemy metadane TXT z USB — natywne pobieranie TXT po HTTPS nie jest jeszcze zintegrowane.

**Użycie:** rozpakuj testowy ZIP do USB FAT32, umieść własny `PDIM_XMB/V12_NET.CNF` (można skopiować z działającego USB PDIM 1.2), wybierz grę bez okładki i naciśnij R2. [Pełna instrukcja i ryzyka](docs/TEST_V05B_USB_HTTPS_PL.md). Sprawdzona na sprzęcie wersja 0.4 i wariant 0.5A USB-first pozostają nietknięte.

---

# PDIM XMB GAME INSTALLER 0.5A — USB FIRST (przetestowany odczyt USB)

**2026-12-02: użytkownik potwierdził działanie wariantu USB-first na fizycznym Sony PSX DESR-7000.** Test potwierdza działanie aplikacji w konfiguracji USB, ale nie jest jeszcze testem pobierania HTTPS bezpośrednio na konsoli ani pełnym testem zapisu nowej partycji przez wariant 0.5A. Kolejny osobny etap: **0.5B native HTTPS → pliki metadanych i okładek na USB**, bez przenoszenia ich na `PP.DVRISO`.

**Cel:** ELF, GAME_DATA, okładki i indeksy gier mogą znajdować się razem na pendrivie FAT32 w `mass0:/PDIM_XMB/`. Nie trzeba kopiować żadnych z tych danych do `PP.DVRISO`. Obsługiwany jest też istniejący katalog USB PDIM 1.2: `mass0:/DESR_DVR/`.

**Przetestowana wersja 0.4 pozostaje bez zmian.** ISO nadal znajdują się na DVR; utworzone skróty XMB korzystają z Neutrino na istniejącej `PP.DVRISO`. Tego wymagania uruchamiania nie zmieniamy ani nie usuwamy partycji. Do pierwszego testu 0.5A użyj wariantu `USB_READ_ONLY`, bez tworzenia partycji.

**Instrukcja:** [USB FIRST — rozpakowanie i test na DESR](docs/USB_FIRST_V05A_TEST_PL.md). Natywny downloader HTTPS na konsoli pozostaje celem 0.5B; obecny pomocniczy skrypt Python pobiera metadane po HTTPS na PC, a R1 je odczytuje z USB.

---

## Poprzedni etap 0.5A (cache w PFS) — zachowany jako historia
# PDIM XMB GAME INSTALLER 0.5A — ONLINE METADATA (ETAP M1)

**Gałąź rozwojowa: `feature/xmb-v05-online-metadata-m1`.** Dodałem narzędzie PC pobierające po HTTPS dane z PSXDatacenter na podstawie Game ID oraz ścisły format `PDIM_META_V1`. Po skopiowaniu pliku `.TXT` do `PP.DVRISO/GAME_DATA/` instalator pokazuje pod R1 informacje o grze **tylko do odczytu**. Dotychczasowy mechanizm APA/PFS i uruchamiania skrótów XMB z wersji 0.4 pozostaje bez zmian.

**Ważne:** w 0.5A sam DESR **nie pobiera jeszcze** metadanych ani okładek przez HTTPS. Nie zmieniamy też automatycznie `res/info.sys`; to kolejne fazy. Pierwszy test na konsoli wykonujemy kompilacją `READ_ONLY`, a nie eksperymentalną `WRITE_BETA`. Dotychczasowe 0.4 ma potwierdzony HARDWARE PASS dla BLACK, Killzone i Cold Fear 3/3.

Instrukcja: [test 0.5A na DESR](docs/TEST_V05A_METADATA_PL.md) i [plan pełnej wersji 0.5](docs/ROADMAP_V05_GAME_METADATA_PL.md).

---

## Dokumentacja zachowanego punktu odniesienia 0.4
# PDIM XMB GAME INSTALLER 0.4 BETA — instalowanie nowych skrótów XMB

**Gałąź rozwojowa:** `feature/xmb-v04-safe-test-v05-metadata-plan`. Workflow GitHub Actions przygotowuje osobne pliki `READ_ONLY` (`SAFE_RO=1`) i `WRITE_BETA` (`SAFE_RO=0`). **HARDWARE PASS (DESR-7000, 2 grudnia 2026): BLACK, Killzone i Cold Fear — 3/3 gier przeszły SQUARE przed/po instalacji, pojawiają się w XMB i uruchamiają się z XMB.** Odtwarzanie KELF również przeszło wcześniejszy test sprzętowy. Kopia sektorowa całego HDD pozostaje wymagana przed kolejnymi operacjami zapisu APA. [Szczegóły testów](docs/TEST_V04_NEW_SHORTCUT_PL.md).

**Punkt odniesienia: v0.1 HARDWARE PASS.** Na Sony PSX DESR-7000 użytkownik utworzył skrót Killzone, a gra uruchomiła się z XMB. Wcześniej ręczny skrót ICO też działał.

**Wersja 0.3 nie była jeszcze testowana na konsoli.** Bazuje na sprawdzonym v0.1, ale ma dodatkowe kontrole bezpieczeństwa. [Kod wersji v0.1](https://github.com/adamix95-lab/PSX_DVR_ISO_MANAGER/tree/feature/xmb-game-shortcuts/pdim-xmb-game-installer).

## Jak działa?

Skanuje ISO z `dvr_pfs0:/ISO/`, odczytuje nazwy i Game ID z zapisanych przez PDIM 1.2 indeksów, a okładki pobiera **lokalnie** z `PP.DVRISO/ART`. **Nie łączy się sam z Internetem**: brakujące okładki pobieramy wcześniej funkcją HTTPS w działającym PDIM 1.2.

Po wybraniu gry przygotowuje nową partycję APA/PFS `PP.<GAMEID>` (np. `PP.SCUS97402`, 128 MiB), lokalne `BOOT.ELF` i `BOOT.CNF`, XMB `EXECUTE.ELF` i `EXECUTE.CNF`, metadane oraz dwie grafiki PNG8. Neutrino, moduły DVR i konfiguracja pozostają **wyłącznie na PP.DVRISO**; właściwe ISO pozostaje w oryginalnym obszarze DVR Sony. Uruchamianie gry nie otwiera PDIM.

## Sterowanie

- **GÓRA/DÓŁ, LEWO/PRAWO**: wybór gry / zmiana strony
- **SELECT**: SYSTEM / ENGLISH — język utrwalony w osobnym `BOOT.CNF`
- **SQUARE**: kontrola celu i pliku ISO **bez zapisu**
- **X**: nowa partycja i pliki — zapis APA/PFS
- **TRIANGLE**: rejestracja skrótu w XMB — zapis sektorów APA
- **O**: wyjście

X i TRIANGLE mają dwa etapy potwierdzania. Ostatecznie wymagają **przytrzymania L1+R1 i naciśnięcia X**.

## 0.4 BETA — kolejność testowania instalatora

1. **SQUARE dla nowej gry** z `COVERS.IDX` i poprawną okładką w `PP.DVRISO/ART`. Oczekujemy `KELF DECODE: ... PASS` oraz `PASS (3)` / `PASS (5)` / `PASS (0)` zależnie od Live ISO ID. Żaden zapis nie występuje.
2. **X → podwójne potwierdzenie → L1+R1+X** tworzy wyłącznie NOWĄ `PP.<GAMEID>` (np. `PP.SCUS97402`). Wcześniejsza partycja blokuje instalację; nie ma automatycznego formatowania nadpisanej partycji. Cała partycja 128 MiB musi zmieścić się przed granicą LBA28: 137,44 GB, którą wcześniej sprawdziliśmy na DESR.
3. **SQUARE ponownie**: kontrola plików `EXECUTE.ELF`, `BOOT.ELF`, `CNF`, `SHORTCUT.ID`, `info.sys`, dwóch jacketów. Tylko gdy kontrola jest poprawna, kontynuujemy.
4. **TRIANGLE → podwójne potwierdzenie → L1+R1+X** rejestruje nagłówek XMB dopiero po ścisłej weryfikacji KELF, partycji APA, tożsamości Game ID i plików PFS.
5. Uruchomienie gry z XMB i powtórzenie testu po wyłączeniu konsoli. Stary Killzone pozostaje nienaruszony.

Zabezpieczenia z wariantu RO: oryginalny podpisany `EXECUTE.ELF` jest odtwarzany ze skompresowanego źródła, zawsze sprawdzany względem CRC `60A08352`. Dodatkowo sprawdzana jest integralność KELF i nieobecność partycji **tuż przed jej utworzeniem**, a CRC ponownie tuż przed zapisaniem sektorów XMB. Każdy niespełniony warunek kończy operację bez przechodzenia dalej.

**Uwaga dotycząca kopii:** chociaż instalacja i start skrótów XMB przeszły już testy sprzętowe na 3 grach, przed kolejnymi operacjami X/TRIANGLE nadal wymagana jest kompletna, sprawdzona kopia sektorowa HDD.

**Kolejny etap: 0.5 ONLINE METADATA & COVERS.** Szczegółowy zakres: [ROADMAP_ONLINE_PL.md](ROADMAP_ONLINE_PL.md).

## Wersja 0.4 — naprawa osadzonego KELF (test)

**Potwierdzone na DESR-7000:** instalator 0.3.4 miał wzorzec KELF zmieniony w pamięci **już na początku main()** (CRC EE `85E7163A`), mimo że plik ELF zawierał wzorcowe `EXECUTE.ELF` z wydania 1.2 (CRC `60A08352`). Działający skrót Killzone pozostał sprawny.

**Zmiany:**
1. W czasie kompilacji podpisany KELF jest weryfikowany po SHA-256 i kompresowany bezstratnie zlib (około 190 KiB zamiast 2 MB). Skompresowany wzorzec trafia do stałej `.rodata`, a nie dużej modyfikowalnej sekcji `.data`.
2. **Po uruchomieniu IOP i kontrolera** kod odtwarza oryginalny `EXECUTE.ELF` w nowym obszarze `.bss` i weryfikuje sumę CRC `60A08352` oraz rozmiar `2026464`. Nie zmienia podpisu ani danych KELF.
3. **Przed każdym zapisem** (tworzenie APA, kopiowanie KELF, rejestracja XMB) skompresowane źródło i odtworzony KELF są sprawdzane ponownie. Niepoprawny KELF powoduje `FAIL -69` i blokadę zapisu.
4. SQUARE pokazuje `KELF ZSOURCE`, `KELF ZCHECK`, `KELF DECODE`, a także porównanie starego skrótu z oficjalnym KELF. Działających skrótów ICO/Killzone instalator **nie nadpisuje**.

**Uwaga:** istniejący skrót Killzone utworzony za pomocą 0.1 może mieć inny KELF na HDD; nadal może pokazywać `FAIL -61` względem oficjalnego wzorca, choć gra działa. Zmiana ma umożliwić bezpieczne **przyszłe instalacje**. Nie łagodzi blokad cudzych partycji i XMB nagłówków.

**Nazwy partycji od 0.4:** `SCUS_974.02` → `PP.SCUS97402`; skrót jest niezależny od nazwy ISO. Starsze `PP.KILLZONE-SCUS97402` nie są przemianowywane ani modyfikowane. Instalator rozpoznaje stare nazwy zakończone tym samym Game ID i blokuje utworzenie duplikatu (`FAIL -68`). Jeśli dwie różne gry/obrazy mają ten sam Game ID, nie zgadujemy, którą instalować: obydwie pozycje zostają zablokowane do wyjaśnienia. Ręczne skróty z nazwą bez Game ID, np. `PP.ICO`, nadal sprawdzamy osobno i pozostawiamy bez zmian.

**Stan:** 0.4 RO przeszła test na DESR: `KELF ZCHECK: PASS`, `KELF DECODE: INIT=60A08352 NOW=60A08352 PASS`. Działający skrót Killzone zawiera inny, stabilnie odczytywany KELF (CRC `30F7B7EE`, 66 różniących się bajtów); **nie reinstalujemy go**. Wersja 0.4 z zapisem jest przygotowana, ale **pierwsza instalacja nowego skrótu na DESR nie została jeszcze przetestowana**. Zapis APA wymaga wcześniej wykonanej i zweryfikowanej kopii sektorowej całego HDD. Na tej gałęzi workflow publikuje dwa odrębne artefakty: `PDIM_XMB_GAME_INSTALLER_v0.4_READ_ONLY.ELF` i `PDIM_XMB_GAME_INSTALLER_v0.4_WRITE_BETA.ELF`. Instrukcja: [test nowego skrótu 0.4](docs/TEST_V04_NEW_SHORTCUT_PL.md). Następny etap: [internetowe dane i okładki 0.5](docs/ROADMAP_V05_GAME_METADATA_PL.md).

## Poprawka 0.3.4 — CRC oficjalnego KELF w porównaniu z pamięcią EE

**Nowe ustalenie:** każdy instalator 0.1–0.3.3 zawierał ten sam `EXECUTE.ELF` o długości dokładnie `2026464` bajty, SHA256 `b335a5010adc94635caf735b33229ce377f146f9c256974cc7fd2ebf38684b49`, CRC32 `60A08352`. Wersje 0.3.2 i 0.3.3 podawały natomiast w **czasie działania na konsoli** inne wartości *KELF EXPECT* (`CE2A17DF`, `187F903D`). Oznacza to, że wzorzec widziany w EE RAM lub algorytm weryfikacji odbiega od oryginalnego pliku. To nie jest dowód na zmianę KELF na HDD.

Oryginalny plik ma również długi fragment zer, obejmujący offset `000EC7E0`, przy którym zawartość obu buforów różni się 8 bajtami. Sam ten offset nie stanowi dowodu, że XMB zmienia dane na HDD.

**SQUARE w wersji 0.3.4** wypisuje nawet przy poprawnym PASS:
- `KELF PINNED: CRC=60A08352 SIZE=2026464` — CRC z oficjalnej paczki, znany w czasie kompilacji;
- `KELF EE ENTRY` — CRC wbudowanego KELF na samym początku `main()`, przed ekranem i inicjalizacją sterowników;
- `KELF EE INIT` — CRC po uruchomieniu modułów oraz pada;
- `KELF EE NOW` — CRC bezpośrednio przed SQUARE;
- `KELF EE CURRENT` (przy FAIL) — CRC ponownie zmierzone podczas diagnostyki KELF i porównane do pliku na HDD.

Jeżeli wynik `KELF EE ENTRY` różni się od `60A08352`, wzorzec odbiega od pliku źródłowego jeszcze przed inicjalizacją sterowników. Jeżeli dopiero późniejszy pomiar jest różny, wskazuje to na modyfikację w RAM podczas działania. Żaden z tych pomiarów nie zmienia KELF ani partycji.

**Testowy ELF:** uruchom wyłącznie SQUARE. Nie używaj X ani TRIANGLE; rygorystyczne warunki przed zapisem APA pozostają niezmienione.

## Poprawka 0.3.3 — ustalenie źródła różnicy KELF

**Wynik sprzętowy Killzone (0.3.2):**

```text
DIAG: EXECUTE.ELF CRC MISMATCH
KELF EXPECT: SIZE=2026464 CRC=CE2A17DF
KELF ACTUAL: SIZE=2026464 CRC=0E05ED0B
```

Killzone **uruchamia się prawidłowo z XMB**, co potwierdza działanie łańcucha XMB → OSDMenu → Neutrino → ISO, ale nie jest kryptograficznym dowodem prawidłowości KELF. Jednakowe rozmiary i różne CRC oznaczają różną odczytaną zawartość, niekoniecznie uszkodzenie.

Nowe SQUARE wykonuje **dwa niezależne odczyty tylko do odczytu**, ponownie otwierając `pfs0:/EXECUTE.ELF` za każdym razem. Raportuje `KELF READ2: SIZE=... CRC=...` oraz `KELF REPEAT: STABLE` lub `UNSTABLE`. Dodatkowo `KELF DIFF: OFFSET=... BYTES=...` pokazuje pierwszy różniący się bajt i łączną liczbę różniących się bajtów. Limit skanowania pliku to 16 MiB; brak swobodnego zapisu, usuwania czy zamiany KELF.

**Interpretacja:**
- Te same CRC w obu odczytach: stabilna różnica względem wzorca. Możliwy inny podpisany KELF lub jego modyfikacja, ale nie można tego ustalić wyłącznie z CRC.
- Dwa różne CRC: możliwy problem ze sterownikiem lub stabilnością odczytu. Nie wolno uznać zgodności pliku.
- Błąd drugiego odczytu: osobny komunikat `KELF REPEAT: READ ERROR`.

Nie zmieniono `sg_verify_mounted()` ani mechanizmu rejestracji nagłówków APA. Rygorystyczny warunek identyczności KELF pozostaje. **To eksperymentalny ELF: na konsoli testujemy tylko SQUARE, bez X i TRIANGLE.**

## Poprawka 0.3.2 — dokładna diagnostyka podpisanego KELF

**Wynik na sprzęcie:** Skrót Killzone otwiera grę z XMB, a SQUARE w 0.3.1 raportuje `DIAG: EXECUTE.ELF MISSING/DIFFERENT` i `FAIL -61`. Sam wynik porównania bajtów nie oznacza jeszcze, że instalowany wcześniej, podpisany KELF jest niesprawny.

Nowa diagnostyka uruchamiana **wyłącznie przez SQUARE** rozróżnia:

- `EXECUTE.ELF MISSING (DIR VERIFIED)` — katalog odczytano do końca, a pliku nie znaleziono;
- `DIRECTORY READ ERROR`, `FILE OPEN ERROR`, `FILE READ ERROR` — problemy z odczytem, nie udajemy że plik nie istnieje;
- `SIZE MISMATCH` — rozmiar pliku jest inny niż wzorca z oficjalnego wydania 1.2;
- `CRC MISMATCH` — rozmiar jest taki sam, ale zawartość jest inna.

Ekran drukuje `KELF EXPECT: SIZE=... CRC=...` i przy udanym odczycie `KELF ACTUAL: SIZE=... CRC=...`. To pozwoli porównać wersje bez kopiowania pliku na USB, bez formatu i bez modyfikacji APA/PFS.

**Celowo pozostawiono surową kontrolę identyczności `EXECUTE.ELF` w funkcji instalacyjnej `sg_verify_mounted()`.** Inny, potencjalnie działający KELF nadal powoduje `FAIL -61` przy rygorystycznym porównaniu, ale SQUARE jasno opisze go jako możliwy inny wariant KELF, a nie dowiedzione uszkodzenie. Nie oznacza to automatycznego potwierdzenia jego podpisu ani zgodności na innych konsolach.

Testy komputerowe weryfikują wszystkie przypadki, także częściowe odczyty. **0.3.2 nie została jeszcze przetestowana na konsoli. Testuj na Killzone tylko SQUARE.**

## Poprawka 0.3.1 — diagnostyka istniejących skrótów (Killzone -61)

Wersja 0.1 i wersja 0.3 mają identyczny generator BOOT.CNF oraz identyczny rygorystyczny mechanizm sprawdzania SHORTCUT.ID/CRC. W związku z tym wynik FAIL -61 po prawidłowym uruchomieniu Killzone z XMB nie dowodzi uszkodzenia gry.

1. **SQUARE** sprawdza partycję tylko do odczytu, najpierw z aktualnie wybranym językiem.
2. Gdy kontrola daje -61, próbuje również **drugiego języka** bez zmieniania plików. **PASS (6)** = skrót zainstalowany SYSTEM, **PASS (7)** = skrót zainstalowany ENGLISH. Przy potrzebie dostosowania ustawień należy użyć SELECT, nie reinstalować gry.
3. Jeżeli oba języki nie przechodzą, ekran SQUARE wyświetla osobne komunikaty DIAG dla BOOT.ELF, EXECUTE.ELF, BOOT.CNF, EXECUTE.CNF, res/info.sys, SHORTCUT.ID i okładek PNG8.
4. Kontrola uwzględnia sumy CRC i rozmiary z SHORTCUT.ID, zapisany Game ID/nazwę ISO oraz tryb języka.
5. Wykorzystuje **wyłącznie montowanie PFS READ ONLY**. Działający Killzone i wydanie PDIM HDD 1.2 pozostają nietknięte.

Ta wersja ma jeszcze status **TEST BUILD**: pierwszą próbę wykonaj wyłącznie przyciskiem SQUARE. Nie używaj X ani TRIANGLE na konsoli przed analizą wyniku diagnostyki i zabezpieczeniem kopii sektorowej HDD.

## NOWOŚĆ 0.3: ID gier rozpoznawane kilkoma sposobami

**Katalog gier jest ten sam:** `xcontent/ISO` na Sony DVR odpowiada naszemu `dvr_pfs0:/ISO/`. `pfs1:/` wskazuje na **PP.DVRISO**, gdzie są PDIM, ART i Neutrino. Nie tworzymy dodatkowego katalogu ISO i nie przenosimy obrazów.

**Kolejność rozpoznawania Game ID:**

1. Dokładna nazwa ISO w `PP.DVRISO/COVERS.IDX` (sprawdzone na konsoli).
2. `PP.DVRISO/COVERS.BAK`, jeżeli główny indeks nie zawiera gry.
3. `PP.DVRISO/COVER_SCAN.LOG`, jeżeli nie ma jej w obu indeksach.
4. Jeżeli nie mamy ID, **SQUARE** próbuje odczytać je z aktualnego ISO.

Skaner ISO obsługuje **2048-bajtowe ISO9660**, **2352-bajtowe sektory Mode1/Mode2**, szuka `SYSTEM.CNF` i `BOOT2` albo jednoznacznego identyfikatora w nazwie pliku wykonywalnego. Wszystko wykorzystuje sprawdzone funkcje rozpoznawania ID z PDIM. Jeśli odczyt losowego sektora nie działa, próbuje ograniczonego **odczytu sekwencyjnego** bez `fileXioLseek`.

**Wyniki SQUARE:**

- `PASS (1)` — istniejący skrót i ID potwierdzone w ISO.
- `PASS (2)` — istniejący skrót, ID z indeksu, brak ID wewnątrz ISO.
- `PASS (3)` — nowa partycja może być przygotowana, ID z indeksu.
- `PASS (4)` — istniejący skrót, odczyt sektorów DVR niedostępny, zaufano indeksowi.
- `PASS (5)` — nowy skrót, odczyt sektorów DVR niedostępny, zaufano indeksowi.
- `FAIL -62` — obraz ISO nie daje się nawet otworzyć albo ID znalezione tylko w ISO nie może być ponownie potwierdzone.
- `FAIL -63` — wykryto inne Game ID niż w indeksie.

To **naprawa ogólna, nie wyjątek dla Killzone lub BLACK**. Istniejące gry, okładki i skróty pozostają nietknięte. W przypadku braku ID nadal nie zgadujemy go z nazwy pliku.

**Wersja 0.3 ma na razie tylko testy komputerowe. Przetestuj SQUARE na Killzone, BLACK i kilku innych grach przed korzystaniem z zapisu X lub TRIANGLE.**

## Poprawka 0.2.1 — Killzone i zapasowe rozpoznawanie ID

Instalator **nadal pobiera ID przede wszystkim z `PP.DVRISO/COVERS.IDX`**, tak jak działająca wersja 0.1. Okładka ma nazwę `PP.DVRISO/ART/<Game_ID>_COV.png`. Dodatkowe rozpoznawanie ID wewnątrz ISO działa jako kontrola, opartą na tych samych parserach `SYSTEM.CNF` i plików wykonywalnych, z których korzysta PDIM.

- **PASS (1)** — istniejący skrót został zweryfikowany, a Game ID jest zgodne z ISO.
- **PASS (2)** — istniejący skrót jest poprawny, ale ISO nie ujawniło ID: użyto `COVERS.IDX`.
- **PASS (3)** — można utworzyć nowy skrót, ISO nie ujawniło ID: użyto `COVERS.IDX`, okładka przeszła kontrolę.
- **FAIL -63** — wewnątrz ISO wykryto **inne** Game ID niż w indeksie.
- **FAIL -62** — rzeczywisty problem z odczytem obrazu ISO. Takiej sytuacji nie traktujemy jak nierozpoznanego ID.

Poprzedni FAIL -62 dla Killzone mógł oznaczać brak możliwości rozpoznania ID, a nie nieprawidłową grę. W 0.2.1 te sytuacje są rozdzielone i dodano testy regresji.

**0.2.1 ma PASS kompilacji i testów hostowych, ale nie została jeszcze sprawdzona na DESR-7000.** Zacznij od SQUARE dla istniejącego Killzone, bez używania opcji zapisu X lub TRIANGLE.

## Co poprawiono względem v0.1?

1. Instalator próbuje dodatkowo odczytać **Game ID z wnętrza ISO**. Jeśli wykryje inne ID niż w indeksie, blokuje działanie. Gdy ID nie da się rozpoznać, wykorzystuje sprawdzony wpis z `COVERS.IDX`.
2. Odrzuca niebezpieczne nazwy ISO, których Neutrino FIX95 nie obsługuje, oraz kolizje nazw partycji dwóch gier.
3. Przed utworzeniem nowej partycji w pełni dekoduje obraz PNG i sprawdza, czy jest to poprawna okładka 140×200.
4. Istniejące partycje z inną zawartością nadal **nigdy nie są automatycznie nadpisywane ani formatowane**. Nagłówek XMB jest zapisywany na końcu, po weryfikacji plików.

## Bezpieczeństwo

**Operacje APA mogą uszkodzić system i dane na HDD konsoli Sony PSX.** Wymagana jest pełna, sprawdzona i możliwa do odtworzenia **kopia sektorowa całego dysku**. Wersja 0.4 przeszła na fizycznym DESR-7000 test SQUARE + utworzenie skrótu + start z XMB dla trzech gier; szersza kompatybilność nadal nie jest gwarantowana. Nie twórz, nie kasuj i nie formatuj obcych partycji. Nie ma automatycznej naprawy nieudanej instalacji.

Wersja 0.2 nie zawiera jeszcze pobierania metadanych, opisów i screenshotów z PSXDatacenter. Pliki `info.sys` tworzy z nazwy ISO i Game ID, a grafiki PNG8 generuje z istniejącej okładki PDIM. Tę funkcję rozszerzymy osobno.

**Oficjalne wydanie PDIM 1.2 oraz istniejące skróty ICO/Killzone pozostają bez zmian.**
