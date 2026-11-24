#include "Monitoring.h"

#include "City.h"
#include "NoiseModel.h"
#include "NoiseNorms.h"
#include "Sensor.h"

#include <cstdio>
#include <cstdlib>

void MeteringRepository::add(const Metering& metering)
{
    data.push_back(metering);
}

const std::vector<Metering>& MeteringRepository::all() const
{
    return data;
}

std::size_t MeteringRepository::size() const
{
    return data.size();
}

void MeteringRepository::clear()
{
    data.clear();
}

bool MeteringRepository::saveToCsv(const std::string& path) const
{
    std::vector<std::vector<std::string>> rows;

    for (const Metering& m : data)
    {
        rows.push_back({
            std::to_string(static_cast<long long>(m.meteringTime)),
            std::to_string(m.sensorID),
            m.sensorName,
            std::to_string(m.districtID),
            m.districtName,
            toString(m.zone),
            toString(m.period),
            m.pointName,
            std::to_string(m.decibels),
            std::to_string(m.lmax),
            std::to_string(m.limit),
            m.exceeded ? "1" : "0",
            std::to_string(m.baseDb),
            std::to_string(m.trafficDb),
            std::to_string(m.industryDb),
            std::to_string(m.constructionDb),
            std::to_string(m.naturalDb)
        });
    }

    writeCsv(path,
             { "timestamp", "sensor_id", "sensor_name", "district_id",
               "district_name", "zone", "period", "point_name", "dba",
               "lmax", "limit", "exceeded", "base_db", "traffic_db",
               "industry_db", "construction_db", "natural_db" },
             rows);

    return true;
}

bool MeteringRepository::loadFromCsv(const std::string& path)
{
    const CsvTable table = readCsv(path);
    if (table.header.empty())
    {
        return false;
    }

    data.clear();

    for (const std::vector<std::string>& row : table.rows)
    {
        Metering m;
        m.meteringTime = static_cast<std::time_t>(
            std::atoll(table.cell(row, "timestamp").c_str()));
        m.sensorID = std::atoi(table.cell(row, "sensor_id").c_str());
        m.sensorName = table.cell(row, "sensor_name");
        m.districtID = std::atoi(table.cell(row, "district_id").c_str());
        m.districtName = table.cell(row, "district_name");
        m.zone = zoneFromString(table.cell(row, "zone"));
        m.period = toLowerCopy(table.cell(row, "period")) == "night"
                       ? timeOfDay::night
                       : timeOfDay::day;
        m.pointName = table.cell(row, "point_name");
        m.decibels = std::atof(table.cell(row, "dba").c_str());
        m.lmax = std::atof(table.cell(row, "lmax").c_str());
        m.limit = std::atof(table.cell(row, "limit").c_str());
        m.exceeded = table.cell(row, "exceeded") == "1";
        m.baseDb = std::atof(table.cell(row, "base_db").c_str());
        m.trafficDb = std::atof(table.cell(row, "traffic_db").c_str());
        m.industryDb = std::atof(table.cell(row, "industry_db").c_str());
        m.constructionDb = std::atof(table.cell(row, "construction_db").c_str());
        m.naturalDb = std::atof(table.cell(row, "natural_db").c_str());
        data.push_back(m);
    }

    return true;
}

Summary::Summary()
{
}

bool YearMonth::operator<(const YearMonth& other) const
{
    if (year != other.year)
    {
        return year < other.year;
    }
    return month < other.month;
}

std::string YearMonth::toString() const
{
    char buffer[16]{};
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d", year, month);
    return buffer;
}

void Aggregator::add(Summary& summary, const Metering& m, int stepMinutes)
{
    if (summary.count == 0)
    {
        summary.min = m.decibels;
        summary.max = m.decibels;
    }

    ++summary.count;
    summary.avg += m.decibels;

    if (m.decibels < summary.min)
    {
        summary.min = m.decibels;
    }
    if (m.decibels > summary.max)
    {
        summary.max = m.decibels;
    }

    if (m.exceeded)
    {
        ++summary.exceedCount;
        summary.exceedHours += stepMinutes / 60.0;
    }
}

Summary Aggregator::summarize(const std::vector<Metering>& data, int stepMinutes)
{
    Summary summary;

    for (const Metering& m : data)
    {
        add(summary, m, stepMinutes);
    }

    if (summary.count > 0)
    {
        summary.avg /= summary.count;
    }

    return summary;
}

std::map<YearMonth, Summary> Aggregator::byMonth(const std::vector<Metering>& data,
                                                 int stepMinutes)
{
    std::map<YearMonth, Summary> result;

    for (const Metering& m : data)
    {
        const DateTime date(m.meteringTime);
        const YearMonth key{ date.year(), date.month() };
        add(result[key], m, stepMinutes);
    }

    for (auto& item : result)
    {
        if (item.second.count > 0)
        {
            item.second.avg /= item.second.count;
        }
    }

    return result;
}

std::map<int, Summary> Aggregator::byYear(const std::vector<Metering>& data,
                                          int stepMinutes)
{
    std::map<int, Summary> result;

    for (const Metering& m : data)
    {
        const DateTime date(m.meteringTime);
        add(result[date.year()], m, stepMinutes);
    }

    for (auto& item : result)
    {
        if (item.second.count > 0)
        {
            item.second.avg /= item.second.count;
        }
    }

    return result;
}

std::vector<Metering> Aggregator::filterByMonth(const std::vector<Metering>& data,
                                                int year,
                                                int month)
{
    std::vector<Metering> result;

    for (const Metering& m : data)
    {
        const DateTime date(m.meteringTime);
        if (date.year() == year && date.month() == month)
        {
            result.push_back(m);
        }
    }

    return result;
}

std::map<int, Summary> Aggregator::byDayOfMonth(const std::vector<Metering>& data,
                                                int year,
                                                int month,
                                                int stepMinutes)
{
    std::map<int, Summary> result;
    const std::vector<Metering> filtered = filterByMonth(data, year, month);

    for (const Metering& m : filtered)
    {
        const DateTime date(m.meteringTime);
        add(result[date.day()], m, stepMinutes);
    }

    for (auto& item : result)
    {
        if (item.second.count > 0)
        {
            item.second.avg /= item.second.count;
        }
    }

    return result;
}

std::map<int, Summary> Aggregator::byHour(const std::vector<Metering>& data,
                                          int year,
                                          int month,
                                          int stepMinutes)
{
    std::map<int, Summary> result;
    const std::vector<Metering> filtered = filterByMonth(data, year, month);

    for (const Metering& m : filtered)
    {
        const DateTime date(m.meteringTime);
        add(result[date.hour()], m, stepMinutes);
    }

    for (auto& item : result)
    {
        if (item.second.count > 0)
        {
            item.second.avg /= item.second.count;
        }
    }

    return result;
}

std::map<int, Summary> Aggregator::byDistrict(const std::vector<Metering>& data,
                                              int year,
                                              int month,
                                              int stepMinutes)
{
    std::map<int, Summary> result;
    const std::vector<Metering> filtered = filterByMonth(data, year, month);

    for (const Metering& m : filtered)
    {
        add(result[m.districtID], m, stepMinutes);
    }

    for (auto& item : result)
    {
        if (item.second.count > 0)
        {
            item.second.avg /= item.second.count;
        }
    }

    return result;
}

MonitoringService::MonitoringService(City& city,
                                     NoiseNorm& norms,
                                     NoiseModel& model,
                                     MeteringRepository& repository)
    : city(city)
    , norms(norms)
    , model(model)
    , repository(repository)
{
}

void MonitoringService::poll(const DateTime& time)
{
    const std::vector<Sensor*> sensors = city.allSensors();

    for (Sensor* sensorPtr : sensors)
    {
        Metering metering;
        if (!sensorPtr->takeMetering(time, city, model, metering))
        {
            continue;
        }

        norms.check(metering);
        repository.add(metering);

        if (metering.exceeded)
        {
            sensorPtr->notifyObservers(metering);
        }
    }
}

void MonitoringService::simulate(const DateTime& from,
                                 const DateTime& to,
                                 int stepMinutes)
{
    if (stepMinutes <= 0 || !(from < to))
    {
        return;
    }

    for (DateTime time = from; time < to; time = time.plusMinutes(stepMinutes))
    {
        poll(time);
    }
}
