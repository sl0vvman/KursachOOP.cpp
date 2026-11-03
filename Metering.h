#pragma once
#include <ctime>
#include <iosfwd>

class Metering
{
private:
    int sensorID;
    double decibels;
    std::time_t meteringTime;
    double limit;
public:
    Metering(int sensorID, double decibels, std::time_t meteringTime);
    ~Metering();

    Metering withLimit(double newLimit) const;
    bool isNotNormslNoise(double limit) const;
    void printTo(std::ostream& out) const;
    void printExceedance(std::ostream& out) const;

};
