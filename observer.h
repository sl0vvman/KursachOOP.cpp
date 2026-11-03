#pragma once
#include "Metering.h"

class NoiseObserver
{
public:
    virtual void MaxNoiseDetected(const Metering& met) =0;
    virtual ~NoiseObserver();
};

class NoiseAlert: public NoiseObserver
{
public:
    void MaxNoiseDetected(const Metering& met) override;
};

class NoiseLogger: public NoiseObserver
{
public:
    void MaxNoiseDetected(const Metering& met) override;
};

