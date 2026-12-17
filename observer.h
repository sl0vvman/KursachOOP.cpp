#pragma once

#include "Metering.h"

#include <string>

class NoiseObserver //вирт. родительский класс для вызова maxnoisedetected у разных наблюдателей из массива noiseObserver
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
    int printed; //количество уже выведенных сообщений
};

class NoiseLogger : public NoiseObserver
{
public:
    explicit NoiseLogger(const std::string& path = "noise.log"); //защита от неявного преоброзования(конструктор с одним параметром)
    void MaxNoiseDetected(const Metering& met) override;

private:
    std::string path_; //путь к файлу лога
};
