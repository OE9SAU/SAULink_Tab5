#pragma once

inline constexpr int BatteryUnknown = -1;
inline constexpr int BatteryUsb = -2;

class BatteryStatus {
public:
    // The INA226 samples the 2S pack rail. With no pack on USB the
    // charger can drive this rail between about 4.2 V and 8.4 V.
    int sample(int millivolts) {
        if (millivolts <= 0) {
            stableSamples = 0;
            return BatteryUnknown;
        }

        const int step = millivolts - lastMillivolts;
        const bool implausible = millivolts < 6000 ||
            (lastMillivolts != 0 && (step > 1000 || step < -1000));
        lastMillivolts = millivolts;
        if (implausible) {
            absent = true;
            stableSamples = 0;
        } else if (stableSamples < RecoverySamples) {
            ++stableSamples;
        }

        // At one sample per three seconds, require a minute of plausible
        // readings before clearing a confirmed absence.
        if (stableSamples == RecoverySamples) absent = false;
        if (absent) return BatteryUsb;
        if (stableSamples < 2) return BatteryUnknown;

        // Keep the existing M5Unified Tab5 voltage-to-percentage scale.
        const int percent = (millivolts / 2 - 3300) * 100 / 800;
        return percent < 0 ? 0 : percent > 100 ? 100 : percent;
    }

private:
    static constexpr unsigned RecoverySamples = 20;
    int lastMillivolts = 0;
    unsigned stableSamples = 0;
    bool absent = false;
};
