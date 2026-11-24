#include "Metering.h"

#include <fstream>
#include <ostream>
#include <sstream>

namespace
{
std::tm localTm(std::time_t value)
{
    std::tm result{};
    localtime_r(&value, &result);
    return result;
}
} // namespace

DateTime::DateTime()
    : value_(0)
{
}

DateTime::DateTime(std::time_t value)
    : value_(value)
{
}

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

DateTime DateTime::now()
{
    return DateTime(std::time(nullptr));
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

int DateTime::minute() const
{
    return localTm(value_).tm_min;
}

int DateTime::dayOfWeek() const
{
    const int wday = localTm(value_).tm_wday; // 0 = воскресенье
    return wday == 0 ? 7 : wday;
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

DateTime DateTime::plusDays(int days) const
{
    return plusMinutes(days * 24 * 60);
}

std::string DateTime::toIso() const
{
    const std::tm tm = localTm(value_);
    char buffer[32]{};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &tm);
    return buffer;
}

std::string DateTime::toDate() const
{
    const std::tm tm = localTm(value_);
    char buffer[16]{};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &tm);
    return buffer;
}

std::string DateTime::toMonth() const
{
    const std::tm tm = localTm(value_);
    char buffer[16]{};
    std::strftime(buffer, sizeof(buffer), "%Y-%m", &tm);
    return buffer;
}

bool DateTime::operator<(const DateTime& other) const
{
    return value_ < other.value_;
}

bool DateTime::operator<=(const DateTime& other) const
{
    return value_ <= other.value_;
}

bool DateTime::operator==(const DateTime& other) const
{
    return value_ == other.value_;
}

Metering::Metering()
{
}

Metering::Metering(int sensorID, double decibels, std::time_t meteringTime)
{
    this->sensorID = sensorID;
    this->decibels = decibels;
    this->meteringTime = meteringTime;
}

Metering Metering::withLimit(double newLimit) const
{
    Metering copy = *this;
    copy.limit = newLimit;
    return copy;
}

bool Metering::isNotNormalNoise(double limit) const
{
    return decibels > limit;
}

void Metering::printTo(std::ostream& out) const
{
    out << "Sensor " << sensorID << ": " << decibels << " dB\n";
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

std::string escapeCsv(const std::string& value)
{
    if (value.find(',') == std::string::npos
        && value.find('"') == std::string::npos
        && value.find('\n') == std::string::npos)
    {
        return value;
    }

    std::string result = "\"";
    for (char c : value)
    {
        if (c == '"')
        {
            result += "\"\"";
        }
        else
        {
            result += c;
        }
    }
    result += "\"";
    return result;
}

std::vector<std::string> parseCsvLine(const std::string& line)
{
    std::vector<std::string> fields;
    std::string field;
    bool inQuotes = false;

    for (std::size_t i = 0; i < line.size(); ++i)
    {
        const char c = line[i];

        if (inQuotes)
        {
            if (c == '"')
            {
                if (i + 1 < line.size() && line[i + 1] == '"')
                {
                    field += '"';
                    ++i;
                }
                else
                {
                    inQuotes = false;
                }
            }
            else
            {
                field += c;
            }
        }
        else
        {
            if (c == '"')
            {
                inQuotes = true;
            }
            else if (c == ',')
            {
                fields.push_back(field);
                field.clear();
            }
            else
            {
                field += c;
            }
        }
    }

    fields.push_back(field);
    return fields;
}

CsvTable readCsv(const std::string& path)
{
    CsvTable table;
    std::ifstream input(path.c_str());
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
    table.header = parseCsvLine(line);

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
        table.rows.push_back(parseCsvLine(line));
    }

    return table;
}

void writeCsv(const std::string& path,
              const std::vector<std::string>& header,
              const std::vector<std::vector<std::string>>& rows)
{
    std::ofstream output(path.c_str());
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
        output << escapeCsv(header[i]);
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
            output << escapeCsv(row[i]);
        }
        output << "\n";
    }
}
