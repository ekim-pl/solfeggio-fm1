# SOL-1 • tryby pracy i próba obciążeniowa

Pełny firmware sprawdzono w emulatorze. Na FM-1 z pamięcią B36014
uruchomiono silnik F32 w RAM. W obu próbach zgadzały się sumy kontrolne
800 bloków. Czasy w trybie serwisowym przekroczyły 4,64 ms. Pomiar
w normalnym trybie pracy pozostaje otwarty. [Wyniki prób](bench/README.md).
Przed instalacją trzeba potwierdzić możliwość odzyskania urządzenia
także w razie awarii aplikacji.

## Opcjonalny podgląd Big Screen

W kompilacji deweloperskiej SOL-1 naciśnij EDIT i obróć K3 w prawo.
Po pojawieniu się READY otwórz [FM-1 Big Screen](https://github.com/pfkellogg/fm1-big-screen)
i wybierz port SOL-1 FM-1. Jeśli aplikacja była już otwarta, połącz
port ponownie. LIVE oznacza, że odbiorca poprosił o obraz. Podgląd
obejmuje też ekran DEVICE INFO. Żądania zdalnego sterowania są ignorowane.

K3 w lewo wyłącza transmisję. Ostatni obraz może pozostać w oknie.
Po odłączeniu USB lub 6 sekundach bez żądań stan wraca do READY.
Po restarcie podgląd jest wyłączony. SAVE zachowuje jedynie K1 i K2.
GLO obsługuje Studio Link niezależnie od podglądu. Jeśli program blokuje
port MIDI, rozłącz go przed otwarciem drugiego klienta.

![GLOBAL z aktywnym podglądem](images/big-screen.png)

[Próba fizyczna](bench/README.md#big-screen-over-physical-usb-midi)
objęła transport USB i odtworzenie zapisu dekoderem wersji 1.4.2.
Pełna aplikacja okienkowa i klient Android wymagają osobnych prób.

## Obsługa bez Studio

Po włączeniu urządzenie pozostaje w ciszy. Link jest wyłączony. Przyciskami
białych klawiszy wybierz warstwy, a następnie naciśnij ARP. K1 wybiera tryb.

| Tryb | Działanie |
|---|---|
| Classic | Zachowuje dotychczasową modulację głośności i ustawienia wysokości. |
| Drone | Utrzymuje stałą wysokość i panoramę. Zapamiętuje ustawienia modulacji na czas powrotu do innego trybu. |
| Evolve | Płynnie zmienia głośność i panoramę każdej warstwy w powtarzalnym cyklu. |
| Random | Wyznacza kolejne położenia i poziomy z ziarna każdej warstwy. Ten sam zestaw ustawień daje po uruchomieniu tę samą sekwencję. |

![Drone](images/drone.png) ![Evolve](images/evolve.png) ![Random](images/random.png)

- **K2** ustawia głębokość ruchu. Przy pierwszym przejściu do Evolve albo Random z zerową wartością ustawia się 45. Możesz potem ustawić zero.
- **K3** zmienia szybkość. Zakres od 0 do 100 odpowiada okresowi od około 100 do 4,76 sekundy.
- **SELECT** wybiera warstwę. **K4** zmienia jej ziarno, a **REC** wybiera kolejne. W Random działa to również przy wyłączonej modulacji wysokości.
- **LFO → K1** ustawia środek panoramy dla warstwy. Przy skrajnej panoramie dźwięk pozostaje po jednej stronie. Środek daje największy zakres ruchu.
- **HOME** otwiera mikser, **PLAY** rozpoczyna i zatrzymuje sesję. Gwiazdka obok trybu sygnalizuje niezapisane zmiany. Zmiana trybu nie przedłuża sesji.
- **PRESET** wybiera slot. Po zatrzymaniu odtwarzania zapisz scenę przez **SAVE** do U1–U32. Ponowne SAVE w ciągu 3 sekund potwierdza nadpisanie.

Bank fabryczny jest tylko do odczytu. F1–F9 to pojedyncze tony Classic,
F10–F18 pokazują Drone, F19–F27 Evolve, a F28–F31 Random. F32 włącza
wszystkie warstwy i obciąża silnik. Przed PLAY zmniejsz MASTER.

## Diagnostyka bez komputera

Naciśnij SEQ raz, aby zobaczyć obciążenie i liczniki błędów. Drugie
naciśnięcie wyświetli DEVICE INFO z identyfikatorem pakietu, numerem
kompilacji, kodem JEDEC i liczbą bloków od ostatniego PLAY. Kolejne SEQ
lub HOME przywraca mikser. Link może pozostać wyłączony.

Na ekranie SEQ obróć SELECT o jeden krok w prawo, żeby zobaczyć **LAST PLAY**.
Kolejny krok otwiera **FX PEAKS**. Obrót w lewo wraca do poprzedniego widoku.
SEQ z każdego z tych ekranów przechodzi do DEVICE INFO.

![Ostatnie odtwarzanie](images/last-play.png) ![Czasy bloków](images/fx-peaks.png)

**LAST PLAY** liczy czas i bloki od rozpoczęcia odtwarzania. STOP zachowuje
wyniki w RAM. Następne PLAY, restart lub awaryjne wyciszenie je kasują.

| Wskaźnik | Co oznacza |
|---|---|
| 9 LAYERS | Bloki, w których każda z dziewięciu warstw miała dodatni poziom. |
| ALL FX | Bloki, w których szum, delay i pogłos były ustawione powyżej zera. |
| USB CAPTURE | Bloki, podczas których komputer włączył odbiór USB Audio. |
| LINK ON | Bloki z włączonym lokalnie Linkiem. |
| V2 RECENT | Bloki z aktywnym Linkiem i poprawnym odczytem lub zapisem sceny v2 w ostatnich 172 blokach, czyli około sekundzie. |
| XRUNS, USB IN ERR, USB OUT ERR | Przyrosty liczników błędów w tej sesji. Na pierwszym ekranie SEQ widać liczniki od uruchomienia. |

**FX PEAKS** pokazuje najdłuższy czas renderowania bloku dla każdej kombinacji
ustawień. N oznacza szum, D delay, R pogłos. DRY oznacza trzy poziomy równe
zeru. Kreski oznaczają brak pomiaru. W czasie jednego odtwarzania można
kolejno zwiększyć LFO → K4, FX → K1 i FX → K3, a następnie wrócić do SEQ.
Bufory delayu i pogłosu pracują też przy zerowym poziomie efektu. Wynik
opisuje cały blok przy danym ustawieniu. Próg 4640 µs jest sprawdzany przed
zaokrągleniem czasu w górę. Przekroczenia są wyróżnione kolorem.

Wiersze BANK i PREFS sygnalizują osobno blokadę zapisu scen i ustawień.
READ ONLY chroni nierozpoznane dane. UNLOCKED oznacza brak tej blokady.
Wynik konkretnej operacji zapisu sprawdzaj po SAVE. Symulator komputerowy
pokazuje HOST zamiast kodu pamięci.

![Emulacja P25Q80](images/p25q80.png) ![Emulacja UC25HQ80](images/uc25hq80.png)

## Integracja opcjonalna

W pełnym Studio włącz Stereo effects i wybierz tryb. Presety zapisują go
razem z ustawieniami efektów. Podłączając urządzenie, ręcznie włącz GLO.
W Studio wybierz SOL-1 → Connect i wykonaj odczyt lub wysyłkę. Dopiero
wtedy można włączyć Live Sync. Wyłączenie Link pozostawia transport aktywny.

Aby pobrać raport, po Connect zostaw Live Sync wyłączony i wybierz
**Download diagnostics**. Nie trzeba wysyłać ani wczytywać miksu. Zapisz JSON
przed próbą i po niej, zanim ponownie włączysz PLAY. Po teście z Live Sync
wyłącz samą synchronizację, pobierz raport i dopiero wtedy wyłącz Link.
Starszy firmware może nie odpowiedzieć. Plik nie zawiera numeru seryjnego,
więc osobno zapisz oznaczenie stanowiska. Pole `source: target` obejmuje
również emulator. W próbie bez USB wystarczy spisać dane z panelu.

**Download session report** pobiera oddzielny raport ostatniego PLAY.
W próbie samodzielnej możesz włączyć Link dopiero po zatrzymaniu i wtedy
pobrać wynik. W raporcie po naturalnym zakończeniu sesji 30 min oczekuj
`timerEnded` równego true, 79 380 000 ramek i 310 079 bloków. Ostatni blok
zawiera tylko 32 aktywne ramki. Przy pełnej próbie F32 porównaj
`nineLayerBlocks`, `allFxBlocks` i `captureBlocks` z `activeBlocks`.
`recentSceneBlocks` pozwala wykryć dłuższe przerwy w ruchu v2. Samo
zapytanie o raport nie zwiększa tego licznika. Ruch v2 może pochodzić
również z innego klienta. Potwierdź stan Live Sync w Studio i sprawdź
nagranie na komputerze. Raport z `saturated` równym true jest niepełny.

Przed zmianą wersji wykonaj kopię banku. Nowy kod czyta starsze sceny.
Starsze wersje firmware i Studio nie obsługują nowych trybów. Powrót do
starszego firmware z nowymi scenami może zablokować zapis całego banku.
Plik .solbank nie zawiera oryginalnego firmware ani kalibracji sprzętu.

## Próba obciążeniowa po przygotowaniu sprzętu

1. Zanotuj rewizję płytki, oznaczenie flash, identyfikator kompilacji i wersję Studio. Przejdź do SEQ i zapisz początkowe liczniki XRUNS oraz USB.
2. Przy zatrzymanym odtwarzaniu wybierz PRESET → F32 → SEL. Wybranie sceny przy niezapisanej edycji wymaga drugiego SEL. Wcześniej zachowaj własną scenę.
3. Naciśnij ENV. Ustaw K1 na 30 minut i K2 na 5 sekund. Uruchom PLAY, następnie SEQ. Pozostaw ekran otwarty. Nie naciskaj SAVE.
4. Najpierw wykonaj próbę samodzielną. Następnie powtórz ją z aktywnym USB Audio i Live Sync. Przed PLAY rozpocznij odbiór USB Audio, wybierz Read from FM-1 i włącz Live Sync.
5. Odczytaj wyniki po zatrzymaniu. PEAK US i liczba bloków od 4640 µs zerują się przy kolejnym PLAY. XRUNS i liczniki USB są liczone od uruchomienia urządzenia. Porównaj ich przyrosty.
6. Powtórz próbę na drugiej rewizji. Oczekiwany wynik to brak przekroczeń progu, brak nowych XRUNS i przerw USB oraz całkowita cisza po zakończeniu sesji. Zapisz także wynik odsłuchu i ewentualne problemy z obsługą panelu.

![Dziewięć warstw](images/nine.png) ![Monitor emulatora](images/monitor.png)

Powyższe zrzuty pochodzą z krótkiej próby emulatora. Wynik sprzętowy jest nadal otwarty.
