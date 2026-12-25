#pragma once

#define USER_BTN_A 0
#define USER_BTN_B 8

#define POWER_HOLD 46
#define BUZZER_PIN 9

#define GROVE_SDA 13
#define GROVE_SCL 15

#define I2C1_SDA_PIN 11
#define I2C1_SCL_PIN 12

#define BAT_ADC_PIN 14

// Loaded battery voltage in mV (after the 1:1 divider correction).
#define BATTERY_LOW_MV 3500
#define BATTERY_RECOVER_MV 3600
#define BATTERY_SHUTDOWN_MV 3300

// Opt in only for board validation of the loaded threshold and USB handover.
#ifndef AIRQ_LOW_BATTERY_SHUTDOWN
#define AIRQ_LOW_BATTERY_SHUTDOWN 0
#endif

#define SEN55_POWER_EN 10

// 0: one PM reading after 12 s. 1: 30 s warm-up and five readings at 1 Hz.
// Only cold starts need warm-up. Extended sampling increases battery use.
#ifndef AIRQ_SEN55_EXTENDED_SAMPLING
#define AIRQ_SEN55_EXTENDED_SAMPLING 0
#endif

#define USER_BUTTON_POWER 42

#define EPD_MOSI 6
#define EPD_MISO -1
#define EPD_SCLK 5
#define EPD_DC   3
#define EPD_FREQ 40000000

#define EPD_CS   4
#define EPD_RST  2
#define EPD_BUSY 1

#define APP_VERSION "0.2.0"

#define FORMAT_FILESYSTEM false
#define FILESYSTEM LittleFS

/* Number of retries for ezdata failed data upload
 *
 * ezdata上传数据失败的重试次数
 */
#define EZDATA_UPLOAD_RETRY_COUNT 3

/* EzData HTTP request/response trace logging (0=off, 1=on)
 *
 * EzData HTTP 完整报文调试日志开关
 */
#ifndef EZDATA_HTTP_DEBUG
#define EZDATA_HTTP_DEBUG 0
#endif

/* Main-screen awake budget in seconds. First sampling and upload grace take priority.
 *
 * 主界面唤醒时间预算（秒），优先完成首轮采样并预留上传时间
 */
#define AIRQ_SHUTDOWN_TIMEOUT 10

/* WiFi connection timeout, unit is seconds
 *
 * WiFi连接超时时间，单位是秒
 */
#define WIFI_CONNECT_TIMEOUT 10
