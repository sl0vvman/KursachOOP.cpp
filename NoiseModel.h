#pragma once

#include "Metering.h"

#include <string>
#include <vector>

class District;
struct SensorPlacement;

class District;
struct SensorPlacement;

struct NoiseContext
{
    const DateTime& time;
    const District& district;
    const SensorPlacement& placement;
    double windSpeed;
    bool isRaining;
};

enum class SourceKind
{
    Traffic,
    Industry,
    Construction,
    Natural
};

// Иерархия источников шума: транспорт, производство, стройка, погода.
class NoiseSource
{
public:
    virtual ~NoiseSource();
    virtual double contribution(const NoiseContext& ctx) const = 0;
    virtual SourceKind kind() const = 0;
    virtual std::string name() const = 0;
};

class TrafficSource : public NoiseSource
{
public:
    double contribution(const NoiseContext& ctx) const override;
    SourceKind kind() const override;
    std::string name() const override;
};

class IndustrialSource : public NoiseSource
{
public:
    double contribution(const NoiseContext& ctx) const override;
    SourceKind kind() const override;
    std::string name() const override;
};

class ConstructionSource : public NoiseSource
{
public:
    double contribution(const NoiseContext& ctx) const override;
    SourceKind kind() const override;
    std::string name() const override;
};

class NaturalSource : public NoiseSource
{
public:
    double contribution(const NoiseContext& ctx) const override;
    SourceKind kind() const override;
    std::string name() const override;
};

class District;
struct SensorPlacement;

struct NoiseResult
{
    double total = 0.0;
    double lmax = 0.0;
    double base = 0.0;
    double traffic = 0.0;
    double industry = 0.0;
    double construction = 0.0;
    double natural = 0.0;
};

// Модель шума: базовый уровень зоны + вклады источников + небольшой разброс.
class NoiseModel
{
public:
    NoiseModel();
    ~NoiseModel();

    NoiseModel(const NoiseModel&) = delete;
    NoiseModel& operator=(const NoiseModel&) = delete;

    NoiseResult predict(const District& district,
                        const SensorPlacement& placement,
                        const DateTime& time);

private:
    double baseLevel(ZoneType zone, timeOfDay period) const;

    std::vector<NoiseSource*> sources;
};
