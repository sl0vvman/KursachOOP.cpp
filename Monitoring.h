#pragma once

#include "Metering.h"

#include <cstddef>
#include <map>
#include <string>
#include <vector>

class City;
class NoiseModel;
class NoiseNorm;

// хранилище замеров(доступ к замерам и запись/чтение cvs)
class MeteringRepository
{
public:
    void add(const Metering& metering);
    const std::vector<Metering>& all() const;
    std::size_t size() const;
    void clear();

    bool saveToCsv(const std::string& path) const;
    bool loadFromCsv(const std::string& path);

private:
    std::vector<Metering> data;
};

//контейнер для замеров группы(за месяц, конкретный район) 
struct Summary
{
    int count = 0;
    double avg = 0.0;
    double min = 0.0;
    double max = 0.0;
    int exceedCount = 0;
    double exceedHours = 0.0;

    void finish();
};

//для групировки по дате
struct YearMonth
{
    int year = 0;
    int month = 0;

    //сравнение для map 
    bool operator<(const YearMonth& other) const;
    //в yyyy-mm формат для отчетов 
    std::string toString() const;
};

// агрегация замеров по месяцам, годам и районам.
class Aggregator
{
public:
    //общая сводка по всем замерам
    static Summary summarize(const std::vector<Metering>& data, int stepMinutes = 10);
    //с разбивкой по месяцам 
    static std::map<YearMonth, Summary> byMonth(const std::vector<Metering>& data, int stepMinutes = 10);
    //по годам 
    static std::map<int, Summary> byYear(const std::vector<Metering>& data, int stepMinutes = 10);
    //отчет за месяц по районам
    static std::map<int, Summary> byDistrict(const std::vector<Metering>& data, int year, int month, int stepMinutes = 10);
    //возвращает новый вектор с замерами за конкретный месяц 
    static std::vector<Metering> filterByMonth(const std::vector<Metering>& data, int year, int month);

private:
    //добавляет один замер в summary
    static void add(Summary& summary, const Metering& m, int stepMinutes);
};

// главн управляющий класс, идёт по времени, опрашивает сенсоры, сохраняет все замеры
// оповещает наблюдателей о превышениях
class MonitoringService
{
public:
    MonitoringService(City& city, NoiseNorm& norms, NoiseModel& model, MeteringRepository& repository);

    //один замер всех датчиков
    void poll(const DateTime& time);
    //прогон симуляции за период
    void simulate(const DateTime& from, const DateTime& to, int stepMinutes);

private:
    City& city;
    NoiseNorm& norms;
    NoiseModel& model;
    MeteringRepository& repository;
};
