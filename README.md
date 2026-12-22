# Тесей / Theseus

Игра для Malvina OS: механическая мышь ищет сыр, запоминает лабиринт на реле и переучивается, когда вы двигаете стенки.
По мотивам машины «Тесей» Клода Шеннона (1950). Готов стол, головоломки впереди: план в [docs/PLAN.md](docs/PLAN.md).

![Стол](docs/sketches/01-style-lab.png)

```
make            # build/Theseus.mvx, нужен SDK Malvina в ../karabas-go-core-malvina/sdk
make check      # правила мыши
make card       # build/card/malvina: скопировать на карту SD2 в /malvina
make scene      # стол в эмуляторе, мышью
make sketches   # эскизы, нужен rsvg-convert
```

Щелчок между клетками ставит и убирает стенку, мышь и сыр перетаскиваются. Пробел — пуск и стоп, → — шаг,
Home — мышь на старт, Esc — выход.

Лицензия: GPL-3.0.
