#include "Sensor.hpp"

#include "config.h"
#include <driver/adc.h>
#include <esp_adc_cal.h>
#include <soc/adc_channel.h>

namespace {
constexpr uint32_t WarmupMs = AIRQ_SEN55_EXTENDED_SAMPLING ? 30000 : 12000;
constexpr uint8_t PmSamples = AIRQ_SEN55_EXTENDED_SAMPLING ? 5 : 1;
// Includes time for a new SCD40 conversion (~5 s) even on a warm SEN55 wake.
constexpr uint32_t SamplingTimeoutMs = 10000;

bool addReading(cJSON *object, const char *name, float value) {
    return isfinite(value) ? cJSON_AddNumberToObject(object, name, value) != nullptr
                           : cJSON_AddNullToObject(object, name) != nullptr;
}
}  // namespace

bool AirReadings::addToJson(cJSON *root) const {
    cJSON *pm = cJSON_AddObjectToObject(root, "sen55");
    cJSON *co2 = cJSON_AddObjectToObject(root, "scd40");
    return pm && co2
        && addReading(pm, "pm1.0", sen55.massConcentrationPm1p0)
        && addReading(pm, "pm2.5", sen55.massConcentrationPm2p5)
        && addReading(pm, "pm4.0", sen55.massConcentrationPm4p0)
        && addReading(pm, "pm10.0", sen55.massConcentrationPm10p0)
        && addReading(pm, "humidity", sen55.ambientHumidity)
        && addReading(pm, "temperature", sen55.ambientTemperature)
        && addReading(pm, "voc", sen55.vocIndex)
        && addReading(pm, "nox", sen55.noxIndex)
        && addReading(co2, "co2", scd40.co2 ? scd40.co2 : NAN)
        && addReading(co2, "humidity", scd40.humidity)
        && addReading(co2, "temperature", scd40.temperature);
}


AirReadings Sensor::readings() {
    portENTER_CRITICAL(&_readingsLock);
    const AirReadings copy = _published;
    portEXIT_CRITICAL(&_readingsLock);
    return copy;
}

void Sensor::startSampling(bool coldStart) {
    _startedMs = millis();
    _warmupMs = coldStart ? WarmupMs : 0;
    _nextPollMs = _nextPmMs = 0;
    _pmCount = 0;
    memset(_pmSum, 0, sizeof(_pmSum));
    _batch = AirReadings{};
    _sampling = true;
}

void Sensor::pollSampling() {
    if (!_sampling) return;
    const uint32_t sinceStart = millis() - _startedMs;
    if (sinceStart < _warmupMs) return;
    const uint32_t elapsed = sinceStart - _warmupMs;
    if (elapsed < SamplingTimeoutMs) {
        if (elapsed < _nextPollMs) return;
        _nextPollMs = elapsed + 250;
        if (!_batch.scd40.co2) readSCD40();
        if (_pmCount < PmSamples && elapsed >= _nextPmMs) readSEN55(elapsed);
        if (!_batch.scd40.co2 || _pmCount < PmSamples) return;
    } else {
        log_w("Sampling timeout: PM %u/%u, SCD40 ready=%d", _pmCount, PmSamples, _batch.scd40.co2 != 0);
    }

    // Preserve valid channels on timeout, but never publish a partial PM average.
    portENTER_CRITICAL(&_readingsLock);
    _published = _batch;
    portEXIT_CRITICAL(&_readingsLock);
    _sampling = false;
}

void Sensor::readSCD40() {
    bool ready = false;
    if (_scd4x.getDataReadyFlag(ready) || !ready) return;
    uint16_t co2;
    float temperature, humidity;
    if (_scd4x.readMeasurement(co2, temperature, humidity) || !co2) return;
    _batch.scd40.co2 = co2;
    _batch.scd40.temperature = temperature;
    _batch.scd40.humidity = humidity;
}

void Sensor::readSEN55(uint32_t elapsed) {
    bool ready = false;
    if (_sen5x.readDataReady(ready) || !ready) return;
    float pm[4], humidity, temperature, voc, nox;
    if (_sen5x.readMeasuredValues(pm[0], pm[1], pm[2], pm[3], humidity, temperature, voc, nox)) return;
    _nextPmMs = elapsed + 1000;

    // A missing gas index does not invalidate the PM readings, or vice versa.
    auto &s = _batch.sen55;
    s.ambientHumidity = humidity;
    s.ambientTemperature = temperature;
    s.vocIndex = voc;
    s.noxIndex = nox;
    for (float value : pm) {
        if (!isfinite(value) || value < 0) return;
    }
    for (int i = 0; i < 4; ++i) _pmSum[i] += pm[i];
    if (++_pmCount == PmSamples) {
        s.massConcentrationPm1p0 = _pmSum[0] / PmSamples;
        s.massConcentrationPm2p5 = _pmSum[1] / PmSamples;
        s.massConcentrationPm4p0 = _pmSum[2] / PmSamples;
        s.massConcentrationPm10p0 = _pmSum[3] / PmSamples;
    }
}


bool Sensor::getBatteryVoltageRaw() {
    static_assert(BAT_ADC_PIN == ADC2_CHANNEL_3_GPIO_NUM, "Battery pin must match ADC2 channel 3");
    constexpr auto channel = ADC2_CHANNEL_3;
    constexpr auto attenuation = ADC_ATTEN_DB_11;
    constexpr auto width = ADC_WIDTH_BIT_12;

    if (adc2_config_channel_atten(channel, attenuation) != ESP_OK) {
        log_w("Failed to configure battery ADC");
        return false;
    }

    esp_adc_cal_characteristics_t adc_chars = {};
    auto calibration = esp_adc_cal_characterize(ADC_UNIT_2, attenuation, width, 1100, &adc_chars);
    if (calibration == ESP_ADC_CAL_VAL_NOT_SUPPORTED) {
        log_w("Battery ADC calibration unavailable");
        return false;
    }

    // Bound ADC2 arbitration retries across the whole batch. Never publish a partial batch.
    constexpr int samples = 8;
    int retries = 2;
    uint32_t sum = 0;
    for (int count = 0; count < samples;) {
        int raw = 0;
        esp_err_t err = adc2_get_raw(channel, width, &raw);
        if ((err == ESP_ERR_INVALID_STATE || err == ESP_ERR_TIMEOUT) && retries > 0) {
            --retries;
            delay(2);
            continue;
        }
        if (err != ESP_OK || raw <= 0 || raw >= 4095) {
            log_w("Battery ADC read failed: %s, raw=%d", esp_err_to_name(err), raw);
            return false;
        }
        const uint32_t mv = esp_adc_cal_raw_to_voltage(raw, &adc_chars);
        if (mv == 0) {
            return false;
        }
        sum += mv;
        ++count;
    }
    battery.raw = (sum + samples / 2) / samples;
    return true;
}


void Sensor::getTimeString() {
    I2C_BM8563_TimeTypeDef time;
    _bm8563.getTime(&time);
    sprintf(this->time.time, "%02d:%02d", time.hours, time.minutes);
}


void Sensor::getDateString() {
    I2C_BM8563_DateTypeDef date;
    _bm8563.getDate(&date);
    sprintf(this->time.date, "%04d-%02d-%02d", date.year, date.month, date.date);
}
