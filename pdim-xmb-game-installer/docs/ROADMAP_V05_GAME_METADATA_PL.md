# PDIM XMB GAME INSTALLER 0.5 — metadane i grafiki z internetu (plan)

**Stan (2026-12-02):** plan następnego etapu, **nie implementacja**. Wersja 0.4 osiągnęła **HARDWARE PASS dla nowego skrótu XMB na trzech grach (BLACK, Killzone, Cold Fear): SQUARE przed/po, widoczność w XMB, uruchomienie z XMB — 3/3**. Tym samym można rozpocząć etap 0.5 na osobnej gałęzi, pozostawiając 0.4 i oficjalny PDIM 1.2 HDD/USB bez zmian. Nie oznacza to jeszcze testu metadanych czy okładek pobieranych przez instalator. [Wyniki 0.4](TEST_V04_NEW_SHORTCUT_PL.md).

## Cel użytkowy

Docelowo **całość działa z poziomu XMB GAME INSTALLER 0.5 bez konieczności wcześniejszego uruchamiania PDIM 1.2**: dla wybranej gry można wywołać `DOWNLOAD GAME INFO + MISSING ART` (proponowany nowy przycisk R1), a przed instalacją skrótu wyświetlany jest podgląd danych. Pobieranie i zapisy PFS są osobnym, bezpiecznym etapem; nie wywołują automatycznie nowego zapisu APA ani rejestracji XMB. Wewnętrznie należy użyć przetestowanego stosu HTTPS PDIM 1.2, nie powielać implementacji TLS. Wersja początkowa może oferować ręczne żądanie pobrania; później opcjonalnie pobieranie braków na żądanie instalacji po potwierdzeniu.

Po wskazaniu gry ISO instalator rozpoznaje jej rzeczywisty Game ID, np. `SCUS_974.02`, który służy zarówno do pobierania danych, jak i do jednoznacznego nazwania nowej partycji XMB (`PP.SCUS97402`), i zamiast wyświetlać wyłącznie nazwę ISO może pokazać:
- oficjalny tytuł, Game ID, region;
- wydawcę, producenta, gatunek, datę wydania;
- opcjonalnie języki, liczbę graczy i krótką informację o grze;
- okładkę i dodatkowe grafiki podglądowe, jeśli dostępne.

Przykład: `SCUS_974.02` -> `SCUS-97402` -> wpis Killzone w PSXDatacenter. Nie należy zgadywać regionu lub gry na podstawie samego tytułu ISO. Zapisany identyfikator musi być zgodny z rozpoznanym ISO; rozbieżność blokuje przypisanie metadanych.

## Architektura wdrożenia

1. **Indeks serial -> rekord:** eksperymentalny parser/konwerter na PC/CI buduje weryfikowalny katalog na podstawie publicznych stron PSXDatacenter, z odnośnikiem i atrybucją źródła. Nie zakładać istnienia oficjalnego API JSON ani nie traktować nieznanej strony jako trwałego API. Sprawdzić warunki użycia i obciążenie serwisu; buforować, nie odpytywać go z osobna dla każdego kliknięcia na konsoli.
2. **Bezpieczny transport HTTPS:** wykorzystać rozwiązanie z PDIM 1.2, które już pobiera okładki przez HTTPS (wolfSSL, zaufany czas TXRyan/entropia, ograniczenia długości i timeouty). W pierwszej kolejności pobierać mały, *własny, zweryfikowany manifest*, nie wykonywać na DESR ogólnego parsera HTML. Alternatywny prototyp może generować dane offline na PC i przenosić je do `PP.DVRISO`.
3. **Cache poza ISO:** `PP.DVRISO/GAME_DATA/<GAME_ID>.TXT` (ustalony, wersjonowany format ASCII/UTF-8 z limitami pól) oraz obecne `PP.DVRISO/ART/<GAME_ID>_COV.png`. Zapis do PFS wyłącznie przez osobny bezpieczny etap pobierania; XMB installer czyta wspólne dane w trybie read-only. Nie tworzyć nowych partycji w czasie pobierania.
4. **Mapowanie do XMB:** `res/info.sys` ma zachować istniejące, sprawdzone klucze i format; nowe wartości (title, developer_id, publisher_id, release_date, genre) walidować, przycinać i adaptować do wymagań XMB. Opis i screenshoty mogą pozostać lokalne jako podgląd, jeśli XMB nie obsłuży ich w `info.sys`. Nigdy nie dopisywać nieznanych pól do nagłówków PPAA.
5. **Grafiki:** obecna okładka PDIM 140x200 służy dalej jako źródło sprawdzonego konwertera PNG8 na 140x200 i 74x108 do `res/jkt_001.png`, `res/jkt_002.png`. Przy braku okładki pobrać ją **raz** przez istniejącą ścieżkę PDIM 1.2 HTTPS; nowe źródło okładek wybrać dopiero po osobnej walidacji formatu oraz licencji. Screenshoty i większe skany mają osobny limit i nie są wymagane do instalacji skrótu.

## Kolejność faz 0.5

1. **M1 — tylko dane, bez nowych zapisów APA:** utworzenie offline katalogu dla kilku seriali (USA/PAL/Japan), parser z testami oraz podgląd w odrębnym prototypie; potwierdzić zgodność Game ID i kodowania.
2. **M2 — HTTPS + cache na PP.DVRISO:** integracja z działającą biblioteką PDIM 1.2, limit rozmiarów i prób, pobranie tymczasowe + weryfikacja + atomowe zastąpienie tylko docelowego pliku cache; test przerwanego transferu, 404, braku sieci, błędnego JSON/tekstu, złego ID.
3. **M3 — dane w nowym skrócie XMB:** odczyt cache przez instalator bez zapisu, ostrożne mapowanie `info.sys` i PNG8; porównanie atrybutów w XMB przed/po na nowej testowej grze.
4. **M4 — opcjonalne screenshoty/opisy:** poza krytyczną ścieżką instalacji skrótu; status brakujących danych nigdy nie wywołuje formatu/ponownego tworzenia partycji.

## Odporność

- Przy braku internetu, błędzie TLS, braku rekordu, niezgodnym ID albo uszkodzonej okładce **fallback na lokalne dane z 0.4** (o ile poprawna okładka jest już w ART). Jeśli brak jakiejkolwiek poprawnej okładki, instalacja nowej partycji pozostaje zablokowana do czasu pozyskania i walidacji grafiki. Istniejące skróty oraz działanie gry nie zależą od serwera.
- Ograniczyć łączną wielkość manifestu, rozmiary pól, liczbę rekordów, redirecty, czas pobierania i ilość danych PNG. Każdy pobrany format i ID muszą przejść walidację, a dane nie mogą ingerować w ścieżki dyskowe, CNF ani sektory APA.
- Zatwierdzanie instalacji nowej partycji pozostaje oddzielne od pobierania danych.
- Nie obiecywać funkcjonalności serwisu PSXDatacenter, dla której nie potwierdzono stabilnego interfejsu lub warunków użycia; zachować link źródłowy i atrybucję.

## Referencje

- PSXDatacenter: `https://psxdatacenter.com/psx2/PSX%202%20Datacenter%20site.html` (pola danych i zakres katalogu).
- Przykładowy sprawdzony wpis: `https://psxdatacenter.com/psx2/games2/SCUS-97402.html` (Killzone).
- Alternatywna strukturalna baza seriali: `https://github.com/niemasd/GameDB-PS2` (sprawdzić licencje i aktualność danych).
