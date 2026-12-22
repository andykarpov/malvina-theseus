# Тесей / Theseus

Игра для Malvina OS: механическая мышь ищет сыр, запоминает лабиринт на реле и переучивается, когда вы двигаете стенки.
По мотивам машины «Тесей» Клода Шеннона (1950). Свободный стол от 5 × 5 до 8 × 8 и 24 головоломки. План и решения: [docs/PLAN.md](docs/PLAN.md).

Ставится из «Каталога программ» Malvina OS (0.12 или новее, нужна карта SD2).

*Theseus is a game for Malvina OS on the Karabas boards: a mechanical mouse looks for the cheese and learns the maze by relays, after
Claude Shannon's machine of 1950. A free table and 24 puzzles; Russian and English. Install it from the Catalogue of Malvina OS.*

![Стол](docs/sketches/01-style-lab.png)

```
make            # build/Theseus.mvx, нужен SDK Malvina в ../karabas-go-core-malvina/sdk
make check      # правила мыши, все головоломки перебором
make card       # build/card/malvina: скопировать на карту SD2 в /malvina
make scene      # игра в эмуляторе, мышью: стол и все головоломки
make sketches   # эскизы, нужен rsvg-convert
```

На столе щелчок между клетками ставит и убирает стенку, мышь и сыр перетаскиваются. Пробел — пуск и стоп, → — шаг,
Home — мышь на старт, Esc — в меню. В головоломках перетаскиваются только жёлтые стенки.

Лицензия: GPL-3.0.
