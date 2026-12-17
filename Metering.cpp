#include "Metering.h"

#include <fstream>
#include <ostream>

namespace // вспомогательные функции для модуля в анонимном нэймспейсе чтобы не захломлять интерфейс модуля
{
std::tm localTm(std::time_t value) //время в удобном для человека формате
{
    std::tm result{};
    localtime_r(&value, &result);
    return result;
}

std::vector<std::string> splitCsvLine(const std::string& line) // разделить cvs сторку поэлементнно 
{
    std::vector<std::string> fields;
    std::string field;

    for (char c : line)
    {
        if (c == ',')
        {
            fields.push_back(field);
            field.clear();
        }
        else
        {
            field += c;
        }
    }

    fields.push_back(field);
    return fields;
}
} 

DateTime::DateTime(std::time_t value): value_(value) {}

DateTime DateTime::from(int year, int month, int day, int hour, int minute)
{
    std::tm tm{};
    tm.tm_year = year - 1900;
    tm.tm_mon = month - 1;
    tm.tm_mday = day;
    tm.tm_hour = hour;
    tm.tm_min = minute;
    tm.tm_sec = 0;
    tm.tm_isdst = -1;
    return DateTime(std::mktime(&tm));
}

std::time_t DateTime::raw() const
{
    return value_;
}

int DateTime::year() const
{
    return localTm(value_).tm_year + 1900;
}

int DateTime::month() const
{
    return localTm(value_).tm_mon + 1;
}

int DateTime::day() const
{
    return localTm(value_).tm_mday;
}

int DateTime::hour() const
{
    return localTm(value_).tm_hour;
}

int DateTime::dayOfWeek() const //перевод в iso обозначения дней недели 
{
    const int wday = localTm(value_).tm_wday; 

    if (wday == 0) 
    {
        return 7; 
    }

    return wday;  
}


bool DateTime::isWeekend() const
{
    return dayOfWeek() >= 6;
}

timeOfDay DateTime::period() const
{
    return timeOfDayFromHour(hour());
}

DateTime DateTime::plusMinutes(int minutes) const
{
    return DateTime(value_ + static_cast<std::time_t>(minutes) * 60);
}

std::string DateTime::toIso() const
{
    const std::tm tm = localTm(value_);
    char buffer[32]{};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &tm);
    return buffer;
}

bool DateTime::operator<(const DateTime& other) const
{
    return value_ < other.value_;
}

Metering::Metering()
{
}

bool Metering::isNotNormalNoise(double limit) const
{
    return decibels > limit;
}

void Metering::printExceedance(std::ostream& out) const
{
    out << "Sensor " << sensorID << " (" << districtName << "): "
        << decibels << " dB (limit " << limit
        << " dB, excess " << decibels - limit << " dB)\n";
}

int CsvTable::column(const std::string& name) const
{
    for (int i = 0; i < static_cast<int>(header.size()); ++i)
    {
        if (header[i] == name)
        {
            return i;
        }
    }
    return -1;
}

std::string CsvTable::cell(const std::vector<std::string>& row, const std::string& name) const
{
    const int index = column(name);
    if (index < 0 || index >= static_cast<int>(row.size()))
    {
        return "";
    }
    return row[index];
}

CsvTable readCsv(const std::string& path)
{
    CsvTable table;
    std::ifstream input(path);
    if (!input.is_open())
    {
        return table;
    }

    std::string line;
    if (!std::getline(input, line))
    {
        return table;
    }

    if (!line.empty() && line.back() == '\r')
    {
        line.pop_back();
    }
    table.header = splitCsvLine(line);

    while (std::getline(input, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        if (line.empty())
        {
            continue;
        }
        table.rows.push_back(splitCsvLine(line));
    }

    return table;
}

void writeCsv(const std::string& path, const std::vector<std::string>& header, const std::vector<std::vector<std::string>>& rows)
{
    std::ofstream output(path);
    if (!output.is_open())
    {
        return;
    }

    for (std::size_t i = 0; i < header.size(); ++i)
    {
        if (i > 0)
        {
            output << ",";
        }
        output << header[i];
    }
    output << "\n";

    for (const std::vector<std::string>& row : rows)
    {
        for (std::size_t i = 0; i < row.size(); ++i)
        {
            if (i > 0)
            {
                output << ",";
            }
            output << row[i];
        }
        output << "\n";
    }
}
