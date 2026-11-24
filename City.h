#pragma once

#include "Metering.h"

#include <string>
#include <vector>

class Sensor;

// Профиль района: из чего складывается его шумовой фон.
struct DistrictProfile
{
    double populationDensity = 0.0;   // человек на км² (справочно)
    double trafficIntensity = 0.0;    // автомобилей в час в среднем
    double heavyShare = 0.0;          // доля грузовых, 0..1
    double speedKmh = 50.0;
    double industryDb = 0.0;          // вклад производства, дБА
    double constructionDb = 0.0;      // вклад стройки, дБА
    double greenFraction = 0.0;       // доля зелени, 0..1
};

class Sensor;

// Район города. Владеет своими сенсорами (сырые указатели, как в старом коде).
class District
{
public:
    District(int id, std::string name, ZoneType zone, DistrictProfile profile);
    ~District();

    District(const District&) = delete;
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

class Sensor;

// Город владеет районами, районы — сенсорами.
// Заменяет старый sensorMap, потому что теперь нужна привязка к районам.
class City
{
public:
    explicit City(const std::string& name = "Минск");
    ~City();

    City(const City&) = delete;
    City& operator=(const City&) = delete;

    const std::string& name() const;

    District* addDistrict(int id,
                          const std::string& name,
                          ZoneType zone,
                          DistrictProfile profile);
    District* findDistrict(int id);
    const District* findDistrict(int id) const;

    Sensor* findSensor(int id);
    std::vector<Sensor*> allSensors() const;

    const std::vector<District*>& districts() const;
    void clear();

private:
    std::string name_;
    std::vector<District*> districts_;
};

// Загрузчик конфигурации города. Заменяет старую фабрику сенсоров:
// читает CSV и создаёт районы, посты и маршруты.
class CityConfigLoader
{
public:
    bool load(const std::string& dataDir, City& city) const;
    bool save(const City& city, const std::string& dataDir) const;
};
