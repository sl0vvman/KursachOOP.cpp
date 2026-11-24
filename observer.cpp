#include "observer.h"

#include <fstream>
#include <iostream>

NoiseObserver::~NoiseObserver()
{
}

NoiseAlert::NoiseAlert()
    : printed(0)
{
}

void NoiseAlert::MaxNoiseDetected(const Metering& met)
{
    if (printed < 20)
    {
        std::cout << "ALERT! ";
        met.printExceedance(std::cout);
    }
    else if (printed == 20)
    {
        std::cout << "Дальнейшие превышения выводятся только в лог.\n";
    }

    ++printed;
}

NoiseLogger::NoiseLogger(const std::string& path)
    : path_(path)
{
}

void NoiseLogger::MaxNoiseDetected(const Metering& met)
{
    std::ofstream log(path_.c_str(), std::ios::app);
    if (!log.is_open())
    {
        return;
    }

    log << "[" << DateTime(met.meteringTime).toIso() << "] ";
    log << "Exceedance: ";
    met.printExceedance(log);
}
