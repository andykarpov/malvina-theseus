# Тесей / Theseus

Игра для Malvina OS: механическая мышь ищет сыр, запоминает лабиринт на реле и переучивается, когда вы двигаете стенки.
По мотивам машины «Тесей» Клода Шеннона (1950). Пока заготовка: план в [docs/PLAN.md](docs/PLAN.md).

![Стол](docs/sketches/01-style-lab.png)

```
make            # build/Theseus.mvx, нужен SDK Malvina в ../karabas-go-core-malvina/sdk
make check      # правила мыши
make sketches   # эскизы, нужен rsvg-convert
```
