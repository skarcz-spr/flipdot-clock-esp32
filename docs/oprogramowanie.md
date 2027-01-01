# Program zegara flipdot

Wersja angielska: [software.md](software.md)

Oba schematy powstały na podstawie kodu programu. Rolę każdego pliku opisuje tabela [Files](../Readme.md#files) w Readme, a piny i połączenia są w [części elektrycznej](elektryka.md).

## Moduły i przepływ danych

![Moduły programu: od GPS, czujnika SCD30, przycisków, WiFi i przeglądarki, przez pętlę główną, do matrycy, ekranu OLED i pamięci flash](img/schemat_programu.svg)

Plik PNG: [schemat_programu.png](img/schemat_programu.png)

- `flipdot_clock_esp.ino` łączy wszystkie moduły. Tylko on decyduje, co i kiedy pokazuje matryca.
- Czas z NTP pobiera biblioteka SNTP wbudowana w ESP32. Serwery podaje jej `time_server`. Program dostaje od niej informację, że czas jest ustawiony.
- `clock_name` przechowuje nazwę zegara. `ap_portal` używa jej w adresie w domowej sieci i w nazwach własnych sieci zegara. Na schemacie go nie ma.
- Własne ustawienia zapisują w pamięci flash także `wifi_manager`, `dhcp_filter`, `time_server`, `clock_name` i `ap_portal`.
- `update_page` zapisuje nowy program w wolnym miejscu pamięci flash, obok działającego.
- `test_page` pokazuje stan zegara w przeglądarce i uruchamia próby, a `messages` przechowuje dla niej ostatnie komunikaty ([opis w Readme](../Readme.md#test-page)). Pliku `messages` nie ma na schemacie.
- `config.hpp` ma piny, czasy i wartości domyślne dla pozostałych plików. `util.h` ma małe funkcje pomocnicze. Na schemacie ich nie ma.

## Pętla główna

![Pętla główna: start, czekanie na czas i sześć powtarzanych kroków, a pod nimi obsługa tła, odbiór z GPS i kolejność ekranów na matrycy](img/petla_glowna.svg)

Plik PNG: [petla_glowna.png](img/petla_glowna.png)

Obraz zmienia się co 5 sekund, ale przyciski i sieć są sprawdzane co ok. 50 ms. Dlatego naciśnięcie przycisku działa od razu.

Obracanie kropek zatrzymuje pętlę: pełna zmiana ekranu trwa prawie sekundę. Linie z GPS są w tym czasie nadal odbierane, bo odbiór działa obok pętli.

Na schematach nie ma watchdoga (`watchdog.cpp`, [opis w Readme](../Readme.md#watchdog)). Dostaje sygnał przy każdej obsłudze tła, a gdy nie ma go przez 30 sekund, restartuje zegar.
