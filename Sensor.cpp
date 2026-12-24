#include "Sensor.hpp"

#include "config.h"
#include <driver/adc.h>
#include <esp_adc_cal.h>
#include <soc/adc_channel.h>

bool Sensor::getSCD40MeasurementResult() {
    // Read Measurement  SCD40
    // uint16_t co2 = 0;
    // float temperature = 0.0f;
    // float humidity = 0.0f;
    bool isDataReady = false;
    uint16_t error = _scd4x.getDataReadyFlag(isDataReady);
    if (error) {
        errorToString(error, _errorMessage, 256);
        log_w("Error trying to execute getDataReadyFlag(): %s", _errorMessage);
        return false;
    }
    if (!isDataReady) {
        return false;
    }

    error = _scd4x.readMeasurement(scd40.co2, scd40.temperature, scd40.humidity);
    if (error) {
        errorToString(error, _errorMessage, 256);
        log_w("Error trying to execute readMeasurement(): %s", _errorMessage);
        return false;
    } else if (scd40.co2 == 0) {
        log_w("Invalid sample detected, skipping.");
        return false;
    } else {
        log_d("SCD40 Measurement Result:");
        log_d("  Co2: %d ppm", scd40.co2);
        log_d("  Temperature: %f °C", scd40.temperature);
        log_d("  Humidity: %f %RH", scd40.humidity);
        return true;
    }
    return false;
}


bool Sensor::getSEN55MeasurementResult() {
    // Read Measurement SEN55
    uint16_t error = _sen5x.readMeasuredValues(
        sen55.massConcentrationPm1p0,
        sen55.massConcentrationPm2p5,
        sen55.massConcentrationPm4p0,
        sen55.massConcentrationPm10p0,
        sen55.ambientHumidity,
        sen55.ambientTemperature,
        sen55.vocIndex,
        sen55.noxIndex
    );

    if (error) {
        errorToString(error, _errorMessage, 256);
        log_w("Error trying to execute readMeasuredValues(): %s", _errorMessage);
        return false;
    } else {
        log_d("SEN55 Measurement Result:");
        log_d("  PM1.0: %f µg/m³", sen55.massConcentrationPm1p0);
        log_d("  PM2.5: %f µg/m³", sen55.massConcentrationPm2p5);
        log_d("  PM4.0: %f µg/m³", sen55.massConcentrationPm4p0);
        log_d("  PM10.0: %f µg/m³", sen55.massConcentrationPm10p0);
        if (isnan(sen55.ambientHumidity)) {
            log_d("  AmbientHumidity: n/a");
        } else {
            log_d("  AmbientHumidity: %f %RH",sen55.ambientHumidity);
        }
        if (isnan(sen55.ambientTemperature)) {
            log_d("  AmbientTemperature: n/a");
        } else {
            log_d("  AmbientTemperature: %f °C", sen55.ambientTemperature);
        }

        if (isnan(sen55.vocIndex)) {
            log_d("  VOC Index: n/a");
        } else {
            log_d("  VOC Index: %f", sen55.vocIndex);
        }

        if (isnan(sen55.noxIndex)) {
            log_d("  NOx Index: n/a");
        } else {
            log_d("  NOx Index: %f", sen55.noxIndex);
        }
        return true;
    }
    return false;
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
