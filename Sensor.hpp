#pragma once

#include <stdint.h>
#include <math.h>
#include <cJSON.h>
#include <freertos/FreeRTOS.h>
#include "I2C_BM8563.h"
#include <SensirionI2CScd4x.h>
#include <SensirionI2CSen5x.h>


struct AirReadings {
    struct {
        float massConcentrationPm1p0 = NAN;
        float massConcentrationPm2p5 = NAN;
        float massConcentrationPm4p0 = NAN;
        float massConcentrationPm10p0 = NAN;
        float ambientHumidity = NAN;
        float ambientTemperature = NAN;
        float vocIndex = NAN;
        float noxIndex = NAN;
    } sen55;
    struct {
        uint16_t co2 = 0;  // Zero is the SCD40 invalid-sample marker.
        float temperature = NAN;
        float humidity = NAN;
    } scd40;

    bool addToJson(cJSON *root) const;
};

class Sensor
{
public:
    Sensor(SensirionI2CScd4x &scd4x, SensirionI2CSen5x &sen5x, I2C_BM8563 &bm8563):
        _scd4x(scd4x),
        _sen5x(sen5x),
        _bm8563(bm8563) {}

    ~Sensor() {}

    void startSampling(bool coldStart);
    void pollSampling();
    bool sampling() const { return _sampling; }
    AirReadings readings();
    bool getBatteryVoltageRaw();
    void getTimeString();
    void getDateString();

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

    void readSCD40();
    void readSEN55(uint32_t elapsed);

    // Only loop() updates the batch. The web task reads a completed snapshot.
    bool _sampling = false;
    uint32_t _startedMs = 0;
    uint32_t _warmupMs = 0;
    uint32_t _nextPollMs = 0;
    uint32_t _nextPmMs = 0;
    uint8_t _pmCount = 0;
    float _pmSum[4] = {};
    AirReadings _batch;
    AirReadings _published;
    portMUX_TYPE _readingsLock = portMUX_INITIALIZER_UNLOCKED;
};

extern Sensor sensor;
