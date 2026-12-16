#pragma once
#include <Arduino.h>
#ifndef SAULINK_DESKTOP
#include <Preferences.h>
#endif
#include <string>
#include <vector>

struct Profile {
    String ssid, password, host, call, key, monitors;
    String sysop, description;
    uint16_t port = 5300;
    uint32_t tg = 2329;
    uint8_t volume = 96, gain = 100;
    bool remote = false, dark = true, extPtt = false;
};
constexpr unsigned ProfileCount = 4;
constexpr unsigned MaxSysopBytes = 48, MaxDescriptionBytes = 96;

inline bool wifiSettingsChanged(const Profile& a, const Profile& b) {
    return a.ssid != b.ssid || a.password != b.password;
}

inline bool linkSettingsChanged(const Profile& a, const Profile& b) {
    return a.host != b.host || a.port != b.port || a.remote != b.remote ||
        a.key != b.key || (!a.remote && a.call != b.call);
}
bool parseNumber(const char* input, uint32_t max, uint32_t& value);
bool parseMonitors(const char* input, std::vector<uint32_t>& groups);
Profile loadProfile(unsigned index);
bool saveProfile(unsigned index, const Profile& profile);
unsigned activeProfile();
bool selectProfile(unsigned index);

struct AudioTuning {
    uint8_t codecGain = 14;
    uint8_t micBoost = 6;
    uint8_t rxBoost = 12;
};

struct RxPeaks {
    unsigned before = 0;
    unsigned after = 0;
};

enum class ScreensaverMode : uint8_t { Off, LogoClock, Clock };
struct ScreensaverSettings {
    ScreensaverMode mode = ScreensaverMode::Off;
    uint8_t delayIndex = 1;
};
ScreensaverSettings loadScreensaverSettings();
bool saveScreensaverSettings(ScreensaverSettings settings);

bool loadPttToggle();
bool savePttToggle(bool enabled);
