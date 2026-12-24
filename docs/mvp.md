# SOL-1 0.1.0-mvp • pierwsza wersja testowa

**FM-1 · kompilacja 8A30C319 · produkt FM-1_52700**
To prywatna wersja do prób na sprzęcie. Przed instalacją na innym egzemplarzu
sprawdź układ pamięci, wykonaj pełną kopię i przygotuj sposób powrotu do niej.
Nie instaluj plików z katalogu bench. To programy diagnostyczne do RAM.

Na testowym egzemplarzu B36014 potwierdzono dwa uruchomienia wersji 0.1,
domyślną ciszę na USB i powrót do trybu serwisowego. Pozostał fabryczny
bootloader. Po instalacji zmieniło się 100 sektorów aplikacji. Pierwszy
start wyczyścił także dwa sektory robocze aktualizatora. Pozostałe obszary
pamięci były zgodne z kopią sprzed instalacji.

## Pierwsze uruchomienie

1. Ustaw MASTER nisko. Po starcie urządzenie czeka w ciszy. Na pustym banku
   wybrana jest warstwa 528 Hz. Naciśnij PLAY, stopniowo zwiększ MASTER.
2. Białe klawisze C4–D5 włączają i wyłączają warstwy. SELECT zmienia
   zaznaczenie. K1 ustawia poziom, K2 odchylenie wysokości, K3 odstęp
   zmian, K4 ziarno. HOME przywraca mikser.
3. ARP otwiera cztery tryby. K1 wybiera Classic, Drone, Evolve lub Random.
   FX i LFO otwierają ustawienia efektów. ENV pozwala przed PLAY ustawić
   długość sesji i czas wyciszenia.
4. Zatrzymaj PLAY. PRESET wybiera miejsce docelowe. Zapisz scenę przyciskiem
   SAVE w pozycji U1–U32. Ponowne SAVE w ciągu 3 sekund potwierdza nadpisanie.
   SEL ładuje wybraną scenę. F1–F32 są tylko do odczytu. F32 jest próbą obciążenia.
5. Dwukrotnie naciśnij SEQ z miksera, aby sprawdzić wersję, kompilację i stan
   zapisów. Jeśli widzisz READ ONLY, zachowaj kopię i sprawdź układ pamięci.

## Połączenia są opcjonalne

- Bez komputera działają lokalny panel, banki, efekty i sesje.
- GLO włącza Studio Link. Po połączeniu najpierw użyj Read w Studio.
  Live Sync wymaga osobnego włączenia. Link umożliwia klientom SysEx
  odczyt banku i zmianę bieżącej sceny. Wyłącz go po zakończeniu.
- EDIT → K3 w prawo zezwala na podgląd w Big Screen. READY oznacza
  oczekiwanie, LIVE aktywne żądania. K3 w lewo wyłącza transmisję.
  Jeśli port jest zajęty przez inny program, rozłącz go.
- Obie funkcje startują wyłączone. Standardowe MIDI CC ma osobny
  przełącznik EDIT → K2. Jest domyślnie włączone.

## Granice wersji 0.1

Przeniesiono zapisy do trzech par sektorów od 0xC8000 do 0xCDFFF.
Na badanym egzemplarzu były puste. Program nie importuje automatycznie
danych z adresów używanych w poprzednich prototypach. Przy przejściu
z nich zachowaj bank przez Studio. Plik .solbank nie jest kopią całego FM-1.

Odbiór 0.1 obejmuje uruchomienie, testy w emulatorze, zgodność protokołów,
pomiary w RAM i powtarzalność pakietu. Do wydania publicznego pozostają
odsłuch analogowy, fizyczna obsługa i trwałość zapisów, długi test pełnej
aplikacji na obu rewizjach, odtworzenie kopii, zgodność klientów Big Screen
i przegląd licencji oraz identyfikatora. Słownik czytnika ekranu nie został
opublikowany. Pakiet nie zawiera kopii użytkownika ani programu instalującego.

[Obsługa i diagnoza](tryby.md) · [Pomiary](bench/README.md) ·
[Sprzęt i odzyskiwanie](hardware.md) · [Testy](verification.md)
