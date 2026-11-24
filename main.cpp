#include "City.h"
#include "Monitoring.h"
#include "NoiseModel.h"
#include "NoiseNorms.h"
#include "Sensor.h"
#include "observer.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <sys/stat.h>
#include <vector>

struct MobilePointReport
{
    int sensorID = 0;
    std::string sensorName;
    std::string pointName;
    std::string districtName;
    std::string zone;
    Summary summary;
};

// Собирает замеры только мобильных лабораторий и группирует их по точкам.
std::vector<MobilePointReport> collectMobilePoints(const City& city,
                                                   const std::vector<Metering>& data,
                                                   int stepMinutes)
{
    std::vector<int> mobileIDs;
    for (Sensor* sensor : city.allSensors())
    {
        if (sensor->typeName() == "mobile")
        {
            mobileIDs.push_back(sensor->getID());
        }
    }

    std::map<std::string, std::vector<Metering>> groups;

    for (const Metering& m : data)
    {
        if (std::find(mobileIDs.begin(), mobileIDs.end(), m.sensorID) == mobileIDs.end())
        {
            continue;
        }

        const std::string key = std::to_string(m.sensorID) + "|" + m.pointName;
        groups[key].push_back(m);
    }

    std::vector<MobilePointReport> result;

    for (auto& item : groups)
    {
        const Metering& first = item.second.front();

        MobilePointReport row;
        row.sensorID = first.sensorID;
        row.sensorName = first.sensorName;
        row.pointName = first.pointName;
        row.districtName = first.districtName;
        row.zone = toString(first.zone);
        row.summary = Aggregator::summarize(item.second, stepMinutes);
        result.push_back(row);
    }

    return result;
}

class ConsoleApp
{
public:
    ConsoleApp(const std::string& dataDirPath, const std::string& outDirPath);

    int run();

private:
    void loadConfig();
    void loadMeasurements();
    void showCity() const;
    void addStationary();
    void addMobile();
    void editRoute();
    void editRouteFor(MobileSensor* mobile);
    void runSimulation();
    void reportMenu();
    void saveConfig();

    void printMenu() const;
    void attachObservers(Sensor* sensor);
    void attachAllObservers();

    int nextSensorID() const;
    void printSummary(const std::string& label, const Summary& summary) const;
    void printMonthly() const;
    void printYearly() const;
    void printDaily() const;
    void printHourly() const;
    void printDistricts() const;
    void compareMonths() const;
    void printMobileReport() const;
    void exportReports() const;

    std::string readLine(const std::string& prompt) const;
    int readInt(const std::string& prompt, int defaultValue = 0) const;
    double readDouble(const std::string& prompt, double defaultValue = 0.0) const;
    bool parseDate(const std::string& value, int& year, int& month, int& day) const;
    bool parseMonth(const std::string& value, int& year, int& month) const;

    std::string dataDir;
    std::string outDir;

    City city;
    NoiseNorm norms;
    NoiseModel model;
    MeteringRepository repository;
    MonitoringService service;
    NoiseAlert alert;
    NoiseLogger logger;

    int lastStepMinutes;
};

ConsoleApp::ConsoleApp(const std::string& dataDirPath, const std::string& outDirPath)
    : dataDir(dataDirPath)
    , outDir(outDirPath)
    , city("Минск")
    , service(city, norms, model, repository)
    , logger(outDirPath + "/exceedances.log")
{
    lastStepMinutes = 10;
    mkdir(outDir.c_str(), 0755);
}

int ConsoleApp::run()
{
    std::cout << "=== Мониторинг шума в городе: Минск ===\n";

    loadConfig();
    loadMeasurements();
    attachAllObservers();

    bool running = true;
    while (running)
    {
        printMenu();
        const int choice = readInt("Выбор: ", -1);

        switch (choice)
        {
        case 1:
            showCity();
            break;
        case 2:
            addStationary();
            break;
        case 3:
            addMobile();
            break;
        case 4:
            editRoute();
            break;
        case 5:
            runSimulation();
            break;
        case 6:
            reportMenu();
            break;
        case 7:
            saveConfig();
            break;
        case 8:
            loadConfig();
            attachAllObservers();
            break;
        case 0:
            running = false;
            break;
        default:
            std::cout << "Нет такого пункта.\n";
            break;
        }
    }

    return 0;
}

void ConsoleApp::loadConfig()
{
    std::ifstream probe((dataDir + "/districts.csv").c_str());
    if (!probe.good())
    {
        if (std::ifstream("../data/districts.csv").good())
        {
            dataDir = "../data";
        }
        else if (std::ifstream("../../data/districts.csv").good())
        {
            dataDir = "../../data";
        }
    }

    CityConfigLoader loader;
    if (!loader.load(dataDir, city))
    {
        std::cout << "Не удалось загрузить конфигурацию из " << dataDir << "\n";
        return;
    }

    std::cout << "Загружено районов: " << city.districts().size()
              << ", сенсоров: " << city.allSensors().size() << "\n";
}

void ConsoleApp::loadMeasurements()
{
    if (repository.loadFromCsv(outDir + "/measurements.csv"))
    {
        std::cout << "Загружено замеров из CSV: " << repository.size() << "\n";
    }
}

void ConsoleApp::saveConfig()
{
    CityConfigLoader loader;
    loader.save(city, dataDir);
    std::cout << "Конфигурация сохранена в " << dataDir << "\n";
}

void ConsoleApp::printMenu() const
{
    std::cout << "\n--- Меню ---\n"
              << "1. Показать город и посты\n"
              << "2. Добавить стационарный пост\n"
              << "3. Добавить мобильную лабораторию\n"
              << "4. Задать маршрут мобильной лаборатории\n"
              << "5. Запустить симуляцию\n"
              << "6. Отчёты\n"
              << "7. Сохранить конфигурацию\n"
              << "8. Загрузить конфигурацию\n"
              << "0. Выход\n";
}

void ConsoleApp::showCity() const
{
    for (const District* district : city.districts())
    {
        std::cout << "\n[" << district->id() << "] " << district->name()
                  << " (" << toString(district->zone()) << ")\n";

        for (const Sensor* sensor : district->sensors())
        {
            sensor->printInfo(std::cout);
        }
    }
}

void ConsoleApp::attachObservers(Sensor* sensor)
{
    if (sensor == nullptr)
    {
        return;
    }

    sensor->attach(&alert);
    sensor->attach(&logger);
}

void ConsoleApp::attachAllObservers()
{
    for (Sensor* sensor : city.allSensors())
    {
        attachObservers(sensor);
    }
}

int ConsoleApp::nextSensorID() const
{
    int maximum = 0;

    for (const Sensor* sensor : city.allSensors())
    {
        if (sensor->getID() > maximum)
        {
            maximum = sensor->getID();
        }
    }

    return maximum + 1;
}

void ConsoleApp::addStationary()
{
    const int districtID = readInt("ID района: ", 0);
    District* district = city.findDistrict(districtID);
    if (district == nullptr)
    {
        std::cout << "Район не найден.\n";
        return;
    }

    std::string name = readLine("Название поста: ");
    if (name.empty())
    {
        name = "Пост " + std::to_string(nextSensorID());
    }

    const std::string zoneText = readLine("Зона (Enter — зона района): ");
    const ZoneType zone = zoneText.empty() ? district->zone() : zoneFromString(zoneText);
    const double distance = readDouble("Расстояние до дороги, м: ", 50.0);

    Sensor* sensor = SensorFactory::createSensor(sensorType::outside,
                                                 nextSensorID(),
                                                 name,
                                                 sensorStatus::Active,
                                                 district,
                                                 zone,
                                                 distance);
    if (sensor == nullptr)
    {
        std::cout << "Не удалось создать пост.\n";
        return;
    }

    district->addSensor(sensor);
    attachObservers(sensor);
    std::cout << "Пост добавлен: " << name << "\n";
}

void ConsoleApp::addMobile()
{
    const int districtID = readInt("ID района (база лаборатории): ", 0);
    District* district = city.findDistrict(districtID);
    if (district == nullptr)
    {
        std::cout << "Район не найден.\n";
        return;
    }

    std::string name = readLine("Название лаборатории: ");
    if (name.empty())
    {
        name = "Мобильная лаборатория " + std::to_string(nextSensorID());
    }

    const double distance = readDouble("Расстояние до дороги по умолчанию, м: ", 30.0);

    Sensor* sensor = SensorFactory::createSensor(sensorType::mobile,
                                                 nextSensorID(),
                                                 name,
                                                 sensorStatus::Active,
                                                 district,
                                                 ZoneType::Residential,
                                                 distance);
    if (sensor == nullptr)
    {
        std::cout << "Не удалось создать лабораторию.\n";
        return;
    }

    district->addSensor(sensor);
    attachObservers(sensor);
    std::cout << "Лаборатория добавлена: " << name << "\n";

    const int answer = readInt("Задать маршрут сейчас? (1 — да, 0 — нет): ", 1);
    if (answer == 1)
    {
        MobileSensor* mobile = dynamic_cast<MobileSensor*>(sensor);
        if (mobile != nullptr)
        {
            editRouteFor(mobile);
        }
    }
}

void ConsoleApp::editRoute()
{
    const int sensorID = readInt("ID мобильной лаборатории: ", 0);
    Sensor* sensor = city.findSensor(sensorID);
    MobileSensor* mobile = dynamic_cast<MobileSensor*>(sensor);
    if (mobile == nullptr)
    {
        std::cout << "Мобильная лаборатория не найдена.\n";
        return;
    }

    editRouteFor(mobile);
}

void ConsoleApp::editRouteFor(MobileSensor* mobile)
{
    const int count = readInt("Сколько точек в маршруте? ", 0);
    if (count <= 0)
    {
        std::cout << "Маршрут не изменён.\n";
        return;
    }

    std::vector<RoutePoint> points;

    for (int i = 0; i < count; ++i)
    {
        std::cout << "\nТочка " << (i + 1) << "\n";

        RoutePoint point;
        point.id = i + 1;
        point.name = readLine("Название точки: ");

        point.districtId = readInt("ID района: ", 0);
        if (city.findDistrict(point.districtId) == nullptr)
        {
            std::cout << "Район не найден, точка пропущена.\n";
            continue;
        }

        point.localZone = zoneFromString(readLine("Зона: "));
        point.distanceToRoad = readDouble("Расстояние до дороги, м: ", 50.0);
        points.push_back(point);
    }

    mobile->setRoute(points);
    std::cout << "Маршрут сохранён. Точек: " << points.size() << "\n";
}

void ConsoleApp::runSimulation()
{
    const std::string fromText = readLine("Начало (YYYY-MM-DD): ");
    const std::string toText = readLine("Конец (YYYY-MM-DD): ");

    int fromYear = 0;
    int fromMonth = 0;
    int fromDay = 0;
    int toYear = 0;
    int toMonth = 0;
    int toDay = 0;

    if (!parseDate(fromText, fromYear, fromMonth, fromDay)
        || !parseDate(toText, toYear, toMonth, toDay))
    {
        std::cout << "Неверный формат даты.\n";
        return;
    }

    const int step = readInt("Шаг в минутах (например, 10): ", 10);
    if (step <= 0)
    {
        std::cout << "Шаг должен быть больше нуля.\n";
        return;
    }

    const int clearAnswer = readInt("Очистить старые замеры? (1 — да, 0 — добавить): ", 1);
    if (clearAnswer == 1)
    {
        repository.clear();
    }

    const DateTime from = DateTime::from(fromYear, fromMonth, fromDay, 0, 0);
    const DateTime to = DateTime::from(toYear, toMonth, toDay, 0, 0);

    std::cout << "Симуляция...\n";
    service.simulate(from, to, step);

    lastStepMinutes = step;
    repository.saveToCsv(outDir + "/measurements.csv");

    int exceedances = 0;
    for (const Metering& m : repository.all())
    {
        if (m.exceeded)
        {
            ++exceedances;
        }
    }

    std::cout << "Готово. Замеров: " << repository.size()
              << ", превышений: " << exceedances << "\n";
    std::cout << "Данные сохранены в " << outDir << "/measurements.csv\n";
}

void ConsoleApp::reportMenu()
{
    if (repository.size() == 0)
    {
        std::cout << "Нет замеров. Сначала запустите симуляцию.\n";
        return;
    }

    bool running = true;
    while (running)
    {
        std::cout << "\n--- Отчёты ---\n"
                  << "1. По месяцам\n"
                  << "2. По годам\n"
                  << "3. По дням месяца\n"
                  << "4. По часам месяца\n"
                  << "5. По районам месяца\n"
                  << "6. Сравнить два месяца\n"
                  << "7. Экспорт CSV\n"
                  << "8. Мобильная лаборатория по точкам\n"
                  << "0. Назад\n";

        const int choice = readInt("Выбор: ", -1);

        switch (choice)
        {
        case 1:
            printMonthly();
            break;
        case 2:
            printYearly();
            break;
        case 3:
            printDaily();
            break;
        case 4:
            printHourly();
            break;
        case 5:
            printDistricts();
            break;
        case 6:
            compareMonths();
            break;
        case 7:
            exportReports();
            break;
        case 8:
            printMobileReport();
            break;
        case 0:
            running = false;
            break;
        default:
            std::cout << "Нет такого пункта.\n";
            break;
        }
    }
}

void ConsoleApp::printSummary(const std::string& label, const Summary& summary) const
{
    std::cout << std::left << std::setw(12) << label
              << " замеров: " << std::setw(7) << summary.count
              << " среднее: " << std::fixed << std::setprecision(1) << std::setw(6) << summary.avg
              << " мин: " << std::setw(6) << summary.min
              << " макс: " << std::setw(6) << summary.max
              << " превышений: " << std::setw(6) << summary.exceedCount
              << " часов: " << std::setprecision(1) << summary.exceedHours
              << "\n";
}

void ConsoleApp::printMonthly() const
{
    const std::map<YearMonth, Summary> months = Aggregator::byMonth(repository.all(), lastStepMinutes);

    std::cout << "\nОтчёт по месяцам:\n";
    for (const auto& item : months)
    {
        printSummary(item.first.toString(), item.second);
    }
}

void ConsoleApp::printYearly() const
{
    const std::map<int, Summary> years = Aggregator::byYear(repository.all(), lastStepMinutes);

    std::cout << "\nОтчёт по годам:\n";
    for (const auto& item : years)
    {
        printSummary(std::to_string(item.first), item.second);
    }
}

void ConsoleApp::printDaily() const
{
    int year = 0;
    int month = 0;
    if (!parseMonth(readLine("Месяц (YYYY-MM): "), year, month))
    {
        std::cout << "Неверный формат месяца.\n";
        return;
    }

    const std::map<int, Summary> days = Aggregator::byDayOfMonth(repository.all(), year, month, lastStepMinutes);

    std::cout << "\nОтчёт по дням " << year << "-" << month << ":\n";
    for (const auto& item : days)
    {
        printSummary(std::to_string(item.first) + " число", item.second);
    }
}

void ConsoleApp::printHourly() const
{
    int year = 0;
    int month = 0;
    if (!parseMonth(readLine("Месяц (YYYY-MM): "), year, month))
    {
        std::cout << "Неверный формат месяца.\n";
        return;
    }

    const std::map<int, Summary> hours = Aggregator::byHour(repository.all(), year, month, lastStepMinutes);

    std::cout << "\nСуточный профиль " << year << "-" << month << ":\n";
    for (int hour = 0; hour < 24; ++hour)
    {
        auto it = hours.find(hour);
        if (it != hours.end())
        {
            char label[8]{};
            std::snprintf(label, sizeof(label), "%02d:00", hour);
            printSummary(label, it->second);
        }
    }
}

void ConsoleApp::printDistricts() const
{
    int year = 0;
    int month = 0;
    if (!parseMonth(readLine("Месяц (YYYY-MM): "), year, month))
    {
        std::cout << "Неверный формат месяца.\n";
        return;
    }

    const std::map<int, Summary> districts = Aggregator::byDistrict(repository.all(), year, month, lastStepMinutes);

    std::cout << "\nОтчёт по районам " << year << "-" << month << ":\n";
    for (const auto& item : districts)
    {
        const District* district = city.findDistrict(item.first);
        const std::string name = district != nullptr ? district->name() : "Район " + std::to_string(item.first);
        printSummary(name, item.second);
    }
}

void ConsoleApp::compareMonths() const
{
    int year1 = 0;
    int month1 = 0;
    int year2 = 0;
    int month2 = 0;

    if (!parseMonth(readLine("Первый месяц (YYYY-MM): "), year1, month1)
        || !parseMonth(readLine("Второй месяц (YYYY-MM): "), year2, month2))
    {
        std::cout << "Неверный формат месяца.\n";
        return;
    }

    const Summary first = Aggregator::summarize(
        Aggregator::filterByMonth(repository.all(), year1, month1), lastStepMinutes);
    const Summary second = Aggregator::summarize(
        Aggregator::filterByMonth(repository.all(), year2, month2), lastStepMinutes);

    std::cout << "\nСравнение месяцев:\n";
    printSummary(std::to_string(year1) + "-" + (month1 < 10 ? "0" : "") + std::to_string(month1), first);
    printSummary(std::to_string(year2) + "-" + (month2 < 10 ? "0" : "") + std::to_string(month2), second);

    std::cout << "Разница среднего: " << std::fixed << std::setprecision(1)
              << (second.avg - first.avg) << " дБ\n";
    std::cout << "Разница превышений: " << (second.exceedCount - first.exceedCount) << "\n";
}

void ConsoleApp::printMobileReport() const
{
    const std::vector<MobilePointReport> rows =
        collectMobilePoints(city, repository.all(), lastStepMinutes);

    if (rows.empty())
    {
        std::cout << "Мобильных замеров нет. Проверьте, что у лаборатории задан маршрут "
                     "и симуляция захватывает будни с 9 до 17.\n";
        return;
    }

    std::cout << "\nМобильные лаборатории по точкам:\n";

    for (const MobilePointReport& row : rows)
    {
        std::cout << "- " << row.pointName
                  << " (" << row.districtName << ", " << row.zone << "), "
                  << row.sensorName << ":\n"
                  << "  замеров: " << row.summary.count
                  << ", среднее: " << std::fixed << std::setprecision(1) << row.summary.avg
                  << ", мин: " << row.summary.min
                  << ", макс: " << row.summary.max
                  << ", превышений: " << row.summary.exceedCount
                  << "\n";
    }
}

void ConsoleApp::exportReports() const
{
    const std::map<YearMonth, Summary> months = Aggregator::byMonth(repository.all(), lastStepMinutes);
    std::vector<std::vector<std::string>> monthRows;

    for (const auto& item : months)
    {
        monthRows.push_back({
            item.first.toString(),
            std::to_string(item.second.count),
            std::to_string(item.second.avg),
            std::to_string(item.second.min),
            std::to_string(item.second.max),
            std::to_string(item.second.exceedCount),
            std::to_string(item.second.exceedHours)
        });
    }

    writeCsv(outDir + "/monthly.csv",
             { "month", "count", "avg", "min", "max", "exceed_count", "exceed_hours" },
             monthRows);

    const std::map<int, Summary> years = Aggregator::byYear(repository.all(), lastStepMinutes);
    std::vector<std::vector<std::string>> yearRows;

    for (const auto& item : years)
    {
        yearRows.push_back({
            std::to_string(item.first),
            std::to_string(item.second.count),
            std::to_string(item.second.avg),
            std::to_string(item.second.min),
            std::to_string(item.second.max),
            std::to_string(item.second.exceedCount),
            std::to_string(item.second.exceedHours)
        });
    }

    writeCsv(outDir + "/yearly.csv",
             { "year", "count", "avg", "min", "max", "exceed_count", "exceed_hours" },
             yearRows);

    const std::vector<MobilePointReport> mobile =
        collectMobilePoints(city, repository.all(), lastStepMinutes);
    std::vector<std::vector<std::string>> mobileRows;

    for (const MobilePointReport& row : mobile)
    {
        mobileRows.push_back({
            std::to_string(row.sensorID),
            row.sensorName,
            row.pointName,
            row.districtName,
            row.zone,
            std::to_string(row.summary.count),
            std::to_string(row.summary.avg),
            std::to_string(row.summary.min),
            std::to_string(row.summary.max),
            std::to_string(row.summary.exceedCount),
            std::to_string(row.summary.exceedHours)
        });
    }

    writeCsv(outDir + "/mobile_points.csv",
             { "sensor_id", "sensor_name", "point", "district", "zone",
               "count", "avg", "min", "max", "exceed_count", "exceed_hours" },
             mobileRows);

    std::cout << "Экспортировано: " << outDir << "/monthly.csv, "
              << outDir << "/yearly.csv и " << outDir << "/mobile_points.csv\n";
}

std::string ConsoleApp::readLine(const std::string& prompt) const
{
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return value;
}

int ConsoleApp::readInt(const std::string& prompt, int defaultValue) const
{
    const std::string value = readLine(prompt);
    if (value.empty())
    {
        return defaultValue;
    }
    return std::atoi(value.c_str());
}

double ConsoleApp::readDouble(const std::string& prompt, double defaultValue) const
{
    const std::string value = readLine(prompt);
    if (value.empty())
    {
        return defaultValue;
    }
    return std::atof(value.c_str());
}

bool ConsoleApp::parseDate(const std::string& value, int& year, int& month, int& day) const
{
    return std::sscanf(value.c_str(), "%d-%d-%d", &year, &month, &day) == 3;
}

bool ConsoleApp::parseMonth(const std::string& value, int& year, int& month) const
{
    return std::sscanf(value.c_str(), "%d-%d", &year, &month) == 2;
}


int main()
{
    ConsoleApp app("data", "out");
    return app.run();
}
