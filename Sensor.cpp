#include "Sensor.h"

#include "City.h"
#include "NoiseModel.h"

#include <ostream>

Sensor::Sensor(int id, const std::string& name, District* district, SensorPlacement placement)
{
    this->id = id;
    this->name = name;
    this->districtPtr = district;
    this->placement = placement;
}

Sensor::~Sensor()
{
}

int Sensor::getID() const
{
    return id;
}

SensorPlacement::SensorPlacement(ZoneType zone, double distance): localZone(zone), distanceToRoad(distance) {}

const std::string& Sensor::getName() const
{
    return name;
}

District* Sensor::getDistrict() const
{
    return districtPtr;
}

const SensorPlacement& Sensor::getPlacement() const
{
    return placement;
}

void Sensor::attach(NoiseObserver* observ)
{
    observers.push_back(observ);
}

void Sensor::notifyObservers(const Metering& met)
{
    for (NoiseObserver* observ : observers)
    {
        observ->MaxNoiseDetected(met);
    }
}

void Sensor::fillMetering(Metering& m, const NoiseResult& result, const DateTime& time) const
{
    m.sensorID = id;
    m.sensorName = name;
    m.decibels = result.total;
    m.meteringTime = time.raw();

    m.districtID = districtPtr->id();
    m.districtName = districtPtr->name();
    m.zone = placement.localZone;
    m.period = time.period();

    m.lmax = result.lmax;
    m.baseDb = result.base;
    m.trafficDb = result.traffic;
    m.industryDb = result.industry;
    m.constructionDb = result.construction;
    m.naturalDb = result.natural;

    m.limit = 0;
    m.exceeded = false;
}

bool Sensor::takeMetering(const DateTime& time, NoiseModel& model, Metering& out)
{
    if (districtPtr == nullptr)
    {
        return false;
    }

    const NoiseResult result = model.predict(*districtPtr, placement, time);
    fillMetering(out, result, time);
    return true;
}

void Sensor::printInfo(std::ostream& out) const
{
    out << "Пост " << id << ": " << name;

    if (districtPtr != nullptr)
    {
        out << ", район: " << districtPtr->name();
    }

    out << ", зона: " << toString(placement.localZone)
        << ", до дороги: " << placement.distanceToRoad << " м\n";
}
