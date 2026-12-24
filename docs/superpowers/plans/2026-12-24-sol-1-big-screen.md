# SOL-1 • opcjonalny podgląd w Big Screen

**Stan 24.12.2026** — plan i pomiar zasobów. Obecny SOL-1 nie wysyła ekranu.
Przyjmuję jako klienta [FM‑1 Big Screen autorstwa pfkellogg](https://github.com/pfkellogg/fm1-big-screen).
Projekt opisuje obsługę natywnego protokołu fm1-base od wersji 1.3.17
na komputerze i 1.6.7 na Androidzie. Zgodność z SOL-1 wymaga prób z klientami.

## Doświadczenie użytkownika

Po uruchomieniu instrument gra lokalnie po PLAY. W EDIT → GLOBAL użytkownik
przekręca K3 w prawo, żeby zezwolić na podgląd przez USB, i uruchamia Big Screen.
K3 w lewo natychmiast wyłącza transmisję. GLOBAL pokazuje OFF, READY (zgoda,
brak odbiorcy) lub LIVE (aktywne żądania). Zgoda wygasa po restarcie i nie
trafia do SAVE. Odłączenie lub brak sygnału przez 6 s kończy sesję i przywraca
READY, bez zmiany sceny, timera czy PLAY. GLO nadal przełącza wyłącznie Studio Link.

| Studio Link | Big Screen | Oczekiwany zakres |
|---|---|---|
| OFF | OFF | Instrument lokalny, oba protokoły aplikacji milczą |
| OFF | ON | Sam ekran w Big Screen, bez Studio, bez odczytu sceny przez Link |
| ON | OFF | Dotychczasowy Link v2, bez transmisji ekranu |
| ON | ON | Oba protokoły, jeśli system udostępnia port obu klientom |

Podgląd obejmuje widoczne na LCD informacje, również DEVICE INFO. Opisać to
przed włączeniem. Osobne ustawienie MIDI CC zachowuje dotychczasowe działanie.
W pierwszej wersji nie udostępniamy sterowania panelem, stanu wewnętrznego,
przechwytywania MIDI, strumienia audio ani dodatkowych usług sieciowych.

## Rozpoznanie i budżet

- [x] Sprawdzić [protokół fm1-base](../../../base/device/mirror.c)
  i [obsługę żądań przed app_sysex](../../../base/device/main_fm1.c).
  Wersja 6701f09 z BSP c29b169 łączy podgląd z emulacją wejść w osobnym
  handlerze. Dotychczasowe usuwanie remote_frame w app/tools/panel.py
  nie obejmuje mirror_remote.
- [x] Zbudować poza drzewem roboczym wariant porównawczy z FM1B_MIRROR=1
  na e239500. Nie był instalowany. Wariant przeszedł dawną kontrolę IR.
  W 8f0154e dodano blokadę w app/app.h i drugą kontrolę w tests/panel_target.py.
  Sprawdzono odmowę budowania i odrzucenie zachowanego IR wariantu porównawczego.

| Bajty na FM-1 | SOL-1 | Pełny mirror platformy | Przyrost |
|---|---:|---:|---:|
| Kod aplikacji | 108184 | 112380 | 4196 |
| Dane i BSS | 29476 | 35356 | 5880 |
| Pula | 122196 | 131996 | 9800 |
| Stos główny, szacunek statyczny | 14664 | 14688 | 24 |
| Stos przerwań, szacunek statyczny | 1252 | 1432 | 180 |

To pomiar kompilacji pełnej funkcji platformy. Powtórzyć dla wersji
tylko do odczytu. Koszt czasowy i przepustowość pozostają do zmierzenia.

## B1 • protokół i granica dostępu

- [ ] Przypiąć wersje klientów i zarejestrować sekwencję połączenia na
  wirtualnym porcie. Zbudować test hosta dla ramek USB MIDI SysEx
  `F0 pack7(00 59 cmd len24 body ~sum8(body)) F7`. Osobno sprawdzić
  długość, sumę, fragmentację, przerwanie ramki i rozdzielenie od Link v2.
- [ ] Przygotować w fm1-base mały wariant tylko do odczytu i przypiąć
  sprawdzony commit w SOL-1. Przed obsługą poleceń sprawdzać lokalną zgodę.
  Dopuszczać wyłącznie 0x50 z operacją 0 (stop), 1 (start lub podtrzymanie)
  albo 2 (pełne odświeżenie). Odpowiedź hello ma pola wersja, aktywność,
  239, 239. Platforma nadaje wersję 5, a od wersji 2 protokół obejmuje
  zdalne sterowanie. Przetestować minimalny wariant hello z wersją 1
  i bez raportów wejść 0x53. Sprawdzić w kliencie odświeżanie i brak
  aktywnych kontrolek. Jeśli potrzebna jest zmiana po stronie klienta,
  uzgodnić ją przed włączeniem funkcji w SOL-1.
- [ ] Wyłączyć kompilację obsługi 0x54 wraz z sesją testową i łączeniem
  zdalnych wejść z panelem. Odrzucać operacje 3 i 4 oraz nieznane wartości,
  wyłączyć 0x55–0x57 i pozostawić blokadę remote_frame. Sprawdzić, że
  zdalne GLO, SAVE, SELECT, PLAY, MASTER i zmiana zgody pozostają niemożliwe
  przy OFF, READY i LIVE. Odrzucone ramki nie przedłużają sesji.
- [ ] Dopiero po testach zezwolić w kompilatorze na rozpoznany wariant
  tylko do odczytu. Zachować odrzucanie zwykłego mirror=true i osobny
  test negatywny dla zmiennej środowiskowej. Sprawdzić IR po optymalizacji,
  brak zmian banku i preferencji oraz zero zapisów przy ruchu podglądu.

## B2 • ekran i obsługa lokalna

- [ ] W app/app.c i app/pages.h dodać K3 w GLOBAL, skrócić odstępy
  czterech wierszy i sprawdzić widoczność stopki SAVE K1 + K2. Przetestować
  przełączenia w tests/panel.txt, także po restarcie i w trakcie PLAY.
- [ ] W app/app.h włączyć APP_REDRAW. Funkcja app_redraw ma ustawiać flagę
  do obsługi w pętli głównej. Wysyłać zmienione prostokąty RGB565 RLE
  (0x51) i wypełnienia (0x52). Zdekodować je na hoście i porównać piksele
  240 × 240 wszystkich 11 stron z tymi samymi klatkami źródłowymi.
- [ ] Przetestować utratę fragmentu, zawinięcie numeru sekwencji,
  odświeżenie i ponowne podłączenie. Po OFF unieważnić kolejkę podglądu,
  zachować odpowiedzi Studio. Na ekranach zapisu i kalibracji sprawdzić
  zgodność obrazu i brak zdalnego potwierdzenia.
- [ ] Zmierzyć opóźnienie obsługi panelu dla MR_PUMP_MS równego 0, 1 i 2
  zamiast domyślnych 150 ms. Przy przeciążeniu odrzucać aktualizacje obrazu,
  oznaczać wiersze do ponowienia i zapewnić pełną odbudowę po ustaniu ruchu.
  Bez pracy kodera w przerwaniu audio i bez dodatkowego pełnego bufora LCD.

## B3 • Studio i wspólny port

- [ ] solfeggio-core pozostaje bez zmian. Nie dodawać ustawienia do sceny
  v2 ani do banku. W solfeggio-studio przetestować ignorowanie obcych
  ramek podczas Read, Send, Live Sync, RUN i transferu banków. W razie
  potrzeby dodać wskazówkę o zajętym porcie w web/Hardware.tsx.
- [ ] Sprawdzić cztery kombinacje z tabeli, obie kolejności uruchamiania
  i zamykania aplikacji na Linux, Windows i macOS, osobno Android przez USB.
  Web Locks między kartami Studio nie rezerwują portu w aplikacji natywnej.
  Przy porcie wyłącznym opisać rozłączenie pierwszego klienta i ponowienie.
  Nie przejmować portu ani nie zmieniać ustawień instrumentu automatycznie.
- [ ] W próbie równoległej sprawdzić poprawność identyfikatorów, brak
  przeplatania bajtów SysEx, zachowanie rewizji przy odczycie, brak
  zagłodzenia odpowiedzi Link i działanie Link OFF przy aktywnym podglądzie.

## B4 • walidacja i wydanie

- [ ] Osobny obraz RAM tylko do testów. Obecny panel.bin zajmuje
  58 748 z 65 536 B sekcji CODE w bench/standalone.ld.
  Przed uruchomieniem sprawdzić mapę, sekcje, stos i limit programu RAM.
  Gdy zabraknie miejsca, rozdzielić próby transportu i obciążenia. Zachować
  wyciszenie DMA i USB oraz kontrolę zegara ALNK. Porównać flash przed i po.
- [ ] Na FM-1 uruchomić Big Screen bez Studio. Sprawdzić 11 stron,
  fizyczne klawisze, enkodery, odłączenie, ponowne połączenie oraz OFF.
  Zapisać wersje klientów, log protokołu bez danych użytkownika, opóźnienia
  i liczbę utraconych oraz naprawionych aktualizacji.
- [ ] Po potwierdzeniu odzyskiwania i uzgodnieniu instalacji zweryfikować
  pełny pakiet na obu rewizjach. Przez minimum 30 minut obciążyć F32,
  wszystkie efekty, USB Audio, Big Screen i Link przy dostępności wspólnego
  portu. Wymagać szczytu renderowania poniżej 4640 µs, zera spóźnień DMA,
  błędów USB i utraconych odpowiedzi Link. Powtórzyć z podglądem OFF.
- [ ] Dopiero po przejściu prób udokumentować zgodne wersje i systemy,
  ograniczenia współdzielenia USB i procedurę wyłączenia. Jeśli klient wymaga
  zdalnych wejść lub budżet jest przekroczony, pozostawić funkcję wyłączoną
  w wydaniu i opisać wynik próby.
