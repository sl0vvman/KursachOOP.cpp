#pragma once

#include "Metering.h"
#include "observer.h"

#include <iosfwd>
#include <string>
#include <vector>

class City;
class District;
class NoiseModel;
struct NoiseResult;

enum class sensorStatus
{
    Active,
    Inactive
};

// Как в старом коде, но без inside: город — это улица и мобильные лаборатории.
enum class sensorType
{
    outside,
    mobile
};

inline std::string toString(sensorStatus status)
{
    return status == sensorStatus::Active ? "active" : "inactive";
}

inline sensorStatus sensorStatusFromString(const std::string& value)
{
    return toLowerCopy(value) == "inactive" ? sensorStatus::Inactive : sensorStatus::Active;
}

inline std::string toString(sensorType type)
{
    return type == sensorType::mobile ? "mobile" : "outside";
}

inline sensorType sensorTypeFromString(const std::string& value)
{
    return toLowerCopy(value) == "mobile" ? sensorType::mobile : sensorType::outside;
}

struct SensorPlacement
{
    ZoneType localZone;
    double distanceToRoad;
    double height;

    SensorPlacement(ZoneType zone = ZoneType::Residential,
                    double distance = 50.0,
                    double sensorHeight = 2.0)
        : localZone(zone)
        , distanceToRoad(distance)
        , height(sensorHeight)
    {
    }
};

class Sensor
{
private:
    int id;
    std::string name;
    sensorStatus status;
    District* districtPtr;
    SensorPlacement placement;
    std::vector<NoiseObserver*> observers;

protected:
    void fillMetering(Metering& m,
                      const NoiseResult& result,
                      const DateTime& time,
                      const District& district,
                      ZoneType zone,
                      const std::string& pointName) const;

public:
    Sensor(int id,
           const std::string& name,
           sensorStatus status,
           District* district,
           SensorPlacement placement);
    virtual ~Sensor();

    Sensor(const Sensor&) = delete;
    Sensor& operator=(const Sensor&) = delete;

    int getID() const;
    const std::string& getName() const;
    sensorStatus getStatus() const;
    District* getDistrict() const;
    const SensorPlacement& getPlacement() const;
    bool isActive() const;

    virtual bool takeMetering(const DateTime& time,
                              const City& city,
                              NoiseModel& model,
                              Metering& out) = 0;
    virtual std::string typeName() const = 0;
    virtual void printInfo(std::ostream& out) const;

    void attach(NoiseObserver* observ);
    void detach(NoiseObserver* observ);
    void notifyObservers(const Metering& met);
};

// Стационарный уличный пост.
class OutSideSensor : public Sensor
{
public:
    OutSideSensor(int id,
                  const std::string& name,
                  sensorStatus status,
                  District* district,
                  SensorPlacement placement);

    bool takeMetering(const DateTime& time,
                      const City& city,
                      NoiseModel& model,
                      Metering& out) override;
    std::string typeName() const override;
    void printInfo(std::ostream& out) const override;
};

// Мобильная лаборатория с маршрутом.
class MobileSensor : public Sensor
{
private:
    std::vector<RoutePoint> route;

public:
    MobileSensor(int id,
                 const std::string& name,
                 sensorStatus status,
                 District* district,
                 SensorPlacement placement);

    void addRoutePoint(const RoutePoint& point);
    void setRoute(const std::vector<RoutePoint>& points);
    const std::vector<RoutePoint>& getRoute() const;

    bool takeMetering(const DateTime& time,
                      const City& city,
                      NoiseModel& model,
                      Metering& out) override;
    std::string typeName() const override;
    void printInfo(std::ostream& out) const override;
};

// Простая фабрика, как в старом коде.
class SensorFactory
{
public:
    static Sensor* createSensor(sensorType type,
                                int id,
                                const std::string& name,
                                sensorStatus status,
                                District* district,
                                ZoneType localZone,
                                double distanceToRoad);
};
