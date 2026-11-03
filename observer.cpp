#include "observer.h"
#include <ctime>
#include <fstream>
#include <iostream>

NoiseObserver::~NoiseObserver()
{

}
void NoiseAlert::MaxNoiseDetected(const Metering& met)
{
    std::cout << "ALERT! ";
    met.printExceedance(std::cout);
}

void NoiseLogger::MaxNoiseDetected(const Metering& met)
{
    std::ofstream log("noise.log", std::ios::app);
    if(!log.is_open())return;

    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);
    if(local != nullptr)
    {
        char stamp[32];
        std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", local);
        log << "[" << stamp << "] ";
    }
    log << "Exceedance: ";
    met.printExceedance(log);
}
