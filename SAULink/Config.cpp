#include "Config.h"
#include <algorithm>

bool parseNumber(const char* input, uint32_t max, uint32_t& value) {
    if (!*input) return false;
    uint64_t result = 0;
    for (; *input; ++input) {
        if (*input < '0' || *input > '9') return false;
        result = result * 10 + (*input - '0');
        if (result > max) return false;
    }
    value = result;
    return true;
}

bool parseMonitors(const char* input, std::vector<uint32_t>& groups) {
    groups.clear();
    if (!*input) return true;
    String list(input);
    for (int start = 0; start < static_cast<int>(list.length());) {
        const int comma = list.indexOf(',', start);
        String field = list.substring(start, comma < 0 ? list.length() : comma);
        field.trim();
        uint32_t group;
        if (!parseNumber(field.c_str(), UINT32_MAX, group) || !group || groups.size() >= 32)
            return false;
        groups.push_back(group);
        if (comma < 0) break;
        start = comma + 1;
        if (start == static_cast<int>(list.length())) return false;
    }
    std::sort(groups.begin(), groups.end());
    groups.erase(std::unique(groups.begin(), groups.end()), groups.end());
    return true;
}

#ifndef SAULINK_DESKTOP
namespace {
struct StoredProfile {
    uint8_t version, remote, dark, ext, volume, gain;
    uint16_t port;
    uint32_t tg;
    char ssid[33], password[65], host[254], call[33], key[129], monitors[353];
};
struct StoredNodeInfo {
    char sysop[MaxSysopBytes + 1], description[MaxDescriptionBytes + 1];
};
String nodeInfoKey(unsigned index) { return String("nodeinfo") + index; }
String profileKey(unsigned index) { return String("profile") + index; }
}

Profile loadProfile(unsigned index) {
    Preferences prefs;
    Profile p;
    StoredProfile saved{};
    if (!prefs.begin("saulink", true) ||
        prefs.getBytes(profileKey(index).c_str(), &saved, sizeof(saved)) != sizeof(saved) ||
        saved.version != 1) return p;
    const auto text = [](const auto& field) { return String(field, strnlen(field, sizeof(field))); };
    p.ssid = text(saved.ssid);
    p.password = text(saved.password);
    p.host = text(saved.host);
    p.call = text(saved.call);
    p.key = text(saved.key);
    p.monitors = text(saved.monitors);
    p.port = saved.port;
    p.tg = saved.tg;
    p.remote = saved.remote;
    p.dark = saved.dark;
    p.extPtt = saved.ext;
    p.volume = saved.volume;
    p.gain = saved.gain > 100 ? 100 : saved.gain;
    StoredNodeInfo node{};
    if (prefs.getBytesLength(nodeInfoKey(index).c_str()) == sizeof(node) &&
        prefs.getBytes(nodeInfoKey(index).c_str(), &node, sizeof(node)) == sizeof(node)) {
        p.sysop = text(node.sysop);
        p.description = text(node.description);
    }
    return p;
}

bool saveProfile(unsigned index, const Profile& p) {
    StoredProfile s{};
    s.version = 1;
    s.remote = p.remote;
    s.dark = p.dark;
    s.ext = p.extPtt;
    s.volume = p.volume;
    s.gain = p.gain;
    s.port = p.port;
    s.tg = p.tg;
    p.ssid.toCharArray(s.ssid, sizeof(s.ssid));
    p.password.toCharArray(s.password, sizeof(s.password));
    p.host.toCharArray(s.host, sizeof(s.host));
    p.call.toCharArray(s.call, sizeof(s.call));
    p.key.toCharArray(s.key, sizeof(s.key));
    p.monitors.toCharArray(s.monitors, sizeof(s.monitors));
    Preferences prefs;
    if (!prefs.begin("saulink") ||
        prefs.putBytes(profileKey(index).c_str(), &s, sizeof(s)) != sizeof(s)) return false;
    const auto key = nodeInfoKey(index);
    if (!p.sysop.length() && !p.description.length())
        return !prefs.isKey(key.c_str()) || prefs.remove(key.c_str());
    StoredNodeInfo node{};
    p.sysop.toCharArray(node.sysop, sizeof(node.sysop));
    p.description.toCharArray(node.description, sizeof(node.description));
    return prefs.putBytes(key.c_str(), &node, sizeof(node)) == sizeof(node);
}

unsigned activeProfile() {
    Preferences prefs;
    if (!prefs.begin("saulink", true)) return 0;
    const unsigned index = prefs.getUChar("active", 0);
    return index < ProfileCount ? index : 0;
}

bool selectProfile(unsigned index) {
    Preferences prefs;
    return index < ProfileCount && prefs.begin("saulink") && prefs.putUChar("active", index) == 1;
}

#endif

#ifdef SAULINK_DESKTOP
namespace { ScreensaverSettings desktopScreensaver; }
#endif

ScreensaverSettings loadScreensaverSettings() {
#ifdef SAULINK_DESKTOP
    return desktopScreensaver;
#else
    Preferences prefs;
    if (!prefs.begin("saulink", true)) return {};
    const unsigned packed = prefs.getUChar("screensaver", 4);
    if (packed >= 16 || (packed & 3) > 2) return {};
    return {static_cast<ScreensaverMode>(packed & 3), static_cast<uint8_t>(packed >> 2)};
#endif
}

bool saveScreensaverSettings(ScreensaverSettings settings) {
#ifdef SAULINK_DESKTOP
    desktopScreensaver = settings;
    return true;
#else
    Preferences prefs;
    const uint8_t packed = (settings.delayIndex << 2) | static_cast<uint8_t>(settings.mode);
    return prefs.begin("saulink") && prefs.putUChar("screensaver", packed) == 1;
#endif
}

#ifdef SAULINK_DESKTOP
namespace { bool desktopPttToggle; }
#endif

bool loadPttToggle() {
#ifdef SAULINK_DESKTOP
    return desktopPttToggle;
#else
    Preferences prefs;
    return prefs.begin("saulink", true) && prefs.getBool("pttToggle", false);
#endif
}

bool savePttToggle(bool enabled) {
#ifdef SAULINK_DESKTOP
    desktopPttToggle = enabled;
    return true;
#else
    Preferences prefs;
    return prefs.begin("saulink") && prefs.putBool("pttToggle", enabled) == 1;
#endif
}
