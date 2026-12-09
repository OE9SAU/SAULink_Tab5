#pragma once
#include "Config.h"
#include <deque>
#include <set>
#include <lvgl.h>

namespace ui {
extern bool touchPtt;
extern unsigned page;
bool begin();
void home(const Profile& profile);
struct Dashboard {
    uint32_t revision;
    const String& status;
    const std::string& speaker;
    uint32_t speakerGroup;
    const std::set<std::string>& clients;
    const std::deque<std::string>& heard;
    bool connected;
    uint32_t monitorGroup = 0;
};
void refresh(const Profile& profile, const Dashboard& data, bool transmitting, bool usable, int battery);
void message(const char* text);
}

namespace app {
extern Profile profile;
extern unsigned active;
extern bool speakerMuted;
void toggleMute();
void apply(unsigned index, const Profile& next);
void selectTg(uint32_t group);
void digit(char value);
void level(bool volume, unsigned value, bool save);
void startOta(const String& url, const String& sha);
}
