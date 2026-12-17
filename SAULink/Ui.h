#pragma once
#include "Config.h"
#include "LastHeard.h"
#include <deque>
#include <set>
#include <vector>
#include <lvgl.h>

inline constexpr char DtmfKeys[] = "123A456B789C*0#D";
inline constexpr unsigned MaxDtmfDigits = 24;

namespace ui {
extern bool touchPtt;
extern unsigned page;
bool dtmfPageActive();
void refreshAudioPeaks();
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
extern AudioTuning audioTuning;
void applyAudioTuning();
bool saveAudioTuning();
RxPeaks takeAudioPeaks();
extern unsigned active;
extern bool speakerMuted;
extern bool screenFlipped;
bool setScreenRotation(bool flipped);
inline constexpr uint8_t MinDisplayBrightness = 10;
inline constexpr uint8_t DefaultDisplayBrightness = 63;
extern uint8_t displayBrightness;
bool setDisplayBrightness(uint8_t percent, bool save);
String wifiAddress();
struct WifiNetwork {
    String ssid;
    const char* security;
    int signal;
    bool open;
};
enum class WifiScanState { Running, Complete, Failed };
bool startWifiScan();
WifiScanState pollWifiScan(std::vector<WifiNetwork>& networks);
void toggleMute();
void apply(unsigned index, const Profile& next);
void selectTg(uint32_t group);
void sendDtmf(const char* command);
void level(bool volume, unsigned value, bool save);
void loadGithubVersions();
void startGithubOta(const String& version);
void startOta(const String& url, const String& sha);
}
