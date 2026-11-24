#include "NoiseModel.h"

#include "City.h"
#include "Sensor.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace
{
double trafficFactor(const DateTime& time)
{
    const int hour = time.hour();
    double factor = 0.25;

    if (hour >= 7 && hour <= 9)
    {
        factor = 1.3;
    }
    else if (hour >= 17 && hour <= 19)
    {
        factor = 1.4;
    }
    else if (hour >= 10 && hour <= 16)
    {
        factor = 0.9;
    }
    else if (hour >= 20 && hour <= 22)
    {
        factor = 0.7;
    }
    else if (hour == 6)
    {
        factor = 0.5;
    }

    if (time.isWeekend())
    {
        factor *= 0.6;
    }

    // Небольшая сезонность: летом активность выше, зимой ниже.
    switch (time.month())
    {
    case 12:
    case 1:
    case 2:  factor *= 0.80; break;
    case 3:
    case 11: factor *= 0.90; break;
    case 4:
    case 10: factor *= 0.95; break;
    case 5:
    case 9:  factor *= 1.00; break;
    case 6:
    case 7:
    case 8:  factor *= 1.08; break;
    default: break;
    }

    return factor;
}
} // namespace

NoiseSource::~NoiseSource()
{
}

double TrafficSource::contribution(const NoiseContext& ctx) const
{
    const DistrictProfile& profile = ctx.district.profile();
    const double traffic = profile.trafficIntensity * trafficFactor(ctx.time);
    const double distance = std::max(ctx.placement.distanceToRoad, 5.0);

    const double value = 10.0 * std::log10(traffic / 100.0 + 1.0)
                       + 4.0 * profile.heavyShare
                       + 10.0 * std::log10(20.0 / distance);

    return std::max(0.0, value);
}

SourceKind TrafficSource::kind() const
{
    return SourceKind::Traffic;
}

std::string TrafficSource::name() const
{
    return "traffic";
}

double IndustrialSource::contribution(const NoiseContext& ctx) const
{
    if (ctx.time.isWeekend())
    {
        return 0.0;
    }

    const int hour = ctx.time.hour();
    if (hour < 8 || hour >= 18)
    {
        return 0.0;
    }

    return ctx.district.profile().industryDb;
}

SourceKind IndustrialSource::kind() const
{
    return SourceKind::Industry;
}

std::string IndustrialSource::name() const
{
    return "industry";
}

double ConstructionSource::contribution(const NoiseContext& ctx) const
{
    if (ctx.time.isWeekend())
    {
        return 0.0;
    }

    const int hour = ctx.time.hour();
    if (hour < 8 || hour >= 18)
    {
        return 0.0;
    }

    return ctx.district.profile().constructionDb;
}

SourceKind ConstructionSource::kind() const
{
    return SourceKind::Construction;
}

std::string ConstructionSource::name() const
{
    return "construction";
}

double NaturalSource::contribution(const NoiseContext& ctx) const
{
    double value = 0.3 * ctx.windSpeed;
    if (ctx.isRaining)
    {
        value += 2.0;
    }
    return value;
}

SourceKind NaturalSource::kind() const
{
    return SourceKind::Natural;
}

std::string NaturalSource::name() const
{
    return "natural";
}

NoiseModel::NoiseModel()
{
    // Фиксируем seed, чтобы прогоны и тесты были воспроизводимыми.
    std::srand(42);

    sources.push_back(new TrafficSource());
    sources.push_back(new IndustrialSource());
    sources.push_back(new ConstructionSource());
    sources.push_back(new NaturalSource());
}

NoiseModel::~NoiseModel()
{
    for (NoiseSource* sourcePtr : sources)
    {
        delete sourcePtr;
    }
    sources.clear();
}

double NoiseModel::baseLevel(ZoneType zone, timeOfDay period) const
{
    double value = 38.0;

    switch (zone)
    {
    case ZoneType::Sleeping:    value = 30.0; break;
    case ZoneType::Residential: value = 34.0; break;
    case ZoneType::Central:     value = 37.0; break;
    case ZoneType::Highway:     value = 38.0; break;
    case ZoneType::Industrial:  value = 40.0; break;
    case ZoneType::Recreation:  value = 27.0; break;
    case ZoneType::Sanitary:    value = 32.0; break;
    }

    if (period == timeOfDay::night)
    {
        value -= 2.0;
    }

    return value;
}

NoiseResult NoiseModel::predict(const District& district,
                                const SensorPlacement& placement,
                                const DateTime& time)
{
    const double windSpeed = (std::rand() % 80) / 10.0;
    const bool isRaining = (std::rand() % 100) < 15;

    NoiseContext ctx{ time, district, placement, windSpeed, isRaining };

    NoiseResult result;
    result.base = baseLevel(placement.localZone, time.period());

    for (NoiseSource* sourcePtr : sources)
    {
        const double value = sourcePtr->contribution(ctx);

        switch (sourcePtr->kind())
        {
        case SourceKind::Traffic:      result.traffic = value; break;
        case SourceKind::Industry:     result.industry = value; break;
        case SourceKind::Construction: result.construction = value; break;
        case SourceKind::Natural:      result.natural = value; break;
        }
    }

    const double noise = ((std::rand() / static_cast<double>(RAND_MAX)) - 0.5) * 4.0;
    result.total = result.base + result.traffic + result.industry
                 + result.construction + result.natural + noise;

    result.total = std::max(20.0, std::min(110.0, result.total));
    result.lmax = result.total + 2.0 + (std::rand() % 40) / 10.0;

    return result;
}
