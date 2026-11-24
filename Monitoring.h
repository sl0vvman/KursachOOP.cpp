#pragma once

#include "Metering.h"

#include <cstddef>
#include <map>
#include <string>
#include <vector>

class City;
class NoiseModel;
class NoiseNorm;

// Простое хранилище замеров: все данные лежат в памяти и сохраняются в CSV.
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

struct Summary
{
    int count = 0;
    double avg = 0.0;
    double min = 0.0;
    double max = 0.0;
    int exceedCount = 0;
    double exceedHours = 0.0;

    Summary();
};

struct YearMonth
{
    int year = 0;
    int month = 0;

    bool operator<(const YearMonth& other) const;
    std::string toString() const;
};

// Агрегация замеров по месяцам, годам, дням, часам и районам.
class Aggregator
{
public:
    static Summary summarize(const std::vector<Metering>& data, int stepMinutes = 10);
    static std::map<YearMonth, Summary> byMonth(const std::vector<Metering>& data,
                                                int stepMinutes = 10);
    static std::map<int, Summary> byYear(const std::vector<Metering>& data,
                                         int stepMinutes = 10);
    static std::map<int, Summary> byDayOfMonth(const std::vector<Metering>& data,
                                               int year,
                                               int month,
                                               int stepMinutes = 10);
    static std::map<int, Summary> byHour(const std::vector<Metering>& data,
                                         int year,
                                         int month,
                                         int stepMinutes = 10);
    static std::map<int, Summary> byDistrict(const std::vector<Metering>& data,
                                             int year,
                                             int month,
                                             int stepMinutes = 10);
    static std::vector<Metering> filterByMonth(const std::vector<Metering>& data,
                                               int year,
                                               int month);

private:
    static void add(Summary& summary, const Metering& m, int stepMinutes);
};

class City;

// Оркестратор: идёт по времени, опрашивает сенсоры, сохраняет все замеры
// и отдельно оповещает наблюдателей о превышениях.
class MonitoringService
{
public:
    MonitoringService(City& city,
                      NoiseNorm& norms,
                      NoiseModel& model,
                      MeteringRepository& repository);

    void poll(const DateTime& time);
    void simulate(const DateTime& from, const DateTime& to, int stepMinutes);

private:
    City& city;
    NoiseNorm& norms;
    NoiseModel& model;
    MeteringRepository& repository;
};
