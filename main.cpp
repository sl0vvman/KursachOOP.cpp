#include "City.h"
#include "ConsoleUI.h"
#include "Monitoring.h"
#include "NoiseModel.h"
#include "NoiseNorms.h"
#include "Sensor.h"
#include "observer.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <sys/stat.h>

class ConsoleApp
{
public:
    ConsoleApp(const std::string& dataDirPath, const std::string& outDirPath); //создание города, сервиса и наблюдателей

    int run(); //главный цикл меню

private:
    void loadConfig(); 
    void loadMeasurements(); 
    void showCity() const; 
    void addStationary(); 
    void runSimulation(); 
    void reportMenu(); 
    void saveConfig(); 

    void printMenu() const; 
    void attachObservers(Sensor* sensor); 
    void attachAllObservers(); 

    int nextSensorID() const; //уникальный индетификатор для сенсора 
    void printSummaryHeader() const; 
    void printSummary(const std::string& label, const Summary& summary) const; 
    void printMonthly() const; 
    void printYearly() const; 
    void printDistricts() const; 
    void compareMonths() const; 

    std::string readLine(const std::string& prompt) const; //ввод строки
    int readInt(const std::string& prompt, int defaultValue = 0) const; //ввод числа
    double readDouble(const std::string& prompt, double defaultValue = 0.0) const; //ввод дробного числа
    bool parseDate(const std::string& value, int& year, int& month, int& day) const; //YYYY-MM-DD
    bool parseMonth(const std::string& value, int& year, int& month) const; //YYYY-MM

    std::string dataDir; //каталог с csv
    std::string outDir; //каталог результатов

    City city; //районы и посты
    NoiseNorm norms; //нормативы
    NoiseModel model; //расчёт шума
    MeteringRepository repository; //все замеры
    MonitoringService service; //симуляция
    NoiseAlert alert; //наблюдатель: предупреждения
    NoiseLogger logger; //наблюдатель: лог в файл

    int lastStepMinutes; //шаг последней симуляции для отчётов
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
    ConsoleUI::clear();
    ConsoleUI::header("г. Минск");

    //загрузка данных и подключение наблюдателей
    loadConfig();
    loadMeasurements();
    attachAllObservers();

    bool running = true;
    while (running)
    {
        printMenu(); //главное меню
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
            runSimulation();
            break;
        case 4:
            reportMenu();
            break;
        case 5:
            saveConfig();
            break;
        case 6:
            loadConfig();
            attachAllObservers();
            break;
        case 0:
            running = false;
            break;
        default:
            ConsoleUI::error("Нет такого пункта.");
            break;
        }

        if (running) //после действия — пауза и чистое меню
        {
            ConsoleUI::pause();
            ConsoleUI::clear();
            ConsoleUI::header("г. Минск");
        }
    }

    ConsoleUI::clear();
    ConsoleUI::header("До встречи");
    return 0;
}

void ConsoleApp::loadConfig()
{
    //если запуск из build, данные лежат на уровень выше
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
    if (!loader.load(dataDir, city)) //читает районы и посты
    {
        ConsoleUI::error("Не удалось загрузить конфигурацию из " + dataDir);
        return;
    }

    ConsoleUI::success("Загружено районов: " + std::to_string(city.districts().size())
                       + ", сенсоров: " + std::to_string(city.allSensors().size()));
}

void ConsoleApp::loadMeasurements() //загрузка сохранённых замеров
{
    //если файла нет 
    if (repository.loadFromCsv(outDir + "/measurements.csv"))
    {
        ConsoleUI::success("Загружено замеров из CSV: " + std::to_string(repository.size()));
    }
}

void ConsoleApp::saveConfig() //сохранение районов и постов
{
    CityConfigLoader loader;
    loader.save(city, dataDir);
    ConsoleUI::success("Конфигурация сохранена в " + dataDir);
}

void ConsoleApp::printMenu() const //главное меню
{
    ConsoleUI::section("Главное меню");
    ConsoleUI::menu({
        "Показать город и посты",
        "Добавить стационарный пост",
        "Запустить симуляцию",
        "Отчёты",
        "Сохранить конфигурацию",
        "Загрузить конфигурацию"
    }, "Выход");
}

void ConsoleApp::showCity() const //районы и их посты
{
    ConsoleUI::section("Город и посты");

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

void ConsoleApp::attachObservers(Sensor* sensor) //подключение наблюдателей к посту
{
    if (sensor == nullptr)
    {
        return;
    }

    sensor->attach(&alert);
    sensor->attach(&logger);
}

void ConsoleApp::attachAllObservers() //ко всем постам
{
    for (Sensor* sensor : city.allSensors())
    {
        attachObservers(sensor);
    }
}

int ConsoleApp::nextSensorID() const //максимальный id + 1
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

void ConsoleApp::addStationary() //добавление нового поста
{
    ConsoleUI::section("Новый стационарный пост");

    //проверяем район
    const int districtID = readInt("ID района: ", 0);
    District* district = city.findDistrict(districtID);
    if (district == nullptr)
    {
        ConsoleUI::error("Район не найден.");
        return;
    }

    std::string name = readLine("Название поста: ");
    if (name.empty()) //если имя пустое — генерируем
    {
        name = "Пост " + std::to_string(nextSensorID());
    }

    const std::string zoneText = readLine("Зона (Enter — зона района): ");
    const ZoneType zone = zoneText.empty() ? district->zone() : zoneFromString(zoneText); //по умолчанию — зона района
    const double distance = readDouble("Расстояние до дороги, м: ", 50.0);

    Sensor* sensor = new Sensor(nextSensorID(), name, district, SensorPlacement(zone, distance));
    district->addSensor(sensor); //владение постом переходит району
    attachObservers(sensor);
    ConsoleUI::success("Пост добавлен: " + name);
}

void ConsoleApp::runSimulation() //прогон симуляции
{
    ConsoleUI::section("Симуляция");

    //даты в формате YYYY-MM-DD
    const std::string fromText = readLine("Начало (YYYY-MM-DD): ");
    const std::string toText = readLine("Конец (YYYY-MM-DD): ");

    int fromYear = 0;
    int fromMonth = 0;
    int fromDay = 0;
    int toYear = 0;
    int toMonth = 0;
    int toDay = 0;

    if (!parseDate(fromText, fromYear, fromMonth, fromDay) || !parseDate(toText, toYear, toMonth, toDay))
    {
        ConsoleUI::error("Неверный формат даты.");
        return;
    }

    const int step = readInt("Шаг в минутах (например, 10): ", 10); //шаг симуляции
    if (step <= 0)
    {
        ConsoleUI::error("Шаг должен быть больше нуля.");
        return;
    }

    const int clearAnswer = readInt("Очистить старые замеры? (1 — да, 0 — добавить): ", 1); //по умолчанию очищаем
    if (clearAnswer == 1)
    {
        repository.clear();
    }

    //конец не включается: для полного месяца нужен первый день следующего
    const DateTime from = DateTime::from(fromYear, fromMonth, fromDay, 0, 0);
    const DateTime to = DateTime::from(toYear, toMonth, toDay, 0, 0);

    std::cout << "Симуляция...\n";
    service.simulate(from, to, step);

    lastStepMinutes = step; //шаг нужен отчётам для exceedHours
    repository.saveToCsv(outDir + "/measurements.csv"); //сохраняем весь репозиторий

    int exceedances = 0;
    for (const Metering& m : repository.all())
    {
        if (m.exceeded)
        {
            ++exceedances;
        }
    }

    ConsoleUI::success("Готово. Замеров: " + std::to_string(repository.size())
                       + ", превышений: " + std::to_string(exceedances));
    std::cout << "  Данные сохранены в " << outDir << "/measurements.csv\n";
}

void ConsoleApp::reportMenu() //меню отчётов
{
    ConsoleUI::clear();
    ConsoleUI::header("Отчёты");

    if (repository.size() == 0) //без замеров отчёты не строятся
    {
        ConsoleUI::warning("Нет замеров. Сначала запустите симуляцию.");
        return;
    }

    bool running = true;
    while (running)
    {
        ConsoleUI::section("Выберите отчёт");
        ConsoleUI::menu({
            "По месяцам",
            "По годам",
            "По районам месяца",
            "Сравнить два месяца"
        });

        const int choice = readInt("Выбор: ", -1);

        if (choice == 0)
        {
            running = false;
            break;
        }

        ConsoleUI::clear();
        ConsoleUI::header("Отчёты");

        switch (choice)
        {
        case 1:
            printMonthly();
            break;
        case 2:
            printYearly();
            break;
        case 3:
            printDistricts();
            break;
        case 4:
            compareMonths();
            break;
        default:
            ConsoleUI::error("Нет такого пункта.");
            break;
        }

        ConsoleUI::pause();
        ConsoleUI::clear();
        ConsoleUI::header("Отчёты");
    }
}

void ConsoleApp::printSummaryHeader() const //шапка таблицы
{
    //ширины колонок в сумме 68
    std::cout << ConsoleUI::indent(68)
              << ConsoleUI::padRight("Период", 14)
              << ConsoleUI::padLeft("Замеров", 9)
              << ConsoleUI::padLeft("Среднее", 10)
              << ConsoleUI::padLeft("Мин.", 8)
              << ConsoleUI::padLeft("Макс.", 8)
              << ConsoleUI::padLeft("Превыш.", 11)
              << ConsoleUI::padLeft("Часов", 8) << "\n";
    std::cout << ConsoleUI::indent(68) << std::string(68, '-') << "\n";
}

void ConsoleApp::printSummary(const std::string& label, const Summary& summary) const //строка таблицы
{
    //числа с одним знаком после запятой
    std::cout << ConsoleUI::indent(68)
              << ConsoleUI::padRight(label, 14)
              << std::fixed << std::setprecision(1)
              << std::right << std::setw(9) << summary.count
              << std::setw(10) << summary.avg
              << std::setw(8) << summary.min
              << std::setw(8) << summary.max
              << std::setw(11) << summary.exceedCount
              << std::setw(8) << summary.exceedHours
              << "\n";
}

void ConsoleApp::printMonthly() const //отчёт по месяцам
{
    const std::map<YearMonth, Summary> months = Aggregator::byMonth(repository.all(), lastStepMinutes); //ключи уже отсортированы

    ConsoleUI::section("Отчёт по месяцам");
    printSummaryHeader();
    for (const auto& item : months)
    {
        printSummary(item.first.toString(), item.second);
    }
}

void ConsoleApp::printYearly() const //отчёт по годам
{
    const std::map<int, Summary> years = Aggregator::byYear(repository.all(), lastStepMinutes);

    ConsoleUI::section("Отчёт по годам");
    printSummaryHeader();
    for (const auto& item : years)
    {
        printSummary(std::to_string(item.first), item.second);
    }
}

void ConsoleApp::printDistricts() const //отчёт по районам за месяц
{
    int year = 0;
    int month = 0;
    if (!parseMonth(readLine("Месяц (YYYY-MM): "), year, month)) //месяц в формате YYYY-MM
    {
        std::cout << "Неверный формат месяца.\n";
        return;
    }

    const std::map<int, Summary> districts = Aggregator::byDistrict(repository.all(), year, month, lastStepMinutes);

    ConsoleUI::section("Отчёт по районам " + std::to_string(year) + "-" + (month < 10 ? "0" : "") + std::to_string(month));
    printSummaryHeader();
    for (const auto& item : districts)
    {
        const District* district = city.findDistrict(item.first);
        const std::string name = district != nullptr ? district->name() : "Район " + std::to_string(item.first); //если район не найден — печатаем id
        printSummary(name, item.second);
    }
}

void ConsoleApp::compareMonths() const //сравнение двух месяцев
{
    int year1 = 0;
    int month1 = 0;
    int year2 = 0;
    int month2 = 0;

    if (!parseMonth(readLine("Первый месяц (YYYY-MM): "), year1, month1) || !parseMonth(readLine("Второй месяц (YYYY-MM): "), year2, month2))
    {
        std::cout << "Неверный формат месяца.\n";
        return;
    }

    const Summary first = Aggregator::summarize(Aggregator::filterByMonth(repository.all(), year1, month1), lastStepMinutes);
    const Summary second = Aggregator::summarize(Aggregator::filterByMonth(repository.all(), year2, month2), lastStepMinutes);

    ConsoleUI::section("Сравнение месяцев");
    printSummaryHeader();
    printSummary(std::to_string(year1) + "-" + (month1 < 10 ? "0" : "") + std::to_string(month1), first);
    printSummary(std::to_string(year2) + "-" + (month2 < 10 ? "0" : "") + std::to_string(month2), second);

    //разница второй минус первый
    std::cout << "Разница среднего: " << std::fixed << std::setprecision(1)
              << (second.avg - first.avg) << " дБ\n";
    std::cout << "Разница превышений: " << (second.exceedCount - first.exceedCount) << "\n";
}

std::string ConsoleApp::readLine(const std::string& prompt) const //ввод строки целиком
{
    ConsoleUI::prompt(prompt);
    std::string value;
    std::getline(std::cin, value); //с пробелами
    return value;
}

int ConsoleApp::readInt(const std::string& prompt, int defaultValue) const //ввод числа
{
    const std::string value = readLine(prompt);
    if (value.empty()) //пустой ввод — значение по умолчанию
    {
        return defaultValue;
    }
    return std::atoi(value.c_str());
}

double ConsoleApp::readDouble(const std::string& prompt, double defaultValue) const //ввод дробного числа
{
    const std::string value = readLine(prompt);
    if (value.empty()) //пустой ввод — значение по умолчанию
    {
        return defaultValue;
    }
    return std::atof(value.c_str());
}

bool ConsoleApp::parseDate(const std::string& value, int& year, int& month, int& day) const //YYYY-MM-DD
{
    return std::sscanf(value.c_str(), "%d-%d-%d", &year, &month, &day) == 3; //sscanf возвращает число прочитанных полей
}

bool ConsoleApp::parseMonth(const std::string& value, int& year, int& month) const //YYYY-MM
{
    return std::sscanf(value.c_str(), "%d-%d", &year, &month) == 2;
}


int main() 
{
    ConsoleApp app("data", "out");
    return app.run();
}
