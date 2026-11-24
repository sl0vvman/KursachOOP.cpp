#pragma once

#include <algorithm>
#include <cctype>
#include <ctime>
#include <iostream>
#include <string>
#include <vector>

// Тип городской зоны. Задаёт базовый уровень шума и норматив.
enum class ZoneType
{
    Sleeping,
    Residential,
    Central,
    Highway,
    Industrial,
    Recreation,
    Sanitary
};

// Как в старом коде: day/night.
enum class timeOfDay
{
    day,
    night
};

inline std::string toString(ZoneType zone)
{
    switch (zone)
    {
    case ZoneType::Sleeping:    return "Sleeping";
    case ZoneType::Residential: return "Residential";
    case ZoneType::Central:     return "Central";
    case ZoneType::Highway:     return "Highway";
    case ZoneType::Industrial:  return "Industrial";
    case ZoneType::Recreation:  return "Recreation";
    case ZoneType::Sanitary:    return "Sanitary";
    }
    return "Residential";
}

inline std::string toString(timeOfDay period)
{
    return period == timeOfDay::day ? "Day" : "Night";
}

inline std::string toLowerCopy(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

inline ZoneType zoneFromString(const std::string& value)
{
    const std::string v = toLowerCopy(value);
    if (v == "sleeping")    return ZoneType::Sleeping;
    if (v == "residential") return ZoneType::Residential;
    if (v == "central")     return ZoneType::Central;
    if (v == "highway")     return ZoneType::Highway;
    if (v == "industrial")  return ZoneType::Industrial;
    if (v == "recreation")  return ZoneType::Recreation;
    if (v == "sanitary")    return ZoneType::Sanitary;
    return ZoneType::Residential;
}

// День по санитарным нормам: 7:00–23:00, ночь: 23:00–7:00.
inline timeOfDay timeOfDayFromHour(int hour)
{
    return (hour >= 7 && hour < 23) ? timeOfDay::day : timeOfDay::night;
}

// Обёртка над std::time_t, чтобы время замера передавалось явно,
// а не бралось из std::time(nullptr).
class DateTime
{
public:
    DateTime();
    explicit DateTime(std::time_t value);

    static DateTime from(int year, int month, int day, int hour = 0, int minute = 0);
    static DateTime now();

    std::time_t raw() const;

    int year() const;
    int month() const;
    int day() const;
    int hour() const;
    int minute() const;

    int dayOfWeek() const;   // 1 = понедельник, 7 = воскресенье
    bool isWeekend() const;
    timeOfDay period() const;

    DateTime plusMinutes(int minutes) const;
    DateTime plusDays(int days) const;

    std::string toIso() const;    // YYYY-MM-DD HH:MM
    std::string toDate() const;   // YYYY-MM-DD
    std::string toMonth() const;  // YYYY-MM

    bool operator<(const DateTime& other) const;
    bool operator<=(const DateTime& other) const;
    bool operator==(const DateTime& other) const;

private:
    std::time_t value_;
};

// Один замер. Из таких записей складывается временной ряд за месяц.
// Поля оставлены публичными, чтобы не плодить геттеры/сеттеры на 20 полей.
struct Metering
{
    int sensorID = 0;
    std::string sensorName;
    double decibels = 0.0;
    std::time_t meteringTime = 0;

    int districtID = 0;
    std::string districtName;
    ZoneType zone = ZoneType::Residential;
    timeOfDay period = timeOfDay::day;
    std::string pointName; // для мобильной лаборатории — точка маршрута

    double limit = 0.0;
    bool exceeded = false;
    double lmax = 0.0;

    // Вклад источников — для отчётов и будущих графиков.
    double baseDb = 0.0;
    double trafficDb = 0.0;
    double industryDb = 0.0;
    double constructionDb = 0.0;
    double naturalDb = 0.0;

    Metering();
    Metering(int sensorID, double decibels, std::time_t meteringTime);

    Metering withLimit(double newLimit) const;
    bool isNotNormalNoise(double limit) const;
    void printTo(std::ostream& out) const;
    void printExceedance(std::ostream& out) const;
};

// Точка маршрута мобильной лаборатории.
// Реальные GPS-координаты для курсовой не нужны: достаточно района,
// локальной зоны и расстояния до дороги.
struct RoutePoint
{
    int id = 0;
    std::string name;
    int districtId = 0;
    ZoneType localZone = ZoneType::Residential;
    double distanceToRoad = 50.0;
};

// Простой CSV: без внешних библиотек.
struct CsvTable
{
    std::vector<std::string> header;
    std::vector<std::vector<std::string>> rows;

    int column(const std::string& name) const;
    std::string cell(const std::vector<std::string>& row, const std::string& name) const;
};

CsvTable readCsv(const std::string& path);
void writeCsv(const std::string& path,
              const std::vector<std::string>& header,
              const std::vector<std::vector<std::string>>& rows);

std::string escapeCsv(const std::string& value);
std::vector<std::string> parseCsvLine(const std::string& line);
