#pragma once

#include "Metering.h"

#include <map>
#include <tuple> //для кортежей

struct Limits
{
    ZoneType place;
    timeOfDay time;

    bool operator<(const Limits& other) const //для возможности сравнения типа лимитс (для отсортировоности в map)
    {
        return std::tie(place, time) < std::tie(other.place, other.time);
    }
};

// допустимые нормативы по зоне
class NoiseNorm
{
private:
    std::map<Limits, double> limits;

public:
    NoiseNorm();

    void setLimit(ZoneType place, timeOfDay time, double db); //добавить сменить\норматив
    bool isExceeded(const Metering& m, ZoneType place, timeOfDay time, double& limit) const; //поиск норматива\запись в лимит\вывод предупреждения при превышении
    bool check(Metering& m) const; //поиск норматива\запись значнеий в metering 
};
