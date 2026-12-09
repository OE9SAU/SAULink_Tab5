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
const std::deque<std::string> heard{"HB9ABC / TG 2329", "OE1XYZ / TG 2329"};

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
Profile profile = sample();
unsigned active = 0;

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
void digit(char value) {
    const char text[] = {'D', 'T', 'M', 'F', ' ', value, ' ', '(', 'D', 'e', 'm', 'o', ')', 0};
    ui::message(text);
}
void level(bool volume, unsigned value, bool save) {
    if (volume) profile.volume = value;
    else profile.gain = value;
    if (save) profiles.at(active) = profile;
}
void startOta(const String&, const String&) { ui::message("WSL-Test: kein Firmware-Update"); }
}

int main(int argc, char** argv) {
    if (!ui::begin()) return 1;
    profiles.fill(sample());
    ui::home(app::profile);
    if (argc == 2 && std::strcmp(argv[1], "--smoke") == 0) {
        render();
        lv_refr_now(nullptr);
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
