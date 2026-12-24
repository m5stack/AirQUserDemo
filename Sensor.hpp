#pragma once

#include <stdint.h>
#include "I2C_BM8563.h"
#include <SensirionI2CScd4x.h>
#include <SensirionI2CSen5x.h>


class Sensor
{
public:
    Sensor(SensirionI2CScd4x &scd4x, SensirionI2CSen5x &sen5x, I2C_BM8563 &bm8563):
        _scd4x(scd4x),
        _sen5x(sen5x),
        _bm8563(bm8563) {}

    ~Sensor() {}

    bool getSCD40MeasurementResult();
    bool getSEN55MeasurementResult();
    bool getBatteryVoltageRaw();
    void getTimeString();
    void getDateString();

public:
   struct {
        float massConcentrationPm1p0;
        float massConcentrationPm2p5;
        float massConcentrationPm4p0;
        float massConcentrationPm10p0;
        float ambientHumidity;
        float ambientTemperature;
        float vocIndex;
        float noxIndex;
    } sen55;
    struct {
        uint16_t co2;
        float temperature;
        float humidity;
    } scd40;

    struct {
        uint32_t raw = 0;  // ADC pin voltage in mV; zero until the first valid reading.
        uint32_t millivolts() const { return raw * 2; }
    } battery;

    struct {
        char time[10];
        char date[17];
    } time;

private:
    SensirionI2CScd4x &_scd4x;
    SensirionI2CSen5x &_sen5x;
    I2C_BM8563 &_bm8563;

    char _errorMessage[256];
};

extern Sensor sensor;
