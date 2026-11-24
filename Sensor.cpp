#include "Sensor.h"

#include "City.h"
#include "NoiseModel.h"

#include <algorithm>
#include <ostream>

Sensor::Sensor(int id,
               const std::string& name,
               sensorStatus status,
               District* district,
               SensorPlacement placement)
{
    this->id = id;
    this->name = name;
    this->status = status;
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

const std::string& Sensor::getName() const
{
    return name;
}

sensorStatus Sensor::getStatus() const
{
    return status;
}

District* Sensor::getDistrict() const
{
    return districtPtr;
}

const SensorPlacement& Sensor::getPlacement() const
{
    return placement;
}

bool Sensor::isActive() const
{
    return status == sensorStatus::Active;
}

void Sensor::attach(NoiseObserver* observ)
{
    observers.push_back(observ);
}

void Sensor::detach(NoiseObserver* observ)
{
    observers.erase(std::remove(observers.begin(), observers.end(), observ), observers.end());
}

void Sensor::notifyObservers(const Metering& met)
{
    for (NoiseObserver* observ : observers)
    {
        observ->MaxNoiseDetected(met);
    }
}

void Sensor::fillMetering(Metering& m,
                          const NoiseResult& result,
                          const DateTime& time,
                          const District& district,
                          ZoneType zone,
                          const std::string& pointName) const
{
    m.sensorID = id;
    m.sensorName = name;
    m.decibels = result.total;
    m.meteringTime = time.raw();

    m.districtID = district.id();
    m.districtName = district.name();
    m.zone = zone;
    m.period = time.period();
    m.pointName = pointName;

    m.lmax = result.lmax;
    m.baseDb = result.base;
    m.trafficDb = result.traffic;
    m.industryDb = result.industry;
    m.constructionDb = result.construction;
    m.naturalDb = result.natural;

    m.limit = 0;
    m.exceeded = false;
}

void Sensor::printInfo(std::ostream& out) const
{
    out << "Sensor " << id << " [" << toString(status) << "] "
        << name << ", type: " << typeName();

    if (districtPtr != nullptr)
    {
        out << ", district: " << districtPtr->name();
    }

    out << ", zone: " << toString(placement.localZone)
        << ", distance to road: " << placement.distanceToRoad << " m\n";
}

OutSideSensor::OutSideSensor(int id,
                             const std::string& name,
                             sensorStatus status,
                             District* district,
                             SensorPlacement placement)
    : Sensor(id, name, status, district, placement)
{
}

bool OutSideSensor::takeMetering(const DateTime& time,
                                 const City& city,
                                 NoiseModel& model,
                                 Metering& out)
{
    (void)city;

    if (!isActive() || getDistrict() == nullptr)
    {
        return false;
    }

    NoiseResult result = model.predict(*getDistrict(), getPlacement(), time);
    fillMetering(out, result, time, *getDistrict(), getPlacement().localZone, "");
    return true;
}

std::string OutSideSensor::typeName() const
{
    return "outside";
}

void OutSideSensor::printInfo(std::ostream& out) const
{
    Sensor::printInfo(out);
}

MobileSensor::MobileSensor(int id,
                           const std::string& name,
                           sensorStatus status,
                           District* district,
                           SensorPlacement placement)
    : Sensor(id, name, status, district, placement)
{
}

void MobileSensor::addRoutePoint(const RoutePoint& point)
{
    route.push_back(point);
}

void MobileSensor::setRoute(const std::vector<RoutePoint>& points)
{
    route = points;
}

const std::vector<RoutePoint>& MobileSensor::getRoute() const
{
    return route;
}

bool MobileSensor::takeMetering(const DateTime& time,
                                const City& city,
                                NoiseModel& model,
                                Metering& out)
{
    if (!isActive() || route.empty())
    {
        return false;
    }

    // Лаборатория работает по будням, с 9 до 17, раз в час по точке маршрута.
    if (time.isWeekend() || time.hour() < 9 || time.hour() > 17)
    {
        return false;
    }

    const int index = time.hour() - 9;
    if (index < 0 || index >= static_cast<int>(route.size()))
    {
        return false;
    }

    const RoutePoint& point = route[index];

    const District* districtPtr = city.findDistrict(point.districtId);
    if (districtPtr == nullptr)
    {
        return false;
    }

    SensorPlacement pointPlacement(point.localZone, point.distanceToRoad, 1.5);
    NoiseResult result = model.predict(*districtPtr, pointPlacement, time);
    fillMetering(out, result, time, *districtPtr, point.localZone, point.name);
    return true;
}

std::string MobileSensor::typeName() const
{
    return "mobile";
}

void MobileSensor::printInfo(std::ostream& out) const
{
    Sensor::printInfo(out);
    out << "  route points: " << route.size() << "\n";
}

Sensor* SensorFactory::createSensor(sensorType type,
                                    int id,
                                    const std::string& name,
                                    sensorStatus status,
                                    District* district,
                                    ZoneType localZone,
                                    double distanceToRoad)
{
    SensorPlacement placement(localZone, distanceToRoad, 2.0);

    if (type == sensorType::outside)
    {
        return new OutSideSensor(id, name, status, district, placement);
    }

    if (type == sensorType::mobile)
    {
        return new MobileSensor(id, name, status, district, placement);
    }

    return nullptr;
}
