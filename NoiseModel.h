#pragma once

#include "Metering.h"

#include <vector>

class District;
struct SensorPlacement;

//все входные данные нужные для расчета шума собранные в объект
struct NoiseContext 
{
    //константый шум от параметров
    const DateTime& time;
    const District& district;
    const SensorPlacement& placement;
    //случайная генерация
    double windSpeed;
    bool isRaining;
};
//источники шума
enum class SourceKind
{
    Traffic,
    Industry,
    Construction,
    Natural
};

// интерфейс источника шума
class NoiseSource
{
public:
    virtual ~NoiseSource();
    virtual double contribution(const NoiseContext& ctx) const = 0;
    virtual SourceKind kind() const = 0;
};

//конкретные источники 

class TrafficSource : public NoiseSource
{
public:
    double contribution(const NoiseContext& ctx) const override;
    SourceKind kind() const override;
};

class IndustrialSource : public NoiseSource
{
public:
    double contribution(const NoiseContext& ctx) const override;
    SourceKind kind() const override;
};

class ConstructionSource : public NoiseSource
{
public:
    double contribution(const NoiseContext& ctx) const override;
    SourceKind kind() const override;
};

class NaturalSource : public NoiseSource
{
public:
    double contribution(const NoiseContext& ctx) const override;
    SourceKind kind() const override;
};

//контейнер результата шума
struct NoiseResult
{
    //итоговый
    double total = 0.0;
    //оценка макс шума, немного выше total 
    double lmax = 0.0;
    //базовый уровень шума от localzone 
    double base = 0.0;
    //вклады отдельных источников 
    double traffic = 0.0;
    double industry = 0.0;
    double construction = 0.0;
    double natural = 0.0;
};

// базовый уровень зоны + вклады источников + случайный разброс
class NoiseModel
{
public:
    NoiseModel();
    ~NoiseModel();

    NoiseModel(const NoiseModel&) = delete;
    NoiseModel& operator=(const NoiseModel&) = delete;

    //вычисления шума
    NoiseResult predict(const District& district, const SensorPlacement& placement, const DateTime& time);

private:
    //вспомогательный, считает только base 
    double baseLevel(ZoneType zone, timeOfDay period) const;

    std::vector<NoiseSource*> sources;
};
