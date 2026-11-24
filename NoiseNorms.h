#pragma once

#include "Metering.h"

#include <map>
#include <tuple>

struct Limits
{
    ZoneType place;
    timeOfDay time;

    bool operator<(const Limits& other) const
    {
        return std::tie(place, time) < std::tie(other.place, other.time);
    }
};

// Нормативы по зонам и времени суток.
class NoiseNorm
{
private:
    std::map<Limits, double> limits;

public:
    NoiseNorm();

    void setLimit(ZoneType place, timeOfDay time, double db);
    bool isExceeded(const Metering& m, ZoneType place, timeOfDay time, double& limit) const;
    bool check(Metering& m) const;
};
