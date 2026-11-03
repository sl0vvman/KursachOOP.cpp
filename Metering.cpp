#include "Metering.h"
#include <ostream>

Metering::Metering(int sensorID, double decibels, std::time_t meteringTime)
{
    this->sensorID = sensorID;
    this->decibels = decibels;
    this->meteringTime = meteringTime;
    this->limit = 0;
}
Metering::~Metering()
{

}

Metering Metering::withLimit(double newLimit) const
{
    Metering copy = *this;
    copy.limit = newLimit;
    return copy;
}

bool Metering::isNotNormslNoise(double limit) const
{
    return decibels > limit;
}

void Metering::printTo(std::ostream& out) const
{
    out << "Sensor " << sensorID << ": " << decibels << " dB\n";
}

void Metering::printExceedance(std::ostream& out) const
{
    out << "Sensor " << sensorID << ": " << decibels << " dB (limit " << limit
        << " dB, excess " << decibels - limit << " dB)\n";
}
