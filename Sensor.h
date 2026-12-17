#pragma once

#include "Metering.h"
#include "observer.h"

#include <iosfwd>
#include <string>
#include <vector>

class District; //только декларация для ссылок
class NoiseModel;
struct NoiseResult;

struct SensorPlacement //уточнение для района
{
    ZoneType localZone;
    double distanceToRoad;

    SensorPlacement(ZoneType zone = ZoneType::Residential, double distance = 50.0);
  
};

class Sensor
{
private:
    int id;
    std::string name;
    District* districtPtr;
    SensorPlacement placement;
    std::vector<NoiseObserver*> observers;

    void fillMetering(Metering& m, const NoiseResult& result, const DateTime& time) const; //приведение сырого noiseResult к metering

public:
    Sensor(int id, const std::string& name, District* district, SensorPlacement placement);
    ~Sensor();

    Sensor(const Sensor&) = delete; //запрет копирования т.к. как объект с индентичностью
    Sensor& operator=(const Sensor&) = delete;

    int getID() const;
    const std::string& getName() const;
    District* getDistrict() const;
    const SensorPlacement& getPlacement() const;

    bool takeMetering(const DateTime& time, NoiseModel& model, Metering& out); //оснвной метод сенсора, валидация района, запрос на просчет шума

    void printInfo(std::ostream& out) const;//информация о сенсоре

    void attach(NoiseObserver* observ);//работа с наблюдателями
    void notifyObservers(const Metering& met);
};
