#include "City.h"

#include "Sensor.h"

#include <cstdlib>

District::District(int id, std::string name, ZoneType zone, DistrictProfile profile)
{
    this->id_ = id;
    this->name_ = name;
    this->zone_ = zone;
    this->profile_ = profile;
}

District::~District()
{
    for (Sensor* sensorPtr : sensors_)
    {
        delete sensorPtr;
    }
    sensors_.clear();
}

int District::id() const
{
    return id_;
}

const std::string& District::name() const
{
    return name_;
}

ZoneType District::zone() const
{
    return zone_;
}

const DistrictProfile& District::profile() const
{
    return profile_;
}

DistrictProfile& District::profile()
{
    return profile_;
}

void District::addSensor(Sensor* sensor)
{
    sensors_.push_back(sensor);
}

const std::vector<Sensor*>& District::sensors() const
{
    return sensors_;
}

City::City(const std::string& name)
{
    this->name_ = name;
}

City::~City()
{
    clear();
}

const std::string& City::name() const
{
    return name_;
}

District* City::addDistrict(int id,
                            const std::string& name,
                            ZoneType zone,
                            DistrictProfile profile)
{
    District* district = new District(id, name, zone, profile);
    districts_.push_back(district);
    return district;
}

District* City::findDistrict(int id)
{
    for (District* districtPtr : districts_)
    {
        if (districtPtr->id() == id)
        {
            return districtPtr;
        }
    }
    return nullptr;
}

const District* City::findDistrict(int id) const
{
    for (District* districtPtr : districts_)
    {
        if (districtPtr->id() == id)
        {
            return districtPtr;
        }
    }
    return nullptr;
}

Sensor* City::findSensor(int id)
{
    for (District* districtPtr : districts_)
    {
        for (Sensor* sensorPtr : districtPtr->sensors())
        {
            if (sensorPtr->getID() == id)
            {
                return sensorPtr;
            }
        }
    }
    return nullptr;
}

std::vector<Sensor*> City::allSensors() const
{
    std::vector<Sensor*> result;
    for (District* districtPtr : districts_)
    {
        for (Sensor* sensorPtr : districtPtr->sensors())
        {
            result.push_back(sensorPtr);
        }
    }
    return result;
}

const std::vector<District*>& City::districts() const
{
    return districts_;
}

void City::clear()
{
    for (District* districtPtr : districts_)
    {
        delete districtPtr;
    }
    districts_.clear();
}

namespace
{
double toDouble(const std::string& value)
{
    if (value.empty())
    {
        return 0.0;
    }
    return std::atof(value.c_str());
}

int toInt(const std::string& value)
{
    if (value.empty())
    {
        return 0;
    }
    return std::atoi(value.c_str());
}

} // namespace
bool CityConfigLoader::load(const std::string& dataDir, City& city) const
{
    city.clear();

    const CsvTable districts = readCsv(dataDir + "/districts.csv");
    if (districts.header.empty())
    {
        return false;
    }

    for (const std::vector<std::string>& row : districts.rows)
    {
        DistrictProfile profile;
        profile.populationDensity = toDouble(districts.cell(row, "population_density"));
        profile.trafficIntensity = toDouble(districts.cell(row, "traffic_intensity"));
        profile.heavyShare = toDouble(districts.cell(row, "heavy_share"));
        profile.speedKmh = toDouble(districts.cell(row, "speed_kmh"));
        profile.industryDb = toDouble(districts.cell(row, "industry_db"));
        profile.constructionDb = toDouble(districts.cell(row, "construction_db"));
        profile.greenFraction = toDouble(districts.cell(row, "green_fraction"));

        city.addDistrict(toInt(districts.cell(row, "id")),
                         districts.cell(row, "name"),
                         zoneFromString(districts.cell(row, "zone")),
                         profile);
    }

    const CsvTable sensors = readCsv(dataDir + "/sensors.csv");
    for (const std::vector<std::string>& row : sensors.rows)
    {
        const int districtID = toInt(sensors.cell(row, "district_id"));
        District* district = city.findDistrict(districtID);
        if (district == nullptr)
        {
            continue;
        }

        Sensor* sensor = SensorFactory::createSensor(
            sensorTypeFromString(sensors.cell(row, "kind")),
            toInt(sensors.cell(row, "id")),
            sensors.cell(row, "name"),
            sensorStatusFromString(sensors.cell(row, "status")),
            district,
            zoneFromString(sensors.cell(row, "local_zone")),
            toDouble(sensors.cell(row, "distance_to_road_m")));

        if (sensor != nullptr)
        {
            district->addSensor(sensor);
        }
    }

    const CsvTable points = readCsv(dataDir + "/route_points.csv");
    for (const std::vector<std::string>& row : points.rows)
    {
        Sensor* sensor = city.findSensor(toInt(points.cell(row, "lab_id")));
        if (sensor == nullptr)
        {
            continue;
        }

        MobileSensor* mobile = dynamic_cast<MobileSensor*>(sensor);
        if (mobile == nullptr)
        {
            continue;
        }

        RoutePoint point;
        point.id = toInt(points.cell(row, "point_id"));
        point.name = points.cell(row, "name");
        point.districtId = toInt(points.cell(row, "district_id"));
        point.localZone = zoneFromString(points.cell(row, "local_zone"));
        point.distanceToRoad = toDouble(points.cell(row, "distance_to_road_m"));
        mobile->addRoutePoint(point);
    }

    return true;
}

bool CityConfigLoader::save(const City& city, const std::string& dataDir) const
{
    std::vector<std::vector<std::string>> districtRows;
    for (const District* district : city.districts())
    {
        const DistrictProfile& profile = district->profile();
        districtRows.push_back({
            std::to_string(district->id()),
            district->name(),
            toString(district->zone()),
            std::to_string(profile.populationDensity),
            std::to_string(profile.trafficIntensity),
            std::to_string(profile.heavyShare),
            std::to_string(profile.speedKmh),
            std::to_string(profile.industryDb),
            std::to_string(profile.constructionDb),
            std::to_string(profile.greenFraction)
        });
    }

    writeCsv(dataDir + "/districts.csv",
             { "id", "name", "zone", "population_density", "traffic_intensity",
               "heavy_share", "speed_kmh", "industry_db", "construction_db",
               "green_fraction" },
             districtRows);

    std::vector<std::vector<std::string>> sensorRows;
    std::vector<std::vector<std::string>> routeRows;

    for (const District* district : city.districts())
    {
        for (const Sensor* sensor : district->sensors())
        {
            sensorRows.push_back({
                std::to_string(sensor->getID()),
                std::to_string(district->id()),
                sensor->typeName(),
                sensor->getName(),
                toString(sensor->getPlacement().localZone),
                std::to_string(sensor->getPlacement().distanceToRoad),
                toString(sensor->getStatus())
            });

            const MobileSensor* mobile = dynamic_cast<const MobileSensor*>(sensor);
            if (mobile == nullptr)
            {
                continue;
            }

            for (const RoutePoint& point : mobile->getRoute())
            {
                routeRows.push_back({
                    std::to_string(point.id),
                    std::to_string(sensor->getID()),
                    point.name,
                    std::to_string(point.districtId),
                    toString(point.localZone),
                    std::to_string(point.distanceToRoad)
                });
            }
        }
    }

    writeCsv(dataDir + "/sensors.csv",
             { "id", "district_id", "kind", "name", "local_zone",
               "distance_to_road_m", "status" },
             sensorRows);

    writeCsv(dataDir + "/route_points.csv",
             { "point_id", "lab_id", "name", "district_id", "local_zone",
               "distance_to_road_m" },
             routeRows);

    return true;
}
