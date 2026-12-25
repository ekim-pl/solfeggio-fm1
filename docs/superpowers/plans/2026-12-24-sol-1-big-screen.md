# SOL-1 • opcjonalny podgląd w Big Screen

**Stan 24.12.2026** — obsługa w MVP 8A30C319.
[Obsługa po polsku](../../tryby.md#opcjonalny-podgląd-big-screen) ·
[Próba USB z RAM](../../bench/README.md#big-screen-over-physical-usb-midi).
Przyjmuję jako klienta [FM‑1 Big Screen autorstwa pfkellogg](https://github.com/pfkellogg/fm1-big-screen).
Projekt opisuje obsługę natywnego protokołu fm1-base od wersji 1.3.17
na komputerze i 1.6.7 na Androidzie. Zgodność z SOL-1 wymaga prób z klientami.

## Zakres kolejnych wersji

| Wersja | Plan dla Big Screen |
|---|---|
| 0.2 | Wierna kopia ekranu FM-1 i opcjonalne zdalne sterowanie panelem. Obie funkcje działają bez Solfeggio Studio. |
| 0.3 | Zachować podgląd i sterowanie. Dodać drugi widok z mikserem, sekwencerem, parametrami sesji i rozszerzonymi wizualizacjami oraz tryb pełnoekranowych wizualizacji reagujących na dźwięk. |

### Tryby dostępu w 0.2

Użytkownik wybiera tryb lokalnie na FM-1, niezależnie od Studio Link.
Po każdym uruchomieniu obowiązuje OFF.

| Tryb | Podgląd ekranu | Zdalne sterowanie panelem |
|---|---|---|
| OFF | Nie | Nie |
| VIEW | Tak | Nie |
| CONTROL | Tak | Tak |

READY i LIVE opisują stan połączenia. Nawiązanie połączenia w trybie VIEW
nie daje klientowi uprawnień CONTROL.

## Doświadczenie użytkownika w 0.1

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

Wariant SOL-1 9b0cbe9 używa 109 560 B kodu, 30 452 B danych i BSS
oraz 138 580 B puli. Przyrost względem wersji bez podglądu to 1376 B
kodu, 976 B danych i 16 384 B kolejki. Oba oszacowania stosu są bez zmian.

## B1 • protokół i granica dostępu

- [x] Sprawdzić [źródła 1.4.2](https://github.com/pfkellogg/fm1-big-screen/blob/43e5822477058d6af9f700f6061cd9051457b8b9/src/main.rs#L340-L420).
  Klient próbuje po 1, 5 i 6 s od otwarcia portu. Po wykryciu nadaje
  podtrzymanie co 2 s. Jeśli użytkownik włączy K3 później, trzeba
  ponowić połączenie. tests/bigscreen-client.py porównuje żądania
  i uruchamia oryginalny dekoder z przypiętego commitu.
- [x] Zamiast modyfikować submoduł, użyć APP_SYSEX i APP_LOOP z 6701f09
  oraz [własnej obsługi podglądu](../../../app/screen.h). Akceptowane są
  wyłącznie trzy dokładne ramki 0x50 w formacie fm1-base. Operacje 0, 1
  i 2 kończą sesję, uruchamiają lub podtrzymują ją i odświeżają obraz.
  W odpowiedzi hello wersja 1, stan i wymiary pomniejszone o jeden.
- [x] Zachować blokadę FM1B_MIRROR i remote_frame. Brak obsługi 0x54,
  raportów 0x53 i trybu zdarzeń. Sprawdzić odrzucanie operacji 3–5,
  uszkodzonych ramek, prób zdalnego SAVE, GLO, SELECT, PLAY, K3
  i zmian MASTER. Żądania te nie przedłużają sesji.
- [ ] Sprawdzić rzeczywiste wykrycie portu w GUI i opisać widoczność
  nieaktywnych kontrolek. Sprawdzić klienta Android i zakłócenia USB.

## B2 • ekran i obsługa lokalna

- [x] K3 w GLOBAL i stany OFF, READY i LIVE. Sprawdzić w tests/screen.py
  przełączenia podczas PLAY, bezczynność, odłączenie, ponowne podłączenie,
  zatrzymanie odbioru, zapis preferencji i restart.
- [x] Wysyłać zmienione wiersze z pasów SOL-1. Kodowanie RGB565 RLE
  w 0x51 i jednolite wiersze w 0x52. Przy braku miejsca dopisać brakujące
  zmiany po opróżnieniu kolejki przez ponowne rysowanie aplikacji.
  Bez aktywnego czekania MR_PUMP_MS, dodatkowego bufora całego ekranu
  i kodowania w przerwaniu audio. OFF usuwa oczekujące aktualizacje
  aplikacji. Ramki już przekazane do wspólnej kolejki USB mogą dojść.
- [x] Porównać każdy piksel 11 stron, pełne odtworzenie po wyzerowaniu
  obrazu odbiorcy, zawijanie numeracji i wykrycie brakującego prostokąta.
- [ ] Zmierzyć opóźnienie panelu przy wolnym odbiorcy. Przetestować wygląd
  zapisu oraz przejście do kalibracji. Podgląd obejmuje ekrany rysowane
  przez SOL-1. Systemowe ekrany platformy pozostają lokalne.

## B3 • Studio i wspólny port

- [x] solfeggio-core, scena v2 i bank bez zmian. W Studio 452d2d5
  sprawdzić w Chromium ignorowanie hello, 0x51 i 0x52 podczas operacji
  na scenie, Live Sync, diagnostyki i transferu banków. Na hoście SOL-1
  porównać odpowiedzi na GET przy podglądzie włączonym i wyłączonym.
- [ ] Sprawdzić cztery kombinacje z tabeli, obie kolejności uruchamiania
  i zamykania aplikacji na Linux, Windows i macOS, osobno Android przez USB.
  Web Locks między kartami Studio nie rezerwują portu w aplikacji natywnej.
  Przy porcie wyłącznym opisać rozłączenie pierwszego klienta i ponowienie.
  Nie przejmować portu ani nie zmieniać ustawień instrumentu automatycznie.
- [x] [Próba w RAM](../../bench/README.md#combined-mvp-test) z jednym klientem obu protokołów. 1320 odczytów i 31 704 fragmenty ekranu bez luk.
- [ ] W próbie równoległej sprawdzić poprawność identyfikatorów, brak
  przeplatania bajtów SysEx, zachowanie rewizji przy odczycie, brak
  zagłodzenia odpowiedzi Link i działanie Link OFF przy aktywnym podglądzie.

## B4 • walidacja i wydanie

- [x] Próba screen.bin z RAM. Obraz 57 884 B mieści się w 65 536 B CODE.
  Z wyciszonym I²S i USB uzyskano 13 odpowiedzi i 4221 fragmentów bez luk.
  Wszystkie 12 odczytów flash było identycznych. Osobna próba nie obejmuje
  natywnego GUI ani jednoczesnej obsługi Studio na urządzeniu.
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
