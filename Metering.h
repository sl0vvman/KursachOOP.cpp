#pragma once

#include <algorithm>
#include <cctype>
#include <ctime>
#include <iostream>
#include <string>
#include <vector>

// тип городской зоны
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

// день\ночь
enum class timeOfDay
{
    day,
    night
};

inline std::string toString(ZoneType zone) //перевод в строку для csv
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

inline std::string toLowerCopy(std::string value) //перевод в единный регистор для аботы с cvs
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

inline ZoneType zoneFromString(const std::string& value) //перевод текста из cvs в зонтайп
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

// день/ночь в зависимости от времени
inline timeOfDay timeOfDayFromHour(int hour)
{
    return (hour >= 7 && hour < 23) ? timeOfDay::day : timeOfDay::night;
}

// обертка для std time для удобной работы со временем
class DateTime
{
public:
    explicit DateTime(std::time_t value);

    static DateTime from(int year, int month, int day, int hour = 0, int minute = 0);

    std::time_t raw() const;

    int year() const;
    int month() const;
    int day() const;
    int hour() const;

    int dayOfWeek() const;   // 1 - понедельник, 7 - воскресенье
    bool isWeekend() const;
    timeOfDay period() const;

    DateTime plusMinutes(int minutes) const; //течение вемени для симуляции

    std::string toIso() const; 

    bool operator<(const DateTime& other) const;

private:
    std::time_t value_;
};

// Один замер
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

    double limit = 0.0;
    bool exceeded = false;
    double lmax = 0.0;

    // доп шум от других источников 
    double baseDb = 0.0;
    double trafficDb = 0.0;
    double industryDb = 0.0;
    double constructionDb = 0.0;
    double naturalDb = 0.0;

    Metering();

    bool isNotNormalNoise(double limit) const;
    void printExceedance(std::ostream& out) const;
};

// csv 
struct CsvTable
{
    std::vector<std::string> header;
    std::vector<std::vector<std::string>> rows;

    int column(const std::string& name) const; //поиск номера колонки по имени в cvs 
    std::string cell(const std::vector<std::string>& row, const std::string& name) const; //поиск значения по строке и колонке
};

CsvTable readCsv(const std::string& path);
void writeCsv(const std::string& path, const std::vector<std::string>& header, const std::vector<std::vector<std::string>>& rows);
