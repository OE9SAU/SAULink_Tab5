#pragma once
#include "Config.h"
#include "LastHeard.h"
#include <deque>
#include <set>
#include <vector>
#include <lvgl.h>

namespace ui {
extern bool touchPtt;
extern unsigned page;
bool begin();
void rotateScreen(bool flipped);
void home(const Profile& profile);
struct Dashboard {
    uint32_t revision;
    const String& status;
    const std::string& speaker;
    uint32_t speakerGroup;
    const std::set<std::string>& clients;
    const std::deque<HeardEntry>& heard;
    bool connected;
    uint32_t monitorGroup = 0;
};
void refresh(const Profile& profile, const Dashboard& data, bool transmitting, bool usable, int battery);
void message(const char* text);
void showReleaseLoading();
void showReleaseList(const std::vector<String>& versions);
void showOtaProgress();
void showOtaWriting();
void updateOtaProgress(unsigned percent);
void showOtaError(const char* text);
}

namespace app {
extern Profile profile;
extern unsigned active;
extern bool speakerMuted;
extern bool screenFlipped;
bool toggleScreen();
void toggleMute();
void apply(unsigned index, const Profile& next);
void selectTg(uint32_t group);
void digit(char value);
void level(bool volume, unsigned value, bool save);
void loadGithubVersions();
void startGithubOta(const String& version);
void startOta(const String& url, const String& sha);
}
