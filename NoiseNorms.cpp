#include "NoiseNorms.h"

NoiseNorm::NoiseNorm()
{
    // СанПиН 2.2.4/2.1.8.10-32-2002 «Шум на рабочих местах, в помещениях
    // жилых, общественных зданий и на территории жилой застройки»
    // (с изменениями и дополнениями, пост. МЗ РБ № 115 от 16.11.2011):
    // территория жилой застройки — 55/45 дБА, промзона — 80 дБА.
    setLimit(ZoneType::Sleeping, timeOfDay::day, 55);
    setLimit(ZoneType::Sleeping, timeOfDay::night, 45);

    setLimit(ZoneType::Residential, timeOfDay::day, 55);
    setLimit(ZoneType::Residential, timeOfDay::night, 45);

    setLimit(ZoneType::Central, timeOfDay::day, 55);
    setLimit(ZoneType::Central, timeOfDay::night, 45);

    setLimit(ZoneType::Highway, timeOfDay::day, 55);
    setLimit(ZoneType::Highway, timeOfDay::night, 45);

    setLimit(ZoneType::Industrial, timeOfDay::day, 80);
    setLimit(ZoneType::Industrial, timeOfDay::night, 80);

    // Для рекреационных и санитарных зон значения уточняются по таблицам
    // действующих норм; пока используются общие 55/45.
    setLimit(ZoneType::Recreation, timeOfDay::day, 55);
    setLimit(ZoneType::Recreation, timeOfDay::night, 45);

    setLimit(ZoneType::Sanitary, timeOfDay::day, 55);
    setLimit(ZoneType::Sanitary, timeOfDay::night, 45);
}

void NoiseNorm::setLimit(ZoneType place, timeOfDay time, double db)
{
    limits[{place, time}] = db;
}

bool NoiseNorm::isExceeded(const Metering& m, ZoneType place, timeOfDay time, double& limit) const
{
    auto it = limits.find({ place, time });
    if (it != limits.end())
    {
        limit = it->second;
        return m.isNotNormalNoise(it->second);
    }
    limit = 0;
    return false;
}

bool NoiseNorm::check(Metering& m) const
{
    m.exceeded = isExceeded(m, m.zone, m.period, m.limit);
    return m.exceeded;
}
