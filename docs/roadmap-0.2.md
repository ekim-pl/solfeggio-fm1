# SOL-1 • plan serii 0.2.x

**Ustalenia po 50 pytaniach.** [Plan wdrożenia](superpowers/plans/2026-12-24-sol-1-0.2.md) · [Prompt do T3 Code](t3/SUPERPROMPT-SOL-1.md)

Uzgodniliśmy wydania przyrostowe. Każde ma dać się zainstalować i ocenić
na fizycznym FM-1. Przypisanie funkcji do poszczególnych wydań i kryteria
testów poniżej są propozycją. Po odsłuchu możemy zmienić kolejność prac.

## Co ma się zmienić względem 0.1

Zachowujemy intuicyjną obsługę i samodzielność instrumentu. Dwa problemy
wskazane po kontakcie z MVP to jednolita barwa sinusa i słyszalna
powtarzalność. Celem jest ciepły, zmienny ambient lo-fi do długich sesji SPA.
Pierwszeństwo mają otoczenie i przestrzeń. Pierwszą próbą będzie **Cozy Cabin**.

Projektujemy architekturę od nowa i wykorzystujemy sprawdzone elementy
[0.1](mvp.md). Import starych scen nie jest wymagany. Zachowujemy tag
`v0.1.0-mvp`, pakiet i prywatną kopię danych. Nowy format nie może po cichu
nadpisać starych banków. [Stan testów odzyskiwania](hardware.md#installed-mvp).

## Kolejność wydań

| Wersja | Zakres | Próba odbiorowa na FM-1 |
|---|---|---|
| 0.2.0 | Nowy silnik środowiska, Cozy Cabin, podstawy interfejsu Studio | Bez komputera uruchomić scenę, zmienić proporcje warstw i ocenić przestrzeń oraz powtarzalność. |
| 0.2.1 | Wspólny sekwencer, automatyzacja i scenariusze pogodowe | Zaprogramować burzę, nagrać zmianę intensywności i zmienić BPM. Czas ścieżki FREE pozostaje stały. |
| 0.2.2 | Pozostałe środowiska i ich łączenie | Przejść płynnie między środowiskami przy wyciszonych instrumentach. |
| 0.2.3 | SOL KEYS, skale mikrotonalne SOL-9 i SOL-6 oraz barwy instrumentów | Zagrać solo i z Cozy Cabin, zmienić skalę i niezależnie regulować udział czystego sinusa. |
| 0.2.4 | SOL-808, rytm i edycja perkusji | Zaprogramować co najmniej 64 kroki, sprawdzić polimetrię i zmianę charakteru zestawu. |
| 0.2.5 | Dynamiczna pula efektów dla ścieżek | Zmienić łańcuch jednej ścieżki, obserwować koszt DSP i sprawdzić zachowanie przy braku zasobów. |
| 0.2.6 | GENERATE, EVOLVE, FREEZE, cztery pokrętła nastroju | Wywołać wariację, sprawdzić obie blokady i cofnąć zmianę bez przerywania odtwarzania. |
| 0.2.7 | Projekty, sceny, aranżacja i rejestracja sesji | Zapisać projekt, wznowić po restarcie i odtworzyć zarejestrowane zdarzenia. |
| 0.2.8 | Pełne MIDI, Studio, Big Screen CONTROL | Sprawdzić wymianę projektu, odsłuch w Studio, eksport WAV, rozdzielenie uprawnień i pracę po odłączeniu USB. |
| 0.2.9 | Optymalizacja i kwalifikacja całej serii | Długie sesje, restart, zapis, błędy komunikacji, testy obu rewizji sprzętu i procedury powrotu. |
| 0.3 | Rozszerzony Big Screen | Drugi ekran z mikserem, sekwencerem i sesją oraz pełnoekranowe wizualizacje reagujące na dźwięk. |

## 0.2.0 • pierwsza instalowalna wersja

**Pierwszy odsłuch.** FM-1 startuje w ciszy. Bez USB i bez Studio użytkownik
wybiera Cozy Cabin i naciska PLAY. Słychać ciepłe, przytłumione wnętrze
drewnianej chaty. Można wyciszyć wszystkie instrumenty i nadal słyszeć
otoczenie. Użytkownik może osobno zmieniać udział każdej składowej.

| Składowa | Co ocenić podczas odsłuchu |
|---|---|
| Deszcz na szybach | Bliskie, pojedyncze krople odróżniają się od tła. |
| Deszcz na dachu | Rozproszony szum pozostaje słyszalny po wyciszeniu szyb. |
| Kominek | Cichy ogień i nieregularne trzaski mają zróżnicowaną intensywność. |
| Wiatr | Podmuchy dochodzą z zewnątrz i nie zagłuszają wnętrza. |
| Grzmoty | Odległe, przytłumione zdarzenia bez nagłych skoków głośności. |
| Winyl | Szum płyty i pojedyncze trzaski można całkowicie wyciszyć. |
| Taśma | Szum i delikatne wahania prędkości można odróżnić od winylu. |
| Pomieszczenie | Regulowana ilość krótkiego pogłosu daje wrażenie małego wnętrza. |

Osiem składowych obejmuje także przetwarzanie sygnału. Taśma i pogłos
nie wymagają osobnych generatorów dźwięku. W 0.2.0 sterujemy proporcjami
ręcznie. Zaplanowaną przez użytkownika pogodę dodajemy w 0.2.1.
Docelowy interfejs automatyzacji i pełna pula FX mają osobne wydania.

### Proponowana kolejność prac w trzech repozytoriach

1. **sol-1** — odtworzyć pomiary odniesienia, odczytać mapę pamięci i wyznaczyć
   dostępne miejsce na kod, stan, bufory, dane użytkownika i krótkie sample.
   Porównać koszt pełnego interfejsu z wygaszonym wyświetlaczem.
2. **solfeggio-core** — ustalić wersjonowany opis środowiska, identyfikatory
   parametrów, zakresy, ziarna i czas zdarzeń. Rozdzielić stan zapisany od
   bieżącego odtwarzania. Testować identyczność zdarzeń przy różnych rozmiarach
   bloku, wyciszanie i granice wartości. Ten sam opis wykorzysta Studio.
3. **sol-1** — podłączyć najpierw szyby, dach i kominek do panelu i diagnostyki.
   Zmierzyć obciążenie na urządzeniu, następnie dodać pozostałe składowe.
   Wykorzystać syntezę proceduralną i krótkie wbudowane sample o sprawdzonym
   pochodzeniu. Przed dołączeniem plików sprawdzić rozmiar i warunki użycia.
4. **solfeggio-studio** — utrwalić wspólny przykład sceny i test odczytu
   parametrów. Sprawdzić zgodność nazw, zakresów, kolorów i kolejności warstw.
   Pełny edytor, WASM i połączenie z urządzeniem rozwijać w kolejnych wydaniach.
5. **sol-1** — zbudować pakiet, sprawdzić go w emulatorze i na FM-1, dołączyć
   instrukcję, sumę kontrolną, wersje zależności i wynik odsłuchu.

### Proponowany odbiór 0.2.0

- [ ] Sprawdzić dwa zimne starty, ciszę przed PLAY, działanie MASTER i STOP
      oraz wyłączone Studio Link i Big Screen.
- [ ] Na panelu przejść przez wszystkie osiem składowych. Sprawdzić wyciszenie,
      powrót i zmianę poziomu przy trwającym odtwarzaniu.
- [ ] Przez 30 minut sprawdzić na fizycznym FM-1 najcięższy obsługiwany miks,
      równocześnie zmieniając widoki i parametry. Zapisać maksimum czasu bloku,
      liczbę przerw audio, zużycie RAM i flash. Cel roboczy to zero przerw
      oraz maksymalnie 4,64 ms na blok 256 ramek przy 44,1 kHz.
- [ ] Odsłuchać wyjście analogowe. Zanotować momenty rozpoznawalnych powtórek,
      zbyt ostrych zdarzeń, zmęczenia szumem i utraty wrażenia przestrzeni.
      Osobno ocenić przydatność sceny do długiego słuchania.
- [ ] Sprawdzić ponowne wejście w tryb serwisowy i porównać mapę zapisów
      z kopią urządzenia. Udokumentować zakres prób i pozostałe ryzyka.

[Pomiar 0.1 w RAM](bench/README.md#combined-mvp-test) dotyczył innego
obciążenia i wyciszonych wyjść. Limity jednoczesnych głosów, efektów,
próbek i projektów ustalimy po pomiarach nowej wersji. Urządzenie ma
1 MiB flash współdzielonej z firmware i zapisami.

## 0.2.3 • SOL KEYS i instrumenty

**SOL KEYS** pozwoli grać na żywo na wszystkich 27 klawiszach FM-1 (F3–G5)
bez USB i Studio. Można grać solo albo dołączyć do działającego miksera
i otoczenia, np. Cozy Cabin. Każdy kolejny klawisz, biały lub czarny,
oznacza następny stopień. Oktawa przypada co dziewięć lub sześć klawiszy.

| Skala | Stopnie w oktawie od 528 Hz, w Hz | Zakres przy OCT 0 |
|---|---|---|
| SOL-9 | 528, 570, 639, 696, 741, 792, 834, 852, 963 | 132–963 Hz |
| SOL-6 | 528, 639, 741, 792, 834, 852 | 66–1482 Hz |

Punktem odniesienia obu skal przy OCT 0 jest 19. klawisz od lewej
(B4, czyli H4 w polskim nazewnictwie) = 528 Hz. Wszystkie oryginalne
częstotliwości wybranej skali są dostępne bez przełączania oktawy.
W SOL-9 trzy grupy zaczynają się na F3 (132 Hz), D4 (264 Hz) i B4 (528 Hz).

Wspólne strojenie obejmuje czysty sinus, misy i gongi, kalimbę, pady,
miękki bas i eteryczny flet. Poziom sinusa można ustawić niezależnie
od barwy w zakresie 0–100%. Pierwszy cel to cztery jednoczesne głosy.
Docelową polifonię ustalimy po pomiarach na FM-1.

### Proponowana obsługa SOL KEYS

| Sterowanie | Działanie |
|---|---|
| SEL w mikserze / HOME | Wejście do SOL KEYS / powrót do miksera |
| PLAY przy zatrzymanym transporcie | Gra solo. Do pierwszego naciśnięcia klawisza panuje cisza. |
| K1 / K2 | Wybór SOL-9 lub SOL-6 / poziom instrumentu |
| K3 / K4 | Czas narastania / czas wybrzmiewania |
| OCT− / OCT+ | Przesunięcie o oktawę w dół lub w górę, początkowo ±1 |
| LED i ekran | Przygaszone toniki, jasno podświetlone wciśnięte klawisze, nazwa skali, oktawa i wysokość w Hz |

### Odbiór SOL KEYS na FM-1

- [ ] Zagrać solo w obu skalach. Sprawdzić wspólne 528 Hz, czystą kwintę
      264–396 Hz i bliskie stopnie 417–426 Hz. Zmienić barwę i wyciszyć
      czysty sinus bez zmiany wysokości ani przełączenia warstw miksera.
- [ ] Podczas PLAY dołączyć do Cozy Cabin przy wyciszonych tonach miksera.
      Po HOME głosy klawiatury wygasają, a tło i zegar sesji działają dalej.
      STOP zatrzymuje wszystkie źródła.
- [ ] Sprawdzić szybkie powtórzenia, akordy i zmianę skali z przytrzymanym
      klawiszem. Ocenić opóźnienie gry i ciągłość dźwięku przy pełnym miksie.

## Uzgodnienia dla całej serii

### Środowiska i instrumenty

- SOUNDSCAPE może grać samodzielnie lub jako tło. Środowiska można łączyć,
  a zjawiska mogą wzajemnie wpływać na intensywność. Dla Cozy Cabin przebieg
  pogody ustala użytkownik na osi czasu. Drobne zdarzenia pozostają nieregularne.
- Pełna paleta obejmuje wodę i deszcz, morze, wiatr i liście, ogień, las
  i zwierzęta, winyl i taśmę, szumy biały, różowy i brązowy oraz atmosfery
  kosmiczne. Import własnych sampli przez USB i wymienne biblioteki są celem
  późniejszym bez przypisanego numeru wydania.
- Dziewięć częstotliwości Solfeggio stanowi podstawę strojenia instrumentów.
  Poziom czystego sinusa jest niezależny, od 0 do 100%. Dopuszczone są
  harmoniczne, subharmoniczne, FM, synteza addytywna, wavetable i granularna.
- Kierunki brzmieniowe to Cosmic, Organic, Tibetan i Cinematic. Pierwsza
  paleta obejmuje misy i gongi, kalimbę, pady, miękki bas i eteryczny flet.
  Preferowane są pojedyncze nuty i oszczędne melodie z regulacją gęstości.
- SOL-808 obejmuje syntezowany zestaw z indywidualnym strojeniem względem
  Solfeggio, od klasycznej perkusji przez lo-fi po organiczne akcenty.
  Intensywność rytmu można zmieniać od zera przez puls do pełnego beatu.

### Sekwencer i edycja

- Minimum 64 kroki na ścieżkę. Niezależna długość, podział, kierunek,
  prawdopodobieństwo, powtórzenia w kroku, swing, humanizacja, mutacje
  i blokady parametrów na krok. Wspólny transport PLAY/STOP.
- SYNC śledzi tempo muzyczne. FREE używa czasu rzeczywistego. Każda ścieżka
  wybiera własny tryb. Przy zmianie 60 na 90 BPM sekwencja FREE trwająca
  30 minut zachowuje długość, a ten sam odcinek w SYNC trwa 20 minut.
- Edytor łączy kroki z punktami kontrolnymi i interpolacją STEP, LINEAR,
  SMOOTH, EXP lub LOG. Nagrywanie ruchów pokręteł działa w trybie REPLACE.
  Wspólny edytor obsługuje pogodę, instrumenty i efekty podczas odtwarzania.

| Sterowanie w edytorze | Funkcja |
|---|---|
| SELECT | Wybór punktu |
| K1 / K2 | Pozycja w czasie / wartość |
| K3 / K4 | Interpolacja / powiększenie osi czasu |
| Klawiatura | Bezpośredni wybór kroków |
| REC / PLAY | Nagrywanie automatyzacji / podgląd odtwarzania |

### Obsługa, generowanie i efekty

- HOME pokazuje K1 MOOD, K2 ENERGY, K3 DENSITY i K4 EVOLUTION. Sesję można
  rozpocząć od ustawienia nastroju lub jednym naciśnięciem GENERATE.
  Krótkie naciśnięcie podczas gry tworzy wariację, długie nową propozycję.
  Przejścia są płynne, zmiany można cofnąć przez UNDO.
- Praca ręczna, edycja propozycji i EVOLVE współistnieją. FREEZE chroni
  ścieżkę, instrument, rytm, barwę, nutę, krok, efekt lub automatyzację.
  HARD zachowuje ustawienia, ADAPTIVE pozwala reagować na globalny nastrój.
- Klawiatura zależnie od widoku steruje warstwami, grą, krokami, perkusją,
  mikserem i blokadami. Ekran wskazuje aktywną funkcję.
- Wygląd nawiązuje do Studio przez kolory i rozety dziewięciu częstotliwości.
  Motywy to Studio Light, Studio Dark i Night. Ekran główny ma przełączalne
  widoki przebiegu, widma, animacji organicznej, częstotliwości oraz rytmu
  i instrumentów. Edytory pokazują szczegóły graficzne.
- Niezależne łańcuchy ścieżek korzystają z dynamicznej puli FX. Zakres obejmuje
  reverb, shimmer, delay, chorus, saturację taśmy, wow & flutter, filtr,
  kompresję i sidechain, ruch stereo oraz granular freeze.
- Użytkownik widzi koszt DSP i zarządza zasobami ręcznie. Przy przeciążeniu
  silnik chroni odtwarzanie, ograniczając kolejno wizualizacje, efekty
  i polifonię. Każdy etap wymaga próby na FM-1.

### Projekty i integracje

- Projekt przechowuje warianty scen, miks, instrumenty, FX, sekwencje,
  automatyzację, blokady, ziarna i stan ewolucji do wznowienia. Tryby
  aranżacji to LIVE, SONG, SESSION i INFINITE.
- Rejestracja obejmuje MIDI, automatyzację, zdarzenia sesji, USB Audio do
  komputera oraz eksport WAV w Studio. Przed ustaleniem limitu nagrania
  zmierzyć rozmiar dziennika zdarzeń i sprawdzić odtworzenie po restarcie.
- MIDI obejmuje CC, Learn, Clock IN/OUT, Note IN/OUT i Program Change.
- Solfeggio Studio pozostaje opcjonalne. Docelowo zapewnia bibliotekę i kopie,
  pełny edytor, aranżację i samodzielny odsłuch przez wspólny silnik WASM.
  Studio Link startuje wyłączony. Odłączenie nie przerywa lokalnej sesji.
- [Big Screen](superpowers/plans/2026-12-24-sol-1-big-screen.md) ma osobne
  ustawienie OFF / VIEW / CONTROL. Po restarcie wraca do OFF. W serii 0.2
  udostępnia kopię ekranu i sterowanie. Rozszerzone widoki należą do 0.3.
