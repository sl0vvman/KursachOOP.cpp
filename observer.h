#pragma once

#include "Metering.h"

#include <string>

class NoiseObserver
{
public:
    virtual void MaxNoiseDetected(const Metering& met) = 0;
    virtual ~NoiseObserver();
};

class NoiseAlert : public NoiseObserver
{
public:
    NoiseAlert();
    void MaxNoiseDetected(const Metering& met) override;

private:
    int printed;
};

class NoiseLogger : public NoiseObserver
{
public:
    explicit NoiseLogger(const std::string& path = "noise.log");
    void MaxNoiseDetected(const Metering& met) override;

private:
    std::string path_;
};
