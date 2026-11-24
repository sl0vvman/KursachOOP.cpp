# Мониторинг шума в городе (Минск)

Курсовая работа по ООП. Программа имитирует городскую сеть шумовых постов:
считает уровни шума по районам Минска за выбранный период, сохраняет замеры
и строит отчёты по месяцам, годам, дням, часам и районам.

GUI и графиков пока нет: данные выгружаются в CSV, графики можно построить
в Excel/LibreOffice.

## Сборка и запуск

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/KursovRabotaTheme9
```

В Qt Creator откройте `CMakeLists.txt`. Если программа запускается из папки
сборки, она сама ищет `data` в `../data` и `../../data`.

## Структура

В корне 8 модулей, каждый — пара `.h`/`.cpp`:

| Модуль | Что внутри |
|---|---|
| `Metering` | `Metering`, `DateTime`, зоны, `RoutePoint`, CSV-утилиты |
| `NoiseNorms` | `NoiseNorm` |
| `observer` | `NoiseObserver`, `NoiseAlert`, `NoiseLogger` |
| `Sensor` | `Sensor`, `OutSideSensor`, `MobileSensor`, `SensorFactory` |
| `City` | `City`, `District`, `DistrictProfile`, `CityConfigLoader` |
| `NoiseModel` | `NoiseModel` и источники шума |
| `Monitoring` | `MeteringRepository`, `Aggregator`, `MonitoringService` |
| `main.cpp` | консольное меню и отчёты |

Данные города лежат в `data/`. Результаты пишутся в `out/`.

## Меню

```text
1. Показать город и посты
2. Добавить стационарный пост
3. Добавить мобильную лабораторию
4. Задать маршрут мобильной лаборатории
5. Запустить симуляцию
6. Отчёты
7. Сохранить конфигурацию
8. Загрузить конфигурацию
0. Выход
```

Пример: пункт `5`, начало `2026-09-01`, конец `2026-12-01`, шаг `10`
минут. Период и шаг вводятся вручную.

## Что умеет

- 9 официальных районов Минска.
- 18 стационарных постов и одна мобильная лаборатория с 8 точками.
- Добавление постов и маршрутов в запущенной программе.
- Сохранение и загрузка конфигурации в CSV.
- Симуляция за любой период с любым шагом.
- Отчёты по месяцам, годам, дням, часам, районам.
- Отдельный отчёт по мобильной лаборатории: среднее, максимум и превышения
  по каждой точке маршрута.
- Сравнение двух месяцев.
- Экспорт `out/measurements.csv`, `out/monthly.csv`, `out/yearly.csv`,
  `out/mobile_points.csv`.
- Лог превышений `out/exceedances.log`.

## Форматы CSV

`data/districts.csv`:

```text
id,name,zone,population_density,traffic_intensity,heavy_share,speed_kmh,industry_db,construction_db,green_fraction
```

`data/sensors.csv`:

```text
id,district_id,kind,name,local_zone,distance_to_road_m,status
```

`kind` — `outside` или `mobile`, `status` — `active` или `inactive`.

`data/route_points.csv`:

```text
point_id,lab_id,name,district_id,local_zone,distance_to_road_m
```

`out/measurements.csv`:

```text
timestamp,sensor_id,sensor_name,district_id,district_name,zone,period,point_name,dba,lmax,limit,exceeded,base_db,traffic_db,industry_db,construction_db,natural_db
```

`out/mobile_points.csv` — сводка по точкам маршрута мобильной лаборатории:
точка, район, зона, количество замеров, среднее, минимум, максимум,
превышения.

## Модель

```text
L = базовый уровень зоны
  + транспорт
  + производство
  + стройка
  + погода
  + случайный разброс
```

Транспорт зависит от интенсивности, доли грузовых, расстояния до дороги,
часа и дня недели. Производство и стройка работают только днём и по будням.
Есть сезонный коэффициент, чтобы месяцы отличались.

## Нормативы

- Жилая территория: 55/45 дБА (день/ночь).
- Промзона: 80 дБА.
- День: 7:00–23:00, ночь: 23:00–7:00.

Источник: СанПиН 2.2.4/2.1.8.10-32-2002 «Шум на рабочих местах, в помещениях
жилых, общественных зданий и на территории жилой застройки» (с изменениями
и дополнениями, пост. МЗ РБ № 115 от 16.11.2011). Для рекреационных и
санитарных зон значения уточняются по таблицам первоисточника.

## ООП

- `City` → `District` → `Sensor` — композиция и владение.
- `Sensor` → `OutSideSensor`, `MobileSensor` — наследование и полиморфизм.
- `NoiseSource` → `TrafficSource`, `IndustrialSource`,
  `ConstructionSource`, `NaturalSource` — источники шума.
- `NoiseObserver` → `NoiseAlert`, `NoiseLogger` — наблюдатель.
- `SensorFactory` — создание сенсоров.
- `CityConfigLoader` — загрузка/сохранение города.
- `MonitoringService` — цикл: замер → норма → сохранение → оповещение.

Владение сырыми указателями:

- `City` удаляет районы;
- `District` удаляет сенсоры;
- `NoiseModel` удаляет источники шума;
- наблюдателями владеет приложение.
