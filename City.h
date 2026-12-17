#pragma once

#include "Metering.h"
#include <string>
#include <vector>

class Sensor;

// профиль района по шуму
struct DistrictProfile
{
    double trafficIntensity = 0.0;    // автомобилей в час в среднем
    double heavyShare = 0.0;          // доля грузовых
    double industryDb = 0.0;          // производства
    double constructionDb = 0.0;      // стройки
};

// район города
class District
{
public:
    District(int id, std::string name, ZoneType zone, DistrictProfile profile);
    ~District();

    District(const District&) = delete; //запрет на копирование 
    District& operator=(const District&) = delete;

    int id() const;
    const std::string& name() const;
    ZoneType zone() const;
    const DistrictProfile& profile() const;
    DistrictProfile& profile();

    void addSensor(Sensor* sensor);
    const std::vector<Sensor*>& sensors() const;

private:
    int id_;
    std::string name_;
    ZoneType zone_;
    DistrictProfile profile_;
    std::vector<Sensor*> sensors_;
};

// Город 
class City
{
public:
    explicit City(const std::string& name = "Минск");
    ~City();

    City(const City&) = delete;
    City& operator=(const City&) = delete;

    const std::string& name() const;

    District* addDistrict(int id, const std::string& name, ZoneType zone, DistrictProfile profile);
    District* findDistrict(int id);
    const District* findDistrict(int id) const;

    std::vector<Sensor*> allSensors() const;

    const std::vector<District*>& districts() const;
    void clear();

private:
    std::string name_;
    std::vector<District*> districts_;
};

//читает csv и создаёт районы и посты.
class CityConfigLoader
{
public:
    bool load(const std::string& dataDir, City& city) const;
    bool save(const City& city, const std::string& dataDir) const;
};
