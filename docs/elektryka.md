# Część elektryczna zegara flipdot

Wersja angielska: [electrical.md](electrical.md)

Dokument powstał na podstawie kodu programu, zdjęć płytki, karty katalogowej FP2800A i dokumentacji ESP32. Schematu płytki nie było, więc to, czego kod nie mówi, jest zebrane w części [Do sprawdzenia na płytce](#do-sprawdzenia-na-płytce).

## Płytka

Flip-Clock Matrix rev02, autorzy z nadruku: Tomasz Machnik, Staszek Karcz, Jan Mrzyglod, 2025.

![Zegar z czujnikiem SCD30](img/clock_beta.jpg)

Elementy od lewej:

| Element | Oznaczenie | Rola |
|---|---|---|
| Złącze `INPUT` | J1 | 12V, EN, LD, CLK, DAT, GND |
| Czerwony moduł BabyBuck AP63203 | | przetwornica na 3,3 V |
| Płytka [Wemos Lolin32 ESP32 OLED](#płytka-esp32) | HW-724 | sterowanie, ekran stanu |
| Przyciski | TIME, TEMP, RH%, CO2 | wybór ekranu, rezystory R1–R4 obok |
| Czujnik światła | U3, OPT101 | fotodioda ze wzmacniaczem |
| Układ w obudowie SO-8 | U7 | komparator czujnika światła |
| Czujnik SCD30 | U6 | CO2, temperatura, wilgotność |
| Niebieski potencjometr | | próg jasności, poniżej którego matryca przestaje się przełączać |
| Moduł GPS GY-NEO6MV2 (u-blox NEO-6M) z anteną | U5 | czas |
| Złącze `OUTPUT` | J2 | te same sygnały co `INPUT` |

### Płytka ESP32

To **Wemos Lolin32 ESP32 OLED**, na tym egzemplarzu z nadrukiem `HW-724`. Ma 16 pinów z jednej strony i 10 z drugiej. Pod tą nazwą sprzedają ją różne sklepy, ale [firma WEMOS jej nie produkuje](https://thingsboard.io/iot-hub/devices/wemos-lolin-oled/), więc nie ma dokumentacji producenta. W Arduino IDE wybiera się `WEMOS LOLIN32`, a piny ekranu (SDA 5, SCL 4) podaje program.

Repozytoria użytkowników tej płytki:

| Repozytorium | Zawartość |
|---|---|
| [pjpmarques/LOLIN-ESP32-OLED](https://github.com/pjpmarques/LOLIN-ESP32-OLED) | zdjęcie, rysunek pinów i przykładowy program |
| [josejuansanchez/wemos-lolin-esp32](https://github.com/josejuansanchez/wemos-lolin-esp32) | zdjęcie, piny i dwa przykłady dla ekranu |
| [PandaAnsgar/Wemos-Lolin32-with-integrated-OLED-Display](https://github.com/PandaAnsgar/Wemos-Lolin32-with-integrated-OLED-Display) | tabela wszystkich pinów w PDF |
| [jskubick/u8g2-example_esp-idf_lolin32_ssd1306-i2c-sda5-scl4](https://github.com/jskubick/u8g2-example_esp-idf_lolin32_ssd1306-i2c-sda5-scl4) | przykład dla ESP-IDF z biblioteką u8g2 |
| [brunohorta82/esp32_lolin_wemos_eagle](https://github.com/brunohorta82/esp32_lolin_wemos_eagle) | biblioteka płytki do programu Eagle |

**Schematu tej płytki nie udało się znaleźć.** Są tylko schematy płytek pokrewnych. Nie można z nich odczytać połączeń tej płytki:

| Schemat | Czym się różni |
|---|---|
| [WEMOS LOLIN32 V1.0.0](https://web.archive.org/web/20190104190802/https://wiki.wemos.cc/_media/products:lolin32:sch_lolin32_v1.0.0.pdf) (kopia w archiwum) | bez ekranu OLED, z ładowarką akumulatora, inny układ pinów, dioda LED na GPIO5 |
| [D-duino-32-II](https://github.com/lspoplove/D-duino-32-II) (PDF w repozytorium) | późniejsza płytka autora D-duino-32, z którego [ta płytka prawdopodobnie się wywodzi](https://www.lucadentella.it/en/2017/07/22/esp32-wemos-o-non-wemos/); ekrany na GPIO21 i 22, złącze USB-C i ładowarka |

### Panel flipdot

Pod płytką zegara jest zielona płytka panelu flipdot, oznaczona `FP-2.7"`.

![Panel z przodu: matryca 28 × 9 i układy sterujące](img/panel_front.jpg)

*Zdjęcie z oryginalnym programem, sprzed wyśrodkowania tekstów. Na tym egzemplarzu brakuje trzech klapek w górnym rzędzie.*

![Panel z tyłu: po dwie diody przy każdej kropce](img/panel_back.jpg)

| Element | Oznaczenie | Rola |
|---|---|---|
| FP2800A | U2, U4 | sterowniki cewek |
| MC74HC595AN | U3, U5 | rejestry przesuwne |
| CD74HC14E | U1, U6 | inwertery z wejściami Schmitta |
| MC7812CT | | stabilizator 12 V, przykręcony do blaszki |
| Dwa złącza 14-stykowe | | sygnały `+VZ`, `EN`, `LOAD`, `CLK`, `DATA`, `GND` |
| Zaciski śrubowe | | zasilanie |
| Diody | po 2 na kropkę, 504 razem | rozdzielają prąd zapalania i gaszenia |

Napisy z tyłu numerują kolumny od `K1` do `K28`, a wiersze od góry: `G`, od `7` do `1`, `D`. Program liczy je inaczej: x od 0 do 27 i y od 0 do 8.

## Połączenia

![Połączenia modułów z ESP32](img/polaczenia.svg)

| GPIO | Sygnał | Kierunek | Dokąd | Uwagi |
|---|---|---|---|---|
| 26 | `~DATA` | wyjście | inwerter flipdota | dane szeregowe, odwrócone |
| 25 | `~CLK` | wyjście | inwerter flipdota | zegar rejestrów, odwrócony |
| 15 | `~LOAD` | wyjście | inwerter flipdota | zatrzask rejestrów, odwrócony; pin startowy |
| 16 | `~EN` | wyjście | inwerter flipdota | włącza prąd cewki, odwrócony |
| 12 | SDA | dwukierunkowy | SCD30 | I²C, adres 0x61, 50 kHz; pin startowy |
| 14 | SCL | wyjście | SCD30 | |
| 5 | SDA | dwukierunkowy | OLED | I²C, adres 0x3C; pin startowy |
| 4 | SCL | wyjście | OLED | |
| 13 | RX2 | wejście | TX modułu GPS | 9600 bodów, 8N1 |
| 0 | TX2 | wyjście | RX modułu GPS | program nic tędy nie wysyła; pin startowy |
| 36 | przyciski | wejście analogowe | drabinka rezystorów | GPIO36 działa tylko jako wejście |
| 39 | fotodioda | wejście cyfrowe (dwa stany) | wyjście komparatora | GPIO39 działa tylko jako wejście |

Piny są ustawione w `config.hpp`, a piny GPS w `flipdot_clock_esp.ino`.

### Piny płytki ESP32 po kolei

Kolejność od strony anteny do gniazda USB, z nadrukami widocznymi na płytce. Podłączenia pochodzą z kodu programu, a nie z pomiarów.

Strona z 16 pinami:

| Nr | Nadruk | GPIO | Podłączone do |
|---|---|---|---|
| 1 | SVN | GPIO39 | czujnik światła: wyjście komparatora U7 |
| 2 | 16 | GPIO16 | flipdot: `~EN` |
| 3 | 5 | GPIO5 | ekran OLED: SDA, połączone na płytce |
| 4 | 4 | GPIO4 | ekran OLED: SCL, połączone na płytce |
| 5 | 0 | GPIO0 | GPS: RX modułu; służy do [konfiguracji GPS](#konfiguracja-bez-wylutowywania-gps) |
| 6 | 2 | GPIO2 | wolny |
| 7 | 14 | GPIO14 | SCD30: SCL |
| 8 | 12 | GPIO12 | SCD30: SDA |
| 9 | 13 | GPIO13 | GPS: TX modułu |
| 10 | 15 | GPIO15 | flipdot: `~LOAD` |
| 11 | RX | GPIO3 | port szeregowy USB |
| 12 | TX | GPIO1 | port szeregowy USB |
| 13 | 3V3 | – | zasilanie płytki, 3,3 V |
| 14 | GND | – | masa |
| 15 | GND | – | masa |
| 16 | 5V | – | nieużywany do zasilania |

Strona z 10 pinami:

| Nr | Nadruk | GPIO | Podłączone do |
|---|---|---|---|
| 1 | SVP | GPIO36 | cztery przyciski: wspólne napięcie z drabinki |
| 2 | 25 | GPIO25 | flipdot: `~CLK` |
| 3 | 26 | GPIO26 | flipdot: `~DATA` |
| 4 | S1 | GPIO8 | nie podłączać: pamięć flash modułu |
| 5 | CM | GPIO11 | nie podłączać: pamięć flash modułu |
| 6 | S0 | GPIO7 | nie podłączać: pamięć flash modułu |
| 7 | CL | GPIO6 | nie podłączać: pamięć flash modułu |
| 8 | 3V | – | 3,3 V |
| 9 | GND | – | masa |
| 10 | 5V | – | nieużywany do zasilania |

Zegar zasila płytkę ESP32 przez pin 3,3 V. Pin 5 V nie służy tu do zasilania.

## Jak działa flipdot

Każda kropka ma dwie strony, jasną i ciemną, oraz magnes. Pod nią jest cewka. Krótki impuls prądu obraca kropkę, a kierunek prądu decyduje, na którą stronę.

![Kierunek prądu obraca kropkę](img/kierunek_pradu.svg)

### Wybór kropki

Cewki są połączone w matrycę 28 kolumn × 9 wierszy. Jeden układ FP2800A wybiera wiersz, drugi kolumnę. Oba dostają przeciwne stany, więc prąd płynie tylko przez cewkę na przecięciu.

![Adresowanie jednej kropki](img/matryca.svg)

### Droga sygnału

ESP32 wysyła tylko cztery sygnały. Dwa rejestry przesuwne zamieniają je na adresy dla układów FP2800A.

![Droga sygnału od ESP32 do kropki](img/droga_sygnalu.svg)

Program wysyła najpierw bajt kolumny (X), potem bajt wiersza (Y). W zwykłym łańcuchu dwóch rejestrów pierwszy bajt trafia do dalszego z nich, dlatego kolumny są na rysunku przy rejestrze 2.

### Co jest w bajcie

| Bit | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
|---|---|---|---|---|---|---|---|---|
| Znaczenie | nieużywany | D | nieużywany | B1 | B0 | A2 | A1 | A0 |

- **D** to stan wyjścia: 1 = HIGH (oddaje prąd), 0 = LOW (przyjmuje prąd).
- **B1 B0** to grupa wyjść od 0 do 3 (w karcie katalogowej: *digit*).
- **A2 A1 A0** to wyjście w grupie: A = 1, B = 2 … G = 7.

Przykład dla kropki x = 0, y = 0:

| | Bajt X (wyjście 1D) | Bajt Y |
|---|---|---|
| Zapal | `0x0C` = D 0, adres 12 | `0x59` = D 1, adres 25 (wyjście 3A) |
| Zgaś | `0x4C` = D 1, adres 12 | `0x1A` = D 0, adres 26 (wyjście 3B) |

### Przebiegi

Stany nagrane z prawdziwego kodu sterownika, uruchomionego na komputerze, przy zapalaniu kropki x = 0, y = 0:

![Przebiegi na pinach dla jednej kropki](img/przebiegi.svg)

1. **Wysłanie 16 bitów**, najstarszy bit pierwszy: 1,6 ms.
2. **Zatrzaśnięcie** (`~LOAD` w dół na 50 µs): adresy pojawiają się na wejściach FP2800A. Po kolejnych 50 µs są ustalone.
3. **Impuls** (`~EN` w dół na 1 ms): prąd płynie przez cewkę.
4. **Przerwa** 1 ms.

Jedna kropka zajmuje ok. 3,7 ms, a cały ekran (252 kropki) ok. 0,93 s. Program pamięta poprzedni obraz i obraca tylko te kropki, które się zmieniły. Po włączeniu zasilania nie zna ich położenia, dlatego animacja startowa najpierw zapala i gasi wszystkie.

### Tabela wyjść FP2800A

Kolumny:

| x | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| wyjście | 1D | 1F | 1C | 1B | 1A | 1E | 1G | 2D | 2C | 2F | 2B | 2A | 2E | 2G |

| x | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 27 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| wyjście | 3G | 3E | 3F | 3D | 3C | 3B | 3A | 0G | 0E | 0F | 0D | 0C | 0B | 0A |

Wiersze mają osobne wyjście do zapalania i do gaszenia:

| y | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|---|
| zapal | 3A | 1G | 1F | 1E | 1D | 1C | 1B | 1A | 3E |
| zgaś | 3B | 2G | 2F | 2E | 2D | 2C | 2B | 2A | 3F |

### Schemat matrycy

![Schemat matrycy 28 × 9: wyjścia i nóżki obu układów FP2800A, cewka i dwie diody każdej kropki, prąd przy zapalaniu i gaszeniu](img/schemat_matrycy.svg)

Ten sam schemat: [PNG](img/schemat_matrycy.png), po angielsku [SVG](img/matrix_schematic.svg) i [PNG](img/matrix_schematic.png).

Przy każdej kropce są dwie diody, włączone w przeciwnych kierunkach. Mają wspólny punkt z jednej strony, a z drugiej osobne połączenia. Widać to na zdjęciu tylnej strony panelu, gdzie czarny pasek (katoda) jest raz na górze, raz na dole. Diody rozdzielają prąd „zapal” i „zgaś” i nie wpuszczają go do sąsiednich cewek. Podobne panele opisują [Hackaday](https://hackaday.io/project/180058/log/194512-how-i-drive-the-flipdots) i [RevSpace](https://revspace.nl/Flipdot).

![Zbliżenie tylnej strony panelu: dwie przeciwnie włączone diody przy każdej kropce i pary linii wierszy](img/panel_diodes.jpg)

Jeśli na innym panelu kolumny lub wiersze są pomieszane, trzeba zmienić `x_to_fp_addr()` i `y_to_fp_addr()` w `flipdot_interface.cpp`.

## Zasilanie

Wartości dla FP2800A z [karty katalogowej](https://reaktor23.org/projects/flipdot/fp2800-datasheet.pdf):

| Parametr | Wartość |
|---|---|
| Logika VCC | 4,5–5,5 V |
| Cewki VS | typowo 26 V, maks. 27,5 V (graniczne 30 V) |
| Prąd VS | typowo 350 mA, maks. 370 mA (graniczne 500 mA) |
| Stan HIGH na wejściu | od 2 V |
| Wypełnienie impulsów | maks. 50% w 25 °C, 25% w 80 °C |

- **Zegar jest zasilany napięciem 12 V DC, wystarczy zasilacz 1,5 A.** Przed podłączeniem sprawdź biegunowość.
- Na płytce jest szyna 12 V, a na panelu stabilizator 12 V (7812), więc cewki pracują najwyżej z 12 V. Karta podaje 26 V jako typową wartość dla układu, a nie dla tego panelu. Nie podłączaj 26 V bez sprawdzenia panelu.
- Stabilizator 7812 potrzebuje na wejściu ok. 14,5 V lub więcej, żeby dać pełne 12 V. Jeśli zasilanie 12 V przechodzi przez niego, na cewki trafia mniej, ok. 10 V. Gdyby kropki obracały się niepewnie, zmierz najpierw to napięcie.
- Prąd płynie przez jedną kropkę naraz, więc zasilacz cewek nie musi być duży.
- Program daje wypełnienie ok. 27% (1 ms z 3,7 ms). To bezpieczne w temperaturze pokojowej, ale nieco za dużo przy 80 °C.
- Masy ESP32, logiki 5 V i zasilania cewek muszą być połączone.

## Pozostałe moduły

### Przyciski

Cztery przyciski dają różne napięcia na jednym pinie. Program porównuje surowy odczyt przetwornika (0–4095):

| Odczyt | Przycisk | Wartość zapisana w kodzie przez autora |
|---|---|---|
| 0–349 | godzina | 0 |
| 350–1999 | temperatura | 1800 |
| 2000–2699 | wilgotność (5 s: zapisane pomiary) | 2259 |
| 2700–3199 | CO2 (5 s: ustawienia) | 2910 |
| od 3200 | nic nie wciśnięte | – |

Bez wciśniętego przycisku napięcie musi być bliskie 3,3 V. Napięcia w nazwach zmiennych (`volt_1_1` itd.) nie zgadzają się już z progami; liczą się wartości liczbowe.

### Fotodioda

Komparator U7 porównuje sygnał z czujnika OPT101 z progiem ustawionym niebieskim potencjometrem. Daje ok. 2,5 V, gdy jest ciemno, i ok. 0 V, gdy jest jasno. Na pin GPIO39 trafia więc sygnał cyfrowy: jasno albo ciemno. Program czyta go jednak funkcją `analogRead`, bo 2,5 V to prawie dokładnie najniższe napięcie, które ESP32 na pewno uzna za stan wysoki (0,75 napięcia zasilania, czyli ok. 2,48 V). Powyżej odczytu 2000 zegar pokazuje księżyc i „zzz” i przestaje obracać kropki.

### GPS

Program czyta czas z ramki NMEA **RMC** (godzina, data i położenie, w UTC), 9600 bodów, 8N1. Moduły GPS zwykle wysyłają ją domyślnie, więc w module nie trzeba niczego ustawiać. Program przyjmuje obie wersje: **`$GPRMC`** (sam GPS) i **`$GNRMC`** (kilka systemów satelitarnych naraz, np. GPS i Galileo):

```
$GPRMC,174233.00,A,5200.00000,N,01900.00000,E,0.01,,311226,,,A*4B
```

| Część | Znaczenie |
|---|---|
| `$GPRMC` lub `$GNRMC` | nazwa ramki |
| `174233.00` | czas UTC, `hhmmss`, po kropce dowolna liczba cyfr |
| `A` | moduł ma sygnał; `V` oznacza brak sygnału i wtedy czas nie jest używany |
| `311226` | dzień, miesiąc i dwie ostatnie cyfry roku |
| pozostałe pola | położenie, prędkość i kurs, nieużywane |
| `*4B` | suma kontrolna, inna w każdej ramce; ramka z błędną sumą lub bez niej jest pomijana |

Jeśli moduł wysyła też **ZDA** (`$GPZDA` lub `$GNZDA`, np. `$GPZDA,174233.000,31,12,2026,,*51`), program czyta czas z niej. Ma ona tylko godzinę, datę z rokiem z czterech cyfr i pola strefy, których zegar nie używa, bo ma własne ustawienie. Gdy ZDA nie przychodzi przez 10 sekund, program wraca do RMC.

Moduł bez sygnału wysyła puste pola albo starą datę. Program pomija daty sprzed 2025 roku.

#### Jak włączyć ZDA

**Od wersji programu 1.3 nie jest to potrzebne**, bo zegar czyta czas z ramki RMC. ZDA włącz tylko dla starszej wersji albo gdy potrzebujesz tej ramki z innego powodu. Fabrycznie NEO-6M wysyła tylko GGA, GLL, GSA, GSV, RMC, VTG i TXT. Zegar niczego do modułu nie wysyła, więc robi się to przez UART, przed montażem albo [w gotowym zegarze](#konfiguracja-bez-wylutowywania-gps).

1. Podłącz moduł GPS do komputera przez przejściówkę USB–UART z sygnałami 3,3 V: TX do RX, RX do TX i GND do GND.
2. Otwórz port z prędkością 9600 i sprawdź, czy co sekundę pojawia się `$GPZDA` lub `$GNZDA`. Jeśli tak, nic nie trzeba zmieniać.
3. Jeśli nie, włącz ZDA na jeden z dwóch sposobów:
   - **W programie [u-center](https://www.u-blox.com/en/product/u-center) (Windows):** wybierz port i prędkość 9600, a potem kliknij miejsca od 1 do 5 na obrazku poniżej.
   - **Z dowolnego terminala portu szeregowego:** wyślij `$PUBX,40,ZDA,0,1,0,0,0,0*45` zakończone CR i LF.
4. Sprawdź, czy ZDA pojawia się teraz co sekundę.
5. Zapisz ustawienia w module, inaczej znikną po odłączeniu zasilania: w u-center miejsce 6 na obrazku.
6. Odłącz zasilanie na dłużej i sprawdź, czy ZDA nadal jest wysyłane. Moduł bez pamięci nieulotnej lub ze zużytą baterią zapomni ustawienie.

#### Konfiguracja bez wylutowywania GPS

Moduł GPS jest połączony z płytką ESP32 w obie strony. Po wyjęciu płytki ESP32 można więc podłączyć przejściówkę USB–UART (sygnały 3,3 V) do jej gniazda:

| Przejściówka | Otwór w gnieździe ESP32 | Co to jest |
|---|---|---|
| RX | `13` | TX modułu GPS |
| TX | `0` | RX modułu GPS |
| GND | `GND` | masa |

1. Odłącz zasilanie 12 V i USB, potem wyjmij płytkę ESP32.
2. **Zabezpiecz cewki matrycy:** odłącz panel flipdot albo połącz w gnieździe otwór `16` (`~EN`) z `3V3`. Bez ESP32 nic nie trzyma tej linii w stanie spoczynku, więc prąd mógłby płynąć przez cewkę cały czas i ją przegrzać.
3. Podłącz przejściówkę według tabeli. Jej pinów 3,3 V i 5 V nie podłączaj, bo moduł GPS zasila zegar.
4. Włącz zasilanie 12 V i włącz ZDA według kroków 2–5 powyżej.
5. Odłącz zasilanie, usuń przewody i włóż płytkę ESP32 w tę samą stronę co przedtem.

#### Gdzie kliknąć w u-center

1. Otwórz okno konfiguracji tym przyciskiem na pasku albo przez `View` → `Configuration View`.
2. Wybierz z listy `MSG (Messages)`.
3. **Rozwiń listę `Message` i wybierz `F0-08 NMEA GxZDA`**, w starszych wersjach programu `F0-08 NMEA ZDA`.
4. **Przy `UART1` zaznacz `On` i wpisz 1.** Sam port UART jest włączony domyślnie, ale każda ramka ma tu osobne pole. Dla ZDA jest ono fabrycznie puste i to zaznaczenie włącza ramkę.
5. Naciśnij `Send`.
6. Żeby zapisać, wybierz `CFG (Configuration)`, `Save current configuration`, wszystkie pamięci z listy i jeszcze raz naciśnij `Send`.

![u-center: okno Configure z pozycją MSG (Messages) i numery od 1 do 6 w miejscach do kliknięcia](img/u_center_messages.png)

Tak wygląda to okno z włączoną ramką ZDA. Tutaj otwarto je przez `View` → `Messages View`, `UBX` → `CFG` → `MSG`, ale pola są te same.

![u-center: wybrana wiadomość F0-08 NMEA GxZDA, przy UART1 zaznaczone On i wartość 1](img/u_center_zda.png)

*Źródło: OzzMaker, [How do I enable the ZDA NMEA sentence?](https://ozzmaker.com/faq/how-do-i-enable-the-zda-nmea-sentence/), bez zmian. Prawa do zrzutu należą do jego autora.*

Konsola tekstowa pokazuje ramki wysyłane przez moduł. W tym przykładzie nie ma wierszy `ZDA`, więc tutaj trzeba by ją dopiero włączyć.

![u-center: przycisk Text Console i lista ramek NMEA](img/u_center_console.jpg)

*Obrazek z numerami i konsola: Nate, SparkFun Electronics, [Getting Started with U-Center for u-blox](https://learn.sparkfun.com/tutorials/getting-started-with-u-center-for-u-blox/all), licencja [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/). Pierwszy jest przerobiony, na tej samej licencji: dorysowano listę z wybraną ramką ZDA, zaznaczenie przy `UART1` oraz czerwone ramki i numery. Drugi jest bez zmian. Pokazują nowszy moduł NEO-M8P, więc w NEO-6M listy mogą wyglądać trochę inaczej.*

Inne moduły wymagają polecenia z własnej dokumentacji.

## Zalecenia

| Ryzyko | Co zrobić |
|---|---|
| **Cewka pod stałym prądem.** Podczas startu i wgrywania programu GPIO16 nie jest jeszcze wyjściem. Jeśli wejście inwertera ściągnie się wtedy do LOW, `EN` się włączy i cewka może się przegrzać. | Rezystor ok. 10 kΩ z `~EN` do 3,3 V. Karta FP2800A zaleca też układ RC ograniczający czas impulsu. |
| **ESP32 nie startuje.** Stan HIGH na GPIO12 przy starcie przełącza zasilanie pamięci na 1,8 V, a linia SDA zwykle jest podciągnięta do góry. | Jeśli problem wystąpi, przenieść SDA czujnika na inny pin, np. GPIO27, i zmienić `SCD30_SDA`. |
| **GPS blokuje start.** Stan LOW na GPIO0 przy starcie włącza tryb wgrywania, a ten pin jest połączony z RX modułu GPS. | RX to wejście i w spoczynku ma stan HIGH, więc zwykle nie przeszkadza. Gdyby zegar nie startował, odłączyć ten przewód: program go nie używa. |
| **Za niskie sygnały dla logiki 5 V.** ESP32 daje 3,3 V. | Na panelu są inwertery CD74HC14E, czyli HC, a nie HCT. Przy zasilaniu z 5 V próg może być blisko 3,3 V. Zegar działa, ale gdyby gubił sygnały, pomoże zamiana na 74HCT14. |
| **Za wysokie napięcie na pinach.** ESP32 nie toleruje 5 V. | Sygnały z GPS, SCD30, przycisków i komparatora najwyżej 3,3 V. |
| **Za słabe zasilanie.** Zegar restartuje się w kółko, a na porcie szeregowym jest `Brownout detector was triggered`. WiFi pobiera najwięcej prądu przy włączaniu. | Zasilacz co najmniej 1,5 A. Przy USB krótki kabel prosto do komputera, bez huba. Sprawdzić, czy nic nie zwiera. |

## Do sprawdzenia na płytce

- Napięcie zasilania inwerterów i rejestrów (U1, U3, U5, U6).
- Napięcie na pinie VS układów FP2800A (spodziewane od 10 do 12 V) i prąd cewek.
- Dopuszczalne napięcie na zaciskach `+VZ`.
- Który rejestr steruje kolumnami. Rysunek w `Readme.md` pokazuje X w rejestrze bliższym ESP32, a z kolejności wysyłania w kodzie wynika, że X trafia do dalszego.
- Wartości rezystorów przycisków.
- Czy GPIO0 ma połączenie z RX modułu GPS. 2 stycznia 2027 moduł w jednym zegarze nie odpowiedział na polecenia wysłane z tego pinu, w dwóch formatach (`PUBX` i `UBX`). Przyczyna nie jest znana: może to być przewód albo moduł. Zegar nie potrzebuje tego połączenia.
- Czy `~EN` ma rezystor podciągający i czy jest układ RC.

## Źródła

- Zdjęcia płytki zegara oraz panelu z obu stron
- Kod: `config.hpp`, `flipdot_interface.cpp`, `flipdot_clock_esp.ino`, `gps_interface.cpp`, `scd30_interface.cpp`, `oled_display.cpp`
- [Karta katalogowa FP2800A](https://reaktor23.org/projects/flipdot/fp2800-datasheet.pdf)
- Płytka ESP32: [pjpmarques/LOLIN-ESP32-OLED](https://github.com/pjpmarques/LOLIN-ESP32-OLED), pozostałe w części [Płytka ESP32](#płytka-esp32)
- Opisy podobnych paneli: [Hackaday](https://hackaday.io/project/180058/log/194512-how-i-drive-the-flipdots), [RevSpace](https://revspace.nl/Flipdot)
- Protokół GPS: [u-blox 6](https://microcontroller-course.web.cern.ch/Project_Material/resources/u-blox6_ReceiverDescrProtSpec_GPS.G6-SW-10018_Public.pdf), [u-blox 8/M8](https://cdn.sparkfun.com/assets/0/9/4/3/5/u-blox8-M8_ReceiverDescrProtSpec__UBX-13003221__Public.pdf)
- Zrzuty z u-center: [SparkFun](https://learn.sparkfun.com/tutorials/getting-started-with-u-center-for-u-blox/all), [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)
- Włączanie ZDA: [OzzMaker](https://ozzmaker.com/faq/how-do-i-enable-the-zda-nmea-sentence/)
- Moduł GPS: [karta NEO-6](https://microcontroller-course.web.cern.ch/Project_Material/resources/NEO6MV2_GPS_Module_Datasheet.pdf)
- [Espressif: Boot Mode Selection](https://docs.espressif.com/projects/esptool/en/latest/esp32/advanced-topics/boot-mode-selection.html)
