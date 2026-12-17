#include "Ui.h"
#include <SDL.h>
#include <array>
#include <cstring>

namespace {
std::array<Profile, ProfileCount> profiles;
uint32_t revision = 1;
const String status = "WSL-Test / Beispieldaten";
const std::string speaker = "HB9ABC";
const std::set<std::string> clients{"HB9ABC", "HB9DEF", "OE1XYZ"};
const std::deque<HeardEntry> heard{
    {"14:32:08", "HB9ABC", 2329, 0, true, std::nullopt},
    {"14:30:51", "OE1XYZ", 2329, 0, false, 12000},
};

Profile sample() {
    Profile profile;
    profile.ssid = "WSL-Demo";
    profile.host = "reflector.example";
    profile.call = "DEMO";
    profile.key = "demo";
    profile.monitors = "228, 232";
    return profile;
}

void render() {
    const ui::Dashboard data{revision, status, speaker, 2329, clients, heard, true};
    ui::refresh(app::profile, data, ui::touchPtt, true, 82);
    lv_timer_handler();
}
}

Profile loadProfile(unsigned index) { return profiles.at(index); }

namespace app {
AudioTuning audioTuning;
void applyAudioTuning() {}
bool saveAudioTuning() { return true; }
RxPeaks takeAudioPeaks() { return {}; }
Profile profile = sample();
unsigned active = 0;
bool speakerMuted = false;
bool screenFlipped = false;
bool setScreenRotation(bool flipped) { screenFlipped = flipped; return true; }
uint8_t displayBrightness = DefaultDisplayBrightness;
String wifiAddress() { return {}; }
bool startWifiScan() { return true; }
WifiScanState pollWifiScan(std::vector<WifiNetwork>& networks) {
    networks = {{"Demo-WLAN", "WPA2", -43, false}, {"Demo-Gaeste", "Offen", -71, true}};
    return WifiScanState::Complete;
}
bool setDisplayBrightness(uint8_t percent, bool save) {
    if (save) displayBrightness = percent;
    return true;
}
void toggleMute() { speakerMuted = !speakerMuted; }

void apply(unsigned index, const Profile& next) {
    profiles.at(index) = next;
    active = index;
    profile = next;
    ++revision;
    ui::home(profile);
}
void selectTg(uint32_t group) {
    profile.tg = group;
    profiles.at(active).tg = group;
}
void sendDtmf(const char* command) {
    ui::message(command[0] ? "WSL-Test: DTMF-Befehl eingegeben." : "Bitte einen DTMF-Befehl eingeben.");
}
void level(bool volume, unsigned value, bool save) {
    if (volume) profile.volume = value;
    else profile.gain = value;
    if (save) profiles.at(active) = profile;
}
void loadGithubVersions() { ui::message("WSL-Test: kein Firmware-Update"); }
void startGithubOta(const String&) { ui::message("WSL-Test: kein Firmware-Update"); }
void startOta(const String&, const String&) { ui::message("WSL-Test: kein Firmware-Update"); }
}

int main(int argc, char** argv) {
    if (!ui::begin()) return 1;
    profiles.fill(sample());
    ui::home(app::profile);
    if (argc == 2 && std::strcmp(argv[1], "--smoke") == 0) {
        render();
        lv_refr_now(nullptr);
        auto* screen = lv_screen_active();
        lv_obj_t* mute = nullptr;
        lv_obj_t* clock = nullptr;
        for (uint32_t i = 0; i < lv_obj_get_child_count(screen); ++i) {
            auto* child = lv_obj_get_child(screen, i);
            if (lv_obj_check_type(child, &lv_label_class) && lv_obj_get_y(child) == 658)
                clock = child;
            auto* caption = lv_obj_get_child(child, 0);
            if (caption && lv_obj_check_type(caption, &lv_label_class) &&
                std::strcmp(lv_label_get_text(caption), LV_SYMBOL_VOLUME_MAX) == 0) {
                mute = child;
            }
        }
        if (!mute || lv_obj_get_x(mute) != 325) return 2;
        if (!clock || lv_obj_get_x(clock) + lv_obj_get_width(clock) != 1248 ||
            lv_obj_get_style_text_align(clock, 0) != LV_TEXT_ALIGN_RIGHT) return 5;
        const char* dateTime = lv_label_get_text(clock);
        if (std::strlen(dateTime) != 17 || dateTime[2] != '.' || dateTime[14] != ':' ||
            dateTime[0] == '-') return 6;
        const auto savedVolume = app::profile.volume;
        lv_obj_send_event(mute, LV_EVENT_CLICKED, nullptr);
        if (!app::speakerMuted || app::profile.volume != savedVolume ||
            std::strcmp(lv_label_get_text(lv_obj_get_child(mute, 0)), LV_SYMBOL_MUTE LV_SYMBOL_CLOSE) != 0) return 3;
        lv_obj_send_event(mute, LV_EVENT_CLICKED, nullptr);
        if (app::speakerMuted || app::profile.volume != savedVolume ||
            std::strcmp(lv_label_get_text(lv_obj_get_child(mute, 0)), LV_SYMBOL_VOLUME_MAX) != 0) return 4;
        app::profile.dark = false;
        ui::home(app::profile);
        render();
        lv_refr_now(nullptr);
        return 0;
    }
    while (lv_display_get_default()) {
        render();
        SDL_Delay(5);
    }
}
