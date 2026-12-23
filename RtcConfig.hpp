#pragma once

struct RtcConfig {
    static constexpr int DefaultSeconds = 60;
    static constexpr int MaxTicks = 255;

    // Unrelated saves (e.g. Wi-Fi reconnects) must not overwrite a legacy setting.
    double savedInterval = DefaultSeconds;
    int sleepInterval = DefaultSeconds;

    // BM8563 uses an 8-bit counter in seconds, switching to minutes above 255 s.
    static int effectiveSeconds(double seconds) {
        if (!(seconds >= 1)) return DefaultSeconds;
        if (seconds >= MaxTicks * 60) return MaxTicks * 60;
        const int whole = static_cast<int>(seconds);
        return whole <= MaxTicks ? whole : (whole / 60) * 60;
    }

    static bool isValid(double seconds) {
        return seconds == effectiveSeconds(seconds);
    }

    void setInterval(double seconds) {
        savedInterval = seconds;
        sleepInterval = effectiveSeconds(seconds);
    }
};
