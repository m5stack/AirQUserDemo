# M5STACK AirQ User Demo

## Documentation

- [EZDATA `raw` Data Format Change](./AboutEzdataRawData.md) (v0.1.2 → v0.2.0)

## SEN55 sampling and battery life

Choose `AIRQ_SEN55_EXTENDED_SAMPLING` in `config.h` (or set it with a build flag) and rebuild the firmware. Changing this option does not require a LittleFS upload. It is independent of `AIRQ_LOW_BATTERY_SHUTDOWN`.

| Value | Cold-start warm-up | PM1.0, PM2.5, PM4.0 and PM10 |
| --- | --- | --- |
| `0` (default) | 12 s | One ready sample per channel to limit battery use. |
| `1` | 30 s | Average five fresh samples per channel, about one second apart. |

Battery wake-ups restart the SEN55. On USB, an ESP timer wake skips warm-up if the sensor has stayed powered. The sleep interval starts at shutdown, **not** at the start of a measurement. Extended sampling therefore increases both battery use and the time between reports.

Both modes trade accuracy for power. [Sensirion's reduced-power guide](https://sensirion.com/media/documents/1B417576/62F0B936/Reduced_Power_Operation_SEN5x.pdf) (§§2.1–2.2) recommends 30–60 s of start-up and suggests averaging another 30 s for best accuracy. The guide advises against start-up times below 8 s. The 12 s default is a power-saving compromise, and neither mode implements the full averaging period.

After warm-up, the firmware allows up to 10 s for sensor data. It keeps valid readings from either sensor but never reports a partial PM average. Unavailable readings appear as `--` on screen and `null` in `GET /api/v1/status` and EzData `raw`. Zero PM is valid. The status endpoint returns the last completed batch, or `null` readings before the first one.

**VOC and NOx:** Power loss restarts the gas algorithms. The firmware does not save VOC state to NVS. Treat battery-mode indices as indicative only, not as calibrated trends. For continuous gas monitoring, keep the device on USB power and allow time for the algorithms to learn.

## Wake-up interval

The setup page and `POST /api/v1/config` accept `config.rtc.sleep_interval` in seconds:

- 1–255: any whole second.
- 300–15300 (4 h 15 min): multiples of 60 only. Use 300 or 360 instead of 330.

The same setting applies on battery and USB. Invalid intervals return HTTP 400 without applying the other settings in the request.

For older configurations, the firmware rounds intervals above 255 seconds down to whole minutes and caps them at 15300 seconds. Missing or non-positive intervals use 60 seconds. `GET /api/v1/info` reports the saved `sleep_interval` and the runtime `effective_interval`. A valid replacement must be saved explicitly. Back up your configuration before uploading a full LittleFS image, which replaces `db.json`.

## Supported framework

- Arduino IDE
- PlatformIO (Recommended)


## Arduino IDE

1. For Arduino IDE installation, please refer to https://docs.m5stack.com/en/arduino/arduino_ide.

2. Install the following dependent libraries:

    - [m5stack/M5GFX @ 0.1.17](https://github.com/m5stack/M5GFX/tree/0.1.16)
    - [m5stack/M5Unified @ 0.1.17](https://github.com/m5stack/M5Unified/tree/0.1.16)
    - [Sensirion/Sensirion Core 0.7.1](https://github.com/Sensirion/arduino-core/tree/0.7.1)
    - [sensirion/Sensirion I2C SEN5X 0.3.0](https://github.com/Sensirion/arduino-i2c-sen5x/tree/0.3.0)
    - [sensirion/Sensirion I2C SCD4x @ 0.4.0](https://github.com/Sensirion/arduino-i2c-scd4x/tree/0.4.0)
    - [tanakamasayuki/I2C BM8563 RTC @ 1.0.4](https://github.com/tanakamasayuki/I2C_BM8563/tree/1.0.4)
    - [mathertel/OneButton @ 2.0.3](https://github.com/mathertel/OneButton/tree/2.0.3)
    - [bblanchon/ArduinoJson @ 6.21.3](https://github.com/bblanchon/ArduinoJson/tree/v6.21.3)

3. Install ESP32 LittleFS Uploader

    1. Arduino IDE 1.8.x: [Install ESP32 LittleFS Uploader](https://randomnerdtutorials.com/install-esp32-filesystem-uploader-arduino-ide/)

    2. Arduino IDE 2.x: [Install ESP32 LittleFS Uploader](https://randomnerdtutorials.com/arduino-ide-2-install-esp32-littlefs/)

4. Click `upload` , Wait for compilation and writing to complete.

    ![](./assets/arduino_config.png)

5. Then, upload the files to the ESP32 board. Press [Ctrl] + [Shift] + [P] on Windows or [⌘] + [Shift] + [P] on MacOS to open the command palette. Search for the Upload LittleFS to Pico/ESP8266/ESP32 command and click on it.


## PlatformIO (Recommended)

1. Install [Visual Studio Code](https://code.visualstudio.com/) and [Python](https://www.python.org/)

2. Search for the `PlatformIO` plugin in the `VisualStudioCode` extension and install it.

3. After the installation is complete, you need to restart `VisualStudioCode`

4. After restarting `VisualStudioCode`, select `File` in the upper left corner of `VisualStudioCode` -> `Open Folder` -> select the `AirQUserDemo` directory

5. Wait for the installation of third-party dependent libraries to complete

6. Click `→` to upload firmware

7. Click `Upload Filesystem Image` or enter `pio run -t uploadfs` in the PlatformIO terminal to upload filesystem firmware
