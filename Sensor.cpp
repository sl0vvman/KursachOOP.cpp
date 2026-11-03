#include "Sensor.h"
#include <algorithm>
#include <ctime>
#include <ostream>
#include <stdlib.h>

Sensor::Sensor(int id, sensorStatus status,timeOfDay timeOfDay)
{
    this->id = id;
    this->status = status;
    this->time = timeOfDay;
}
Sensor::~Sensor()
{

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
void Sensor::Notify(const NoiseNorm& norm)
{
    if(!isActive())return;
    Metering m = takeMetering();
    double limit = 0;
    if(norm.isExceeded(m, place(), currentTimeOfDay(), limit))
    {
        ++exceedances;
        Metering alerted = m.withLimit(limit);
        for(NoiseObserver* observ:observers)
        {
            observ->MaxNoiseDetected(alerted);
        }
    }
}
Metering Sensor::makeMetering(double db)
{
    Metering m(id, db, std::time(nullptr));
    history.push_back(m);
    levels.push_back(db);
    return m;
}
timeOfDay Sensor::currentTimeOfDay() const
{
    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);
    if(local == nullptr) return time;
    int hour = local->tm_hour;
    return (hour >= 7 && hour < 22) ? timeOfDay::day : timeOfDay::night;
}
void Sensor::printInfo(std::ostream& out) const
{
    out << "Sensor " << id << " [" << (status == sensorStatus::Active ? "active" : "inactive")
        << "], period: " << (currentTimeOfDay() == timeOfDay::day ? "day" : "night") << "\n";
}
void Sensor::printHistory(std::ostream& out) const
{
    for(const Metering& m : history)
    {
        m.printTo(out);
    }
}
void Sensor::printStatistics(std::ostream& out) const
{
    out << "Sensor " << id << ": measurements " << levels.size();
    if(!levels.empty())
    {
        double sum = 0;
        double maxLevel = levels[0];
        for(double level : levels)
        {
            sum += level;
            if(level > maxLevel) maxLevel = level;
        }
        out << ", average " << sum / levels.size() << " dB, max " << maxLevel << " dB";
    }
    out << ", exceedances " << exceedances << "\n";
}
void sensorMap::addSensor(Sensor* addingSensor)
{
    citySensors.push_back(addingSensor);
}

InSideSensor::InSideSensor(int id, sensorStatus status,timeOfDay timeOfDay , roomTypeForSensor roomType) : Sensor(id,status,timeOfDay)
{
    this->roomType = roomType;
}
placeType InSideSensor::place() const
{
    switch (roomType)
    {
    case roomTypeForSensor::livingRoom:
    {
        return placeType::livingRoom;
    }
    case roomTypeForSensor::officeRoom:
    {
        return placeType::officeRoom;
    }
    case roomTypeForSensor::industrialRoom:
    {
        return placeType::industrialRoom;
    }
    default:
    {
        return placeType::none;
    }
    }
}
Metering InSideSensor::takeMetering()
{
    double db = rand() % 11 + 25;

    if(roomType==roomTypeForSensor::industrialRoom)db+=15;
    else if(roomType==roomTypeForSensor::livingRoom)db+=5;
    else db+=10;
    return makeMetering(db);
}
void InSideSensor::printInfo(std::ostream& out) const
{
    Sensor::printInfo(out);
    out << "  room: ";
    switch (roomType)
    {
    case roomTypeForSensor::livingRoom:
    {
        out << "living room";
        break;
    }
    case roomTypeForSensor::officeRoom:
    {
        out << "office";
        break;
    }
    case roomTypeForSensor::industrialRoom:
    {
        out << "industrial";
        break;
    }
    }
    out << "\n";
}
OutSideSensor::OutSideSensor(int id, sensorStatus status,timeOfDay timeOfDay, int windSpeed, bool isRaining) : Sensor(id, status,timeOfDay)
{
    this->isRaining = isRaining;
    this->windSpeed = windSpeed;
}

placeType OutSideSensor::place() const 
{
    return placeType::street;
}

Metering OutSideSensor::takeMetering()
{
    double db = rand() % 11 + 35;
    db += windSpeed * 0.3;

    if(isRaining)db+=5;
    return makeMetering(db);
}
void OutSideSensor::printInfo(std::ostream& out) const
{
    Sensor::printInfo(out);
    out << "  wind: " << windSpeed << " m/s, raining: " << (isRaining ? "yes" : "no") << "\n";
}
sensorMap::sensorMap()
{

}

sensorMap::~sensorMap()
{
    for (Sensor* sensorPtr : citySensors)
    {
        delete sensorPtr;
    }
    citySensors.clear();
}

void sensorMap::notifyAll(const NoiseNorm& norm)
{
    for (Sensor* sensorPtr : citySensors)
    {
        sensorPtr->Notify(norm);
    }
}

void sensorMap::printAll(std::ostream& out) const
{
    for (Sensor* sensorPtr : citySensors)
    {
        sensorPtr->printInfo(out);
    }
}

Sensor* SensorFactory::createSensor(sensorType type, int id, sensorStatus status, timeOfDay part,roomTypeForSensor room, int windSpeed, bool isRaining)
{
    static bool seeded = false;
    if(!seeded)
    {
        srand(static_cast<unsigned>(std::time(nullptr)));
        seeded = true;
    }
    if (type == sensorType::inside)
    {
        return new InSideSensor(id, status, part, room);
    }
    if (type == sensorType::outside)
    {
        return new OutSideSensor(id, status, part, windSpeed, isRaining);
    }
    return nullptr;
}
