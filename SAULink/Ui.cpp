#include "Ui.h"
#include "Version.h"
#include "BatteryStatus.h"
#include "OtaRelease.h"
#include "ScreensaverLogo.h"
#ifdef SAULINK_DESKTOP
#include <openssl/sha.h>
#include <src/drivers/sdl/lv_sdl_window.h>
#include <src/drivers/sdl/lv_sdl_mouse.h>
#else
#include <M5Unified.h>
#include <esp_heap_caps.h>
#include <mbedtls/sha256.h>
#endif
#include <algorithm>
#include <string>
#include <cstring>
#include <ctime>

namespace ui {
bool touchPtt = false;
unsigned page = 0;
namespace {
enum { Home, Settings, Dtmf, Update, AudioMenu };
constexpr int DashboardOffset = 26;
enum Field { Ssid, Password, Host, Port, Call, Key, Group, Monitor, Sysop, Description, Https, Sha, FieldCount };
lv_obj_t* root;
lv_obj_t* keyboard;
lv_obj_t* fields[FieldCount];
lv_obj_t* feedback;
lv_obj_t* linkStatus;
lv_obj_t* batteryStatus;
lv_obj_t* speakerStatus;
lv_obj_t* clientList;
lv_obj_t* heardList;
std::vector<uint32_t> heardGroups;
lv_obj_t* groupStatus;
lv_obj_t* ptt;
lv_obj_t* clockLabel;
lv_obj_t* otaBar;
lv_obj_t* otaPercent;
lv_obj_t* releaseSelector;
lv_obj_t* dtmfInput;
lv_obj_t* peakLabel;
uint32_t lastPeakUpdate;
unsigned settingsTaps, settingsProfile;
AudioTuning previousTuning;
uint8_t previousVolume, previousGain;
void audioMenu();
void openAudioMenu(lv_event_t*);
std::vector<String> githubVersions;
String confirmedVersion;
uint32_t lastClockTick, lastSaverUpdate;
lv_obj_t* formParent;
lv_obj_t* headerSubtitle;
lv_obj_t* clientTitle;
lv_obj_t* pttHint;
lv_obj_t* wifiConnection;
lv_obj_t* wifiDialog;
lv_obj_t* wifiScanList;
lv_obj_t* wifiScanStatus;
lv_obj_t* wifiPasswordInput;
bool scanPending;
std::vector<app::WifiNetwork> scanNetworks;
String selectedSsid;
constexpr unsigned SettingsTabCount = 2;
lv_obj_t* settingsTabs[SettingsTabCount];
lv_obj_t* settingsPages[SettingsTabCount];
lv_obj_t* pttModes[2];
bool pttToggle, draftPttToggle;
bool pttAvailable;
lv_obj_t* theme;
lv_obj_t* saverMode;
lv_obj_t* saverDelay;
lv_obj_t* saverOverlay;
lv_obj_t* saverTime;
lv_obj_t* saverDate;
lv_obj_t* saverStatus;
lv_obj_t* saverAudio;
lv_obj_t* wifiStatus;
uint32_t lastWifiUpdate;
ScreensaverSettings saverSettings;
constexpr unsigned SaverMinutes[] = {1, 2, 5, 10};
lv_obj_t* profiles;
uint32_t shownRevision = UINT32_MAX;
bool displayedTx = false, displayedUsable = false;
bool paletteDark = true;
Profile draft;
constexpr uint32_t Accent = 0x245580;
constexpr uint32_t Red = 0xB62543;
constexpr uint32_t InkWhite = 0xFFFFFF;

uint32_t bg() { return paletteDark ? 0x111923 : 0xF1F5FA; }
uint32_t surface() { return paletteDark ? 0x192635 : 0xFFFFFF; }
uint32_t fg() { return paletteDark ? 0xEDF3FA : 0x172741; }
uint32_t muted() { return paletteDark ? 0xAEC3DB : 0x506886; }

uint32_t header() { return paletteDark ? 0x162235 : InkWhite; }
uint32_t line() { return paletteDark ? 0x30465F : 0xD5E0ED; }
uint32_t highlight() { return paletteDark ? 0x67BDFF : 0x135EA2; }

void textStyle(lv_obj_t* object, uint32_t color, const lv_font_t* font = &lv_font_montserrat_20) {
    lv_obj_set_style_text_color(object, lv_color_hex(color), 0);
    lv_obj_set_style_text_font(object, font, 0);
}
void boxStyle(lv_obj_t* object, uint32_t color) {
    lv_obj_set_style_bg_opa(object, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(object, lv_color_hex(color), 0);
    lv_obj_set_style_border_width(object, 0, 0);
    lv_obj_set_style_radius(object, 16, 0);
    lv_obj_set_style_pad_all(object, 0, 0);
}
lv_obj_t* label(lv_obj_t* parent, const char* value, int x, int y, uint32_t color,
                const lv_font_t* font = &lv_font_montserrat_20) {
    auto* object = lv_label_create(parent);
    lv_label_set_text(object, value);
    textStyle(object, color, font);
    lv_obj_set_pos(object, x, y);
    return object;
}
lv_obj_t* button(const char* value, int x, int y, int w, int h,
                 lv_event_cb_t callback, void* arg = nullptr, uint32_t color = Accent) {
    auto* object = lv_button_create(formParent);
    boxStyle(object, color);
    lv_obj_set_pos(object, x, y);
    lv_obj_set_size(object, w, h);
    auto* title = label(object, value, 0, 0, InkWhite);
    lv_obj_center(title);
    if (callback) lv_obj_add_event_cb(object, callback, LV_EVENT_CLICKED, arg);
    return object;
}
void reset(unsigned next, const char* title) {
    touchPtt = false;
    page = next;
    formParent = root;
    lv_obj_clean(root);
    saverOverlay = nullptr;
    wifiDialog = nullptr;
    lv_display_trigger_activity(nullptr);
    keyboard = nullptr;
    feedback = nullptr;
    for (auto& field : fields) field = nullptr;
    boxStyle(root, bg());
    lv_obj_set_style_radius(root, 0, 0);
    lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    auto* top = lv_obj_create(root);
    boxStyle(top, header());
    lv_obj_set_size(top, 1280, 77);
    lv_obj_set_style_radius(top, 0, 0);
    lv_obj_set_style_border_color(top, lv_color_hex(line()), 0);
    lv_obj_set_style_border_width(top, 1, 0);
    lv_obj_set_style_border_side(top, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_remove_flag(top, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(top, LV_OBJ_FLAG_CLICKABLE);
    constexpr int brandTop = 19;
    const auto* brandFont = &lv_font_montserrat_36;
    const auto* detailFont = &lv_font_montserrat_20;
    const int detailTop = brandTop + brandFont->line_height - brandFont->base_line
        - detailFont->line_height + detailFont->base_line;
    auto* brand = label(root, "SAULink Tab5", 28, brandTop, fg(), brandFont);
    auto* version = label(root, FirmwareVersion, 0, 0, muted(), detailFont);
    lv_obj_align_to(version, brand, LV_ALIGN_OUT_RIGHT_TOP, 8, detailTop - brandTop);
    const auto* subtitleFont = detailFont;
    auto* subtitle = headerSubtitle = label(root, title, 0, 0, muted(), subtitleFont);
    const int subtitleOffset = detailFont->line_height - detailFont->base_line
        - subtitleFont->line_height + subtitleFont->base_line;
    lv_obj_align_to(subtitle, version, LV_ALIGN_OUT_RIGHT_TOP, 20, subtitleOffset);
    if (next == Settings) {
        lv_obj_add_flag(subtitle, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_ext_click_area(subtitle, 8);
        lv_obj_add_event_cb(subtitle, openAudioMenu, LV_EVENT_CLICKED, nullptr);
    }
    feedback = label(root, "", next == Settings ? 120 : 30, 686, muted(), next == Settings ? &lv_font_montserrat_26 : detailFont);
    lv_obj_set_width(feedback, next == Settings ? 900 : 1218);
    if (next == Settings) lv_obj_set_style_text_align(feedback, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(feedback, LV_LABEL_LONG_DOT);
}
#ifndef SAULINK_DESKTOP
uint8_t baseRotation;
void displayFlush(lv_display_t* display, const lv_area_t* area, uint8_t* pixels) {
    const auto width = lv_area_get_width(area);
    const auto height = lv_area_get_height(area);
    M5.Display.pushImage(area->x1, area->y1, width, height,
                         reinterpret_cast<const lgfx::rgb565_t*>(pixels));
    lv_display_flush_ready(display);
}
void inputRead(lv_indev_t*, lv_indev_data_t* data) {
    const auto touch = M5.Touch.getDetail();
    data->state = touch.isPressed() ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    data->point.x = touch.x;
    data->point.y = touch.y;
}
#endif
void back(lv_event_t*) { home(app::profile); }

void keyboardEvent(lv_event_t* event) {
    const auto code = lv_event_get_code(event);
    if (code != LV_EVENT_READY && code != LV_EVENT_CANCEL) return;
    lv_keyboard_set_textarea(keyboard, nullptr);
    lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
}
void edit(lv_event_t* event) {
    auto* field = lv_event_get_target_obj(event);
    if (!keyboard) {
        keyboard = lv_keyboard_create(root);
        lv_obj_set_size(keyboard, 1280, 255);
        lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
        lv_obj_add_event_cb(keyboard, keyboardEvent, LV_EVENT_ALL, nullptr);
    }
    if (page == Settings) {
        const bool lowerField = lv_obj_get_y(field) + lv_obj_get_height(field) > 465;
        lv_obj_align(keyboard, lowerField ? LV_ALIGN_TOP_MID : LV_ALIGN_BOTTOM_MID,
                     0, lowerField ? 77 : 0);
        lv_obj_set_style_text_font(keyboard, &lv_font_montserrat_26, LV_PART_ITEMS);
    }
    const bool numeric = lv_event_get_user_data(event) != nullptr;
    lv_keyboard_set_mode(keyboard, numeric ? LV_KEYBOARD_MODE_NUMBER : LV_KEYBOARD_MODE_TEXT_LOWER);
    lv_keyboard_set_textarea(keyboard, field);
    lv_obj_move_foreground(keyboard);
    lv_obj_remove_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
}
void field(Field id, const char* name, const char* initialText, int x, int y,
           unsigned limit, bool secret = false, bool numeric = false, int width = 568) {
    const bool large = page == Settings || (page == Home && id == Group);
    const auto* font = large ? &lv_font_montserrat_26 : &lv_font_montserrat_20;
    label(formParent, name, x, y, muted(), font);
    auto* object = lv_textarea_create(formParent);
    fields[id] = object;
    boxStyle(object, surface());
    textStyle(object, fg(), font);
    lv_obj_set_style_pad_left(object, 12, 0);
    lv_obj_set_style_pad_top(object, large ? 8 : 7, 0);
    lv_obj_set_pos(object, x, y + (large ? 31 : 22));
    lv_obj_set_size(object, width, 40);
    lv_textarea_set_one_line(object, true);
    if (large) lv_obj_set_height(object, 46);
    lv_textarea_set_max_length(object, limit);
    lv_textarea_set_password_mode(object, secret);
    lv_textarea_set_text(object, initialText);
    if (numeric) lv_textarea_set_accepted_chars(object, "0123456789");
    lv_obj_add_event_cb(object, edit, LV_EVENT_CLICKED,
                        numeric ? reinterpret_cast<void*>(1) : nullptr);
}
const char* value(Field id) { return lv_textarea_get_text(fields[id]); }

void settings(unsigned index);
void loadDraft(lv_event_t* event) {
    const unsigned index = lv_dropdown_get_selected(lv_event_get_target_obj(event));
    settings(index);
}
void save(lv_event_t*) {
    uint32_t port, group;
    std::vector<uint32_t> monitored;
    if (!parseNumber(value(Port), 65535, port) || !port ||
        !parseNumber(value(Group), UINT32_MAX, group) || !group ||
        !parseMonitors(value(Monitor), monitored)) {
        message("Port, Talkgroup oder Monitoringliste ungueltig.");
        return;
    }
    draft.ssid = value(Ssid);
    draft.password = value(Password);
    draft.host = value(Host);
    draft.call = value(Call);
    draft.call.toUpperCase();
    draft.key = value(Key);
    draft.monitors = value(Monitor);
    draft.sysop = value(Sysop);
    draft.description = value(Description);
    draft.port = port;
    draft.tg = group;
    draft.remote = false;
    draft.dark = lv_dropdown_get_selected(theme) == 0;
    if (draft.ssid.length() > 32 || draft.password.length() > 64 || draft.host.length() > 253 ||
        draft.call.length() > 32 || draft.key.length() > 128 || draft.monitors.length() > 352 ||
        draft.sysop.length() > MaxSysopBytes || draft.description.length() > MaxDescriptionBytes) {
        message("Ein Feld ist in UTF-8 zu lang.");
        return;
    }
    if (!draft.ssid.length() || !draft.host.length() ||
        (!draft.remote && (!draft.call.length() || !draft.key.length()))) {
        message("WLAN und Server eintragen. Reflector V2 verlangt Rufzeichen und AUTH_KEY.");
        return;
    }
    const ScreensaverSettings nextSaver{
        static_cast<ScreensaverMode>(lv_dropdown_get_selected(saverMode)),
        static_cast<uint8_t>(lv_dropdown_get_selected(saverDelay))};
    if (!saveScreensaverSettings(nextSaver)) {
        message("Bildschirmschoner konnte nicht gespeichert werden.");
        return;
    }
    saverSettings = nextSaver;
    if (draftPttToggle != pttToggle) {
        if (!savePttToggle(draftPttToggle)) {
            message("PTT-Modus konnte nicht gespeichert werden.");
            return;
        }
        pttToggle = draftPttToggle;
    }
    app::apply(lv_dropdown_get_selected(profiles), draft);
}
lv_obj_t* dropdown(const char* options, unsigned selected, int x, int y, int width) {
    auto* object = lv_dropdown_create(formParent);
    lv_dropdown_set_options(object, options);
    lv_dropdown_set_selected(object, selected);
    lv_obj_set_pos(object, x, y);
    lv_obj_set_size(object, width, 44);
    return object;
}
void refreshWifiAddress() {
    const auto address = app::wifiAddress();
    const char* value = address.length() ? address.c_str() : "Nicht verbunden";
    if (std::strcmp(lv_label_get_text(wifiStatus), value) != 0)
        lv_label_set_text(wifiStatus, value);
    const char* status = address.length() ? "Verbunden" : "Getrennt";
    if (std::strcmp(lv_label_get_text(wifiConnection), status) != 0)
        lv_label_set_text(wifiConnection, status);
    lastWifiUpdate = lv_tick_get();
}

void closeWifiDialog() {
    lv_obj_delete(wifiDialog);
    wifiDialog = nullptr;
    scanNetworks.clear();
}

void applyWifiSelection(const char* password) {
    lv_textarea_set_text(fields[Ssid], selectedSsid.c_str());
    lv_textarea_set_text(fields[Password], password);
    closeWifiDialog();
    message("WLAN uebernommen. Zum Sichern Speichern tippen.");
}

void confirmWifiPassword() {
    const char* password = lv_textarea_get_text(wifiPasswordInput);
    if (!*password || std::strlen(password) > 64) {
        lv_obj_set_style_border_color(wifiPasswordInput, lv_color_hex(Red), 0);
        lv_obj_set_style_border_width(wifiPasswordInput, 2, 0);
        return;
    }
    applyWifiSelection(password);
}

void selectWifiNetwork(unsigned index) {
    const auto& network = scanNetworks[index];
    selectedSsid = network.ssid;
    if (network.open) {
        applyWifiSelection("");
        return;
    }
    lv_obj_clean(wifiDialog);
    lv_obj_set_style_bg_opa(wifiDialog, LV_OPA_70, 0);
    auto* panel = lv_obj_create(wifiDialog);
    boxStyle(panel, surface());
    lv_obj_set_size(panel, 760, 285);
    lv_obj_set_pos(panel, 260, 88);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    label(panel, "WLAN-Passwort", 27, 26, fg(), &lv_font_montserrat_26);
    auto* ssid = label(panel, selectedSsid.c_str(), 27, 75, muted());
    lv_obj_set_width(ssid, 706);
    lv_label_set_long_mode(ssid, LV_LABEL_LONG_DOT);
    wifiPasswordInput = lv_textarea_create(panel);
    lv_obj_set_pos(wifiPasswordInput, 27, 112);
    lv_obj_set_size(wifiPasswordInput, 706, 54);
    lv_textarea_set_one_line(wifiPasswordInput, true);
    lv_textarea_set_password_mode(wifiPasswordInput, true);
    lv_textarea_set_max_length(wifiPasswordInput, 64);
    if (selectedSsid == value(Ssid))
        lv_textarea_set_text(wifiPasswordInput, value(Password));
    formParent = panel;
    button("Abbrechen", 319, 199, 186, 53, [](lv_event_t*) { closeWifiDialog(); });
    button("OK", 526, 199, 207, 53, [](lv_event_t*) { confirmWifiPassword(); });
    formParent = root;
    auto* inputKeyboard = lv_keyboard_create(wifiDialog);
    lv_obj_set_size(inputKeyboard, 1280, 300);
    lv_obj_align(inputKeyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_keyboard_set_textarea(inputKeyboard, wifiPasswordInput);
    lv_obj_add_event_cb(inputKeyboard, [](lv_event_t* event) {
        const auto code = lv_event_get_code(event);
        if (code == LV_EVENT_READY) confirmWifiPassword();
        if (code == LV_EVENT_CANCEL) closeWifiDialog();
    }, LV_EVENT_ALL, nullptr);
}

void openWifiScan(lv_event_t*) {
    if (!scanPending && !app::startWifiScan()) {
        message("WLAN-Suche konnte nicht gestartet werden. Erneut versuchen.");
        return;
    }
    scanPending = true;
    if (keyboard) {
        lv_keyboard_set_textarea(keyboard, nullptr);
        lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
    }
    wifiDialog = lv_obj_create(root);
    boxStyle(wifiDialog, 0x101923);
    lv_obj_set_style_radius(wifiDialog, 0, 0);
    lv_obj_set_style_bg_opa(wifiDialog, LV_OPA_TRANSP, 0);
    lv_obj_set_size(wifiDialog, 1280, 720);
    lv_obj_remove_flag(wifiDialog, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(wifiDialog, LV_OBJ_FLAG_CLICKABLE);
    auto* panel = lv_obj_create(wifiDialog);
    boxStyle(panel, surface());
    lv_obj_set_pos(panel, 652, 220);
    lv_obj_set_size(panel, 600, 402);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    wifiScanStatus = label(panel, "WLAN wird gesucht ...", 20, 18, fg(), &lv_font_montserrat_26);
    wifiScanList = lv_obj_create(panel);
    lv_obj_remove_style_all(wifiScanList);
    lv_obj_set_pos(wifiScanList, 20, 60);
    lv_obj_set_size(wifiScanList, 560, 260);
    lv_obj_set_scroll_dir(wifiScanList, LV_DIR_VER);
    formParent = panel;
    button("Abbrechen", 20, 338, 180, 48, [](lv_event_t*) { closeWifiDialog(); });
    formParent = root;
}

void refreshWifiScan() {
    if (!scanPending) return;
    const auto result = app::pollWifiScan(scanNetworks);
    if (result == app::WifiScanState::Running) return;
    scanPending = false;
    if (!wifiDialog) {
        scanNetworks.clear();
        return;
    }
    if (result == app::WifiScanState::Failed || scanNetworks.empty()) {
        lv_label_set_text(wifiScanStatus, result == app::WifiScanState::Failed
            ? "WLAN-Suche fehlgeschlagen" : "Keine Netzwerke gefunden");
        return;
    }
    lv_label_set_text(wifiScanStatus, "Verfuegbare Netzwerke");
    std::stable_sort(scanNetworks.begin(), scanNetworks.end(), [](const auto& a, const auto& b) {
        return a.signal > b.signal;
    });
    formParent = wifiScanList;
    for (unsigned i = 0, row = 0; i < scanNetworks.size() && row < 32; ++i) {
        const auto& network = scanNetworks[i];
        const auto duplicate = std::find_if(scanNetworks.begin(), scanNetworks.begin() + i,
            [&](const auto& previous) {
                return previous.ssid == network.ssid && previous.open == network.open;
            });
        if (duplicate != scanNetworks.begin() + i) continue;
        std::string displaySsid(network.ssid.c_str());
        std::replace_if(displaySsid.begin(), displaySsid.end(),
            [](unsigned char ch) { return ch < 32 || ch == 127; }, ' ');
        const auto caption = displaySsid + "\n" + network.security + "   " +
            std::to_string(network.signal) + " dBm";
        auto* item = button(caption.c_str(), 0, row++ * 71, 548, 64, [](lv_event_t* event) {
            selectWifiNetwork(reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
        }, reinterpret_cast<void*>(static_cast<uintptr_t>(i)), paletteDark ? 0x24374B : Accent);
        auto* itemLabel = lv_obj_get_child(item, 0);
        lv_obj_align(itemLabel, LV_ALIGN_LEFT_MID, 16, 0);
        lv_obj_set_width(itemLabel, 516);
        lv_label_set_long_mode(itemLabel, LV_LABEL_LONG_DOT);
    }
    formParent = root;
}

void selectSettingsTab(unsigned selected) {
    if (keyboard) {
        lv_keyboard_set_textarea(keyboard, nullptr);
        lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
    }
    for (unsigned i = 0; i < SettingsTabCount; ++i) {
        lv_obj_set_flag(settingsPages[i], LV_OBJ_FLAG_HIDDEN, i != selected);
        lv_obj_set_style_bg_color(settingsTabs[i], lv_color_hex(i == selected ? Accent : header()), 0);
    }
}

void settingsPanel(int x, const char* title) {
    auto* panel = lv_obj_create(formParent);
    boxStyle(panel, surface());
    lv_obj_set_pos(panel, x, 162);
    lv_obj_set_size(panel, 600, 460);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_CLICKABLE);
    label(formParent, title, x + 20, 180, fg(), &lv_font_montserrat_26);
}


void showActivationCode(lv_event_t*) {
    std::string call = value(Call);
    const auto start = call.find_first_not_of(" \t\r\n\v\f");
    const auto end = call.find_last_not_of(" \t\r\n\v\f");
    call = start == std::string::npos ? "" : call.substr(start, end - start + 1);
    for (char& c : call) {
        if (c >= 'a' && c <= 'z') c += 'A' - 'a';
    }
    if (call.size() >= 3 && call.compare(call.size() - 3, 3, "-T5") == 0)
        call.resize(call.size() - 3);
    if (call.size() < 3 || call.size() > 17 || call.compare(0, 2, "OE") != 0 ||
        call.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/", 2) != std::string::npos) {
        message("Bitte ein gueltiges OE-Rufzeichen eintragen.");
        return;
    }

    const std::string input = "SAULink-Tab5:" + call + "-T5";
    const auto* bytes = reinterpret_cast<const unsigned char*>(input.data());
    unsigned char digest[32];
#ifdef SAULINK_DESKTOP
    const bool hashed = SHA256(bytes, input.size(), digest) != nullptr;
#else
    const bool hashed = mbedtls_sha256(bytes, input.size(), digest, 0) == 0;
#endif
    if (!hashed) {
        message("Aktivierungscode konnte nicht erstellt werden.");
        return;
    }
    constexpr char hex[] = "0123456789ABCDEF";
    message("");
    const char code[] = {hex[digest[0] >> 4], hex[digest[0] & 15],
                         hex[digest[1] >> 4], hex[digest[1] & 15], '\0'};
    if (keyboard) {
        lv_keyboard_set_textarea(keyboard, nullptr);
        lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
    }

    auto* overlay = lv_obj_create(root);
    boxStyle(overlay, 0x000000);
    lv_obj_set_style_radius(overlay, 0, 0);
    lv_obj_set_style_bg_opa(overlay, LV_OPA_60, 0);
    lv_obj_set_size(overlay, 1280, 720);
    lv_obj_remove_flag(overlay, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(overlay, LV_OBJ_FLAG_CLICKABLE);

    auto* dialog = lv_obj_create(overlay);
    boxStyle(dialog, surface());
    lv_obj_set_size(dialog, 780, 340);
    lv_obj_center(dialog);
    lv_obj_remove_flag(dialog, LV_OBJ_FLAG_SCROLLABLE);
    auto* title = label(dialog, "Aktivierungscode", 0, 0, fg(), &lv_font_montserrat_26);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 26);
    auto* callsign = label(dialog, call.c_str(), 0, 0, fg(), &lv_font_montserrat_26);
    lv_obj_align(callsign, LV_ALIGN_TOP_MID, 0, 69);
    auto* codeLabel = label(dialog, code, 0, 0, highlight(), &lv_font_montserrat_36);
    lv_obj_align(codeLabel, LV_ALIGN_TOP_MID, 0, 108);
    auto* instructions = label(dialog,
        "Auf der Reflektor-Website unter \"New User Request\"\n"
        "\"T5 - SAULink Tab5\" auswaehlen.\n"
        "Rufzeichen und vierstelligen Code eingeben.", 0, 0, fg());
    lv_obj_set_style_text_align(instructions, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(instructions, LV_ALIGN_TOP_MID, 0, 173);

    formParent = dialog;
    button("Schliessen", 290, 268, 200, 48, [](lv_event_t* event) {
        lv_obj_delete(static_cast<lv_obj_t*>(lv_event_get_user_data(event)));
    }, overlay);
    formParent = root;
}

void settings(unsigned index) {
    settingsProfile = index;
    settingsTaps = 0;
    draft = loadProfile(index);
    draftPttToggle = pttToggle;
    reset(Settings, "Einstellungen");
    constexpr int left = 48, right = 672, width = 560;
    constexpr int reflectorWidth = 272, reflectorRight = left + reflectorWidth + 16;
    constexpr auto* font = &lv_font_montserrat_26;
    button("Zurueck", 1056, 16, 196, 46, back);
    constexpr const char* names[SettingsTabCount] = {"Profile", "Tab5"};
    for (unsigned i = 0; i < SettingsTabCount; ++i) {
        settingsTabs[i] = button(names[i], 28 + i * 198, 97, 186, 46, [](lv_event_t* event) {
            for (unsigned tab = 0; tab < SettingsTabCount; ++tab) {
                if (settingsTabs[tab] == lv_event_get_target_obj(event)) {
                    selectSettingsTab(tab);
                    return;
                }
            }
        });
        settingsPages[i] = lv_obj_create(root);
        lv_obj_remove_style_all(settingsPages[i]);
        lv_obj_set_size(settingsPages[i], 1280, 623);
        lv_obj_remove_flag(settingsPages[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_remove_flag(settingsPages[i], LV_OBJ_FLAG_CLICKABLE);
    }

    formParent = settingsPages[0];
    settingsPanel(28, "Reflector V2");
    settingsPanel(652, "WLAN");
    button("WLAN suchen", 1030, 173, 202, 46, openWifiScan);
    label(formParent, "Profil", left, 225, muted());
    profiles = dropdown("Profil 1\nProfil 2\nProfil 3\nProfil 4", index, left, 252, reflectorWidth);
    button("Aktivierungscode", reflectorRight, 252, reflectorWidth, 46, showActivationCode);
    lv_obj_add_event_cb(profiles, loadDraft, LV_EVENT_VALUE_CHANGED, nullptr);
    field(Host, "Serveradresse", draft.host.c_str(), left, 303, 253, false, false, reflectorWidth);
    field(Port, "TCP-Port", String(draft.port).c_str(), reflectorRight, 303, 5, false, true, reflectorWidth);
    field(Call, "Rufzeichen", draft.call.c_str(), left, 381, 32, false, false, reflectorWidth);
    field(Key, "AUTH_KEY", draft.key.c_str(), reflectorRight, 381, 128, true, false, reflectorWidth);
    field(Group, "Talkgroup", String(draft.tg).c_str(), left, 459, 10, false, true, reflectorWidth);
    field(Monitor, "Monitoring", draft.monitors.c_str(), reflectorRight, 459, 352, false, false, reflectorWidth);
    field(Sysop, "Sysop", draft.sysop.c_str(), left, 537, MaxSysopBytes, false, false, reflectorWidth);
    field(Description, "Beschreibung", draft.description.c_str(), reflectorRight, 537,
          MaxDescriptionBytes, false, false, reflectorWidth);

    field(Ssid, "SSID", draft.ssid.c_str(), right, 225, 32, false, false, width);
    field(Password, "WLAN-Passwort", draft.password.c_str(), right, 303, 64, true, false, width);
    wifiConnection = label(formParent, "", right, 406, fg(), font);
    label(formParent, "Lokale IP-Adresse", right, 453, muted());
    wifiStatus = label(formParent, "", right, 485, fg(), font);
    refreshWifiAddress();
    for (auto* entry : {fields[Host], fields[Port], fields[Call], fields[Key],
                        fields[Group], fields[Monitor], fields[Ssid], fields[Password], fields[Sysop], fields[Description]}) {
        lv_obj_set_style_bg_color(entry, lv_color_hex(paletteDark ? 0x24374B : 0xEAF1F8), 0);
    }

    formParent = settingsPages[1];
    settingsPanel(28, "Bedienung und Anzeige");
    settingsPanel(652, "Bildschirmschoner");
    label(formParent, "PTT-Taste", left, 237, muted());
    for (unsigned i = 0; i < 2; ++i) {
        pttModes[i] = button(i ? "PTT umschalten" : "PTT halten", left + i * 280, 264, 278, 49,
            [](lv_event_t* event) {
                draftPttToggle = lv_event_get_target_obj(event) == pttModes[1];
                for (unsigned j = 0; j < 2; ++j)
                    lv_obj_set_style_bg_color(pttModes[j], lv_color_hex(j == draftPttToggle ? Accent : 0x4E626A), 0);
            }, nullptr, i == draftPttToggle ? Accent : 0x4E626A);
    }
    label(formParent, "Darstellung", left, 337, muted());
    theme = dropdown("Dark\nLight", !draft.dark, left, 368, 268);
    label(formParent, "Display-Drehung", 340, 337, muted());
    auto* rotation = dropdown("0°\n180°", app::screenFlipped, 340, 368, 268);
    lv_obj_add_event_cb(rotation, [](lv_event_t* event) {
        auto* control = lv_event_get_target_obj(event);
        if (app::setScreenRotation(lv_dropdown_get_selected(control) == 1)) return;
        lv_dropdown_set_selected(control, app::screenFlipped);
        message("Drehung konnte nicht gespeichert werden.");
    }, LV_EVENT_VALUE_CHANGED, nullptr);
    label(formParent, "Modus", right, 237, muted());
    saverMode = dropdown("AUS\nEIN mit Logo/UHR\nEIN mit UHR",
                         static_cast<unsigned>(saverSettings.mode), right, 268, width);
    label(formParent, "Wartezeit", right, 337, muted());
    saverDelay = dropdown("1 Minute\n2 Minuten\n5 Minuten\n10 Minuten",
                          saverSettings.delayIndex, right, 368, width);
    for (auto* control : {profiles, theme, rotation, saverMode, saverDelay}) {
        textStyle(control, fg());
        auto* list = lv_dropdown_get_list(control);
        textStyle(list, fg());
        lv_obj_set_style_text_color(list, lv_color_hex(fg()), LV_PART_SELECTED);
    }
    auto* brightnessCaption = label(formParent, "", left, 450, muted(), font);
    lv_label_set_text_fmt(brightnessCaption, "Helligkeit %u%%", unsigned(app::displayBrightness));
    auto* brightness = lv_slider_create(formParent);
    lv_obj_set_pos(brightness, left + 10, 490);
    lv_obj_set_size(brightness, width - 20, 14);
    lv_obj_set_ext_click_area(brightness, 14);
    lv_slider_set_range(brightness, app::MinDisplayBrightness, 100);
    lv_slider_set_value(brightness, app::displayBrightness, LV_ANIM_OFF);
    lv_obj_add_event_cb(brightness, [](lv_event_t* event) {
        const auto code = lv_event_get_code(event);
        if (code != LV_EVENT_VALUE_CHANGED && code != LV_EVENT_RELEASED &&
            code != LV_EVENT_PRESS_LOST) return;
        auto* control = lv_event_get_target_obj(event);
        auto* caption = static_cast<lv_obj_t*>(lv_event_get_user_data(event));
        auto value = static_cast<uint8_t>(lv_slider_get_value(control));
        if (!app::setDisplayBrightness(value, code != LV_EVENT_VALUE_CHANGED)) {
            value = app::displayBrightness;
            lv_slider_set_value(control, value, LV_ANIM_OFF);
            message("Helligkeit konnte nicht gespeichert werden.");
        }
        lv_label_set_text_fmt(caption, "Helligkeit %u%%", unsigned(value));
    }, LV_EVENT_ALL, brightnessCaption);
    formParent = root;
    auto* saveButton = button("Speichern", 1030, 647, 222, 49, save);
    textStyle(lv_obj_get_child(saveButton, 0), InkWhite, font);
    selectSettingsTab(0);
}
void openAudioMenu(lv_event_t*) {
    if (++settingsTaps < 5) return;
    previousTuning = app::audioTuning;
    previousVolume = app::profile.volume;
    previousGain = app::profile.gain;
    audioMenu();
}

struct AudioSlider {
    const char* name;
    const char* unit;
    uint8_t* value;
    int max;
    lv_obj_t* caption;
};

void audioSliderCaption(AudioSlider& setting) {
        constexpr const char* db[] = {
            "0", "3", "6", "9", "12", "15", "18", "21", "24", "27", "30",
            "33", "34.5", "36", "37.5",
        };
        if (setting.value == &app::audioTuning.codecGain) {
            lv_label_set_text_fmt(setting.caption, "%s  %s dB", setting.name, db[*setting.value]);
        } else {
            const unsigned value = setting.max == 255 ? (*setting.value * 100u + 127) / 255 : *setting.value;
            lv_label_set_text_fmt(setting.caption, "%s  %u%s", setting.name, value, setting.unit);
        }
}

void audioMenu() {
    reset(AudioMenu, "Entwicklermodus / Audio");
    static AudioSlider controls[] = {
        {"ES7210 Mic-Gain", "", &app::audioTuning.codecGain, 14, nullptr},
        {"Mic IN", "%", &app::profile.gain, 100, nullptr},
        {"Mic Boost", " dB", &app::audioTuning.micBoost, 12, nullptr},
        {"Audio OUT", "%", &app::profile.volume, 255, nullptr},
        {"RX Boost", " dB", &app::audioTuning.rxBoost, 12, nullptr},
    };
    for (unsigned i = 0; i < std::size(controls); ++i) {
        auto& control = controls[i];
        const int x = i < 3 ? 120 : 670;
        const int y = 172 + (i < 3 ? i : i - 3) * 112;
        control.caption = label(root, "", x, y, fg(), &lv_font_montserrat_26);
        audioSliderCaption(control);
        auto* slider = lv_slider_create(root);
        lv_obj_set_pos(slider, x + 12, y + 49);
        lv_obj_set_size(slider, 470, 14);
        lv_obj_set_ext_click_area(slider, 12);
        lv_slider_set_range(slider, 0, control.max);
        lv_slider_set_value(slider, *control.value, LV_ANIM_OFF);
        lv_obj_add_event_cb(slider, [](lv_event_t* event) {
            auto& target = *static_cast<AudioSlider*>(lv_event_get_user_data(event));
            *target.value = lv_slider_get_value(lv_event_get_target_obj(event));
            audioSliderCaption(target);
            app::applyAudioTuning();
        }, LV_EVENT_VALUE_CHANGED, &control);
    }
    label(root, "Mic-Gain greift beim naechsten Senden.", 120, 497, muted());
    peakLabel = label(root, "", 670, 397, fg());
    app::takeAudioPeaks();
    lastPeakUpdate = 0;
    button("Zurueck", 970, 104, 190, 50, [](lv_event_t*) {
        app::audioTuning = previousTuning;
        app::profile.volume = previousVolume;
        app::profile.gain = previousGain;
        app::applyAudioTuning();
        settings(settingsProfile);
    });
    button("Standardwerte", 120, 571, 255, 54, [](lv_event_t*) {
        app::audioTuning = AudioTuning{};
        app::profile.volume = Profile{}.volume;
        app::profile.gain = Profile{}.gain;
        app::applyAudioTuning();
        audioMenu();
    });
    button("Speichern", 905, 571, 255, 54, [](lv_event_t*) {
        if (!app::saveAudioTuning()) { message("Audio-Werte konnten nicht gespeichert werden."); return; }
        previousTuning = app::audioTuning;
        previousVolume = app::profile.volume;
        previousGain = app::profile.gain;
        message("Audio-Werte gespeichert.");
    });
}

void settingsEvent(lv_event_t*) { settings(app::active); }

void dtmfEvent(lv_event_t*) {
    reset(Dtmf, app::profile.remote ? "DTMF / RemoteTrx" : "DTMF / SVXReflector V2");
    button("Zurueck", 1070, 94, 174, 50, back);
    constexpr int left = 154;
    constexpr int keyWidth = 195;
    constexpr int keyGap = 16;
    constexpr int width = 4 * keyWidth + 3 * keyGap;
    const auto setAvailability = [](lv_obj_t* object) {
        if (app::profile.remote) return;
        lv_obj_add_state(object, LV_STATE_DISABLED);
        lv_obj_set_style_opa(object, LV_OPA_40, LV_STATE_DISABLED);
    };
    label(root, "DTMF-Befehl", left, 99, muted());
    dtmfInput = lv_textarea_create(root);
    lv_obj_set_pos(dtmfInput, left, 130);
    lv_obj_set_size(dtmfInput, width, 55);
    boxStyle(dtmfInput, surface());
    lv_obj_set_style_pad_all(dtmfInput, 12, 0);
    textStyle(dtmfInput, fg());
    lv_textarea_set_one_line(dtmfInput, true);
    lv_textarea_set_max_length(dtmfInput, MaxDtmfDigits);
    lv_textarea_set_accepted_chars(dtmfInput, DtmfKeys);
    lv_textarea_set_placeholder_text(dtmfInput, "z. B. 1#");
    setAvailability(dtmfInput);
    for (unsigned i = 0; i < sizeof(DtmfKeys) - 1; ++i) {
        const char name[] = {DtmfKeys[i], 0};
        setAvailability(button(name, left + (i % 4) * (keyWidth + keyGap), 207 + (i / 4) * 88, keyWidth, 74,
            [](lv_event_t* event) {
                lv_textarea_set_cursor_pos(dtmfInput, LV_TEXTAREA_CURSOR_LAST);
                lv_textarea_add_char(dtmfInput, reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
            }, reinterpret_cast<void*>(static_cast<uintptr_t>(DtmfKeys[i]))));
    }
    setAvailability(button("Letztes Zeichen", left, 575, keyWidth, 55, [](lv_event_t*) {
        lv_textarea_set_cursor_pos(dtmfInput, LV_TEXTAREA_CURSOR_LAST);
        lv_textarea_delete_char(dtmfInput);
    }));
    setAvailability(button("Leeren", left + keyWidth + keyGap, 575, keyWidth, 55,
        [](lv_event_t*) { lv_textarea_set_text(dtmfInput, ""); }));
    setAvailability(button("Senden", left + 2 * (keyWidth + keyGap), 575, 2 * keyWidth + keyGap, 55,
        [](lv_event_t*) { app::sendDtmf(lv_textarea_get_text(dtmfInput)); }));
    label(root, app::profile.remote ? "DTMF-Befehl an die RemoteTrx-Gegenstelle"
                                   : "DTMF ist bei direkter SVXReflector-V2-Verbindung deaktiviert.",
          left, 650, muted());
}
void otaEvent(lv_event_t*) {
    reset(Update, "Firmware-Update");
    label(root, (std::string("Aktuelle Version ") + FirmwareVersion).c_str(), 30, 132, fg());
    button("Zurueck", 1050, 120, 194, 50, back);
    field(Https, "HTTPS-URL der App-BIN", "", 30, 199, 400, false, false, 1200);
    field(Sha, "SHA-256 (bei SAULink-GitHub-URL optional)", "", 30, 292, 64, false, false, 1200);
    button("Manuell installieren", 30, 403, 290, 60,
        [](lv_event_t*) { app::startOta(value(Https), value(Sha)); });
    button("GitHub-Versionen", 340, 403, 390, 60,
        [](lv_event_t*) { app::loadGithubVersions(); });
}
void showReleaseConfirmation(lv_event_t*) {
    const auto selection = lv_dropdown_get_selected(releaseSelector);
    if (selection >= githubVersions.size()) return;
    confirmedVersion = githubVersions[selection];
    std::array<unsigned, 3> current{}, selected{};
    if (!ota::parseVersion(FirmwareVersion, current) ||
        !ota::parseVersion(confirmedVersion.c_str(), selected)) return;
    if (selected == current) { message("Diese Version ist bereits installiert."); return; }

    const bool downgrade = selected < current;
    reset(Update, downgrade ? "Ruecksprung bestaetigen" : "Firmware-Update bestaetigen");
    const String versions = String("Installiert: ") + FirmwareVersion + "   Ziel: " + confirmedVersion;
    label(root, versions.c_str(), 30, 145, fg(), &lv_font_montserrat_26);
    if (downgrade)
        label(root, "Die ausgewaehlte Version ist aelter als die installierte Firmware.", 30, 222, muted());
    button("Abbrechen", 30, 301, 235, 60, [](lv_event_t*) { showReleaseList(githubVersions); });
    button(downgrade ? "Ruecksprung starten" : "Update starten", 285, 301, 330, 60,
        [](lv_event_t*) { app::startGithubOta(confirmedVersion); });
}
void pttEvent(lv_event_t* event) {
    const auto code = lv_event_get_code(event);
    if (pttToggle) {
        if (code == LV_EVENT_SHORT_CLICKED && (pttAvailable || touchPtt)) touchPtt = !touchPtt;
        return;
    }
    if (code == LV_EVENT_PRESSED) touchPtt = true;
    else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) touchPtt = false;
}
lv_obj_t* card(const char* name, int x, int y, int w, int h) {
    auto* panel = lv_obj_create(root);
    boxStyle(panel, surface());
    lv_obj_set_pos(panel, x, y);
    lv_obj_set_size(panel, w, h);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(panel, 10, 0);
    lv_obj_set_style_clip_corner(panel, true, 0);
    auto* heading = lv_obj_create(panel);
    boxStyle(heading, 0x233853);
    lv_obj_set_style_radius(heading, 0, 0);
    lv_obj_set_size(heading, w, 37);
    lv_obj_remove_flag(heading, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(heading, LV_OBJ_FLAG_CLICKABLE);
    label(heading, name, 17, 10, InkWhite, &lv_font_montserrat_20);
    return panel;
}
lv_obj_t* scrollingList(lv_obj_t* parent, int width) {
    auto* table = lv_table_create(parent);
    lv_obj_set_pos(table, 0, 38);
    lv_obj_set_size(table, width, 237);
    lv_obj_set_scroll_dir(table, LV_DIR_VER);
    boxStyle(table, surface());
    lv_obj_set_style_radius(table, 0, 0);
    lv_obj_set_style_bg_color(table, lv_color_hex(surface()), LV_PART_ITEMS);
    lv_obj_set_style_border_color(table, lv_color_hex(line()), LV_PART_ITEMS);
    lv_obj_set_style_border_width(table, 1, LV_PART_ITEMS);
    lv_obj_set_style_border_side(table, LV_BORDER_SIDE_BOTTOM, LV_PART_ITEMS);
    lv_obj_set_style_text_color(table, lv_color_hex(highlight()), LV_PART_ITEMS);
    lv_obj_set_style_text_font(table, &lv_font_montserrat_20, LV_PART_ITEMS);
    lv_obj_set_style_pad_hor(table, 17, LV_PART_ITEMS);
    lv_obj_set_style_pad_ver(table, 11, LV_PART_ITEMS);
    lv_table_set_column_count(table, 1);
    lv_table_set_column_width(table, 0, width);
    return table;
}
const std::string& rowText(const std::string& value) { return value; }

std::string rowText(const HeardEntry& entry) {
    const auto duration = entry.durationMs
        ? (*entry.durationMs < 1000 ? "<1s" : std::to_string(*entry.durationMs / 1000) + "s")
        : entry.active ? "live" : "--";
    return entry.time + "   " + entry.call + " / TG" + std::to_string(entry.group) + " / " + duration;
}

void updateRows(lv_obj_t* table, const auto& entries, bool remote) {
    if (remote || entries.empty()) {
        lv_table_set_row_count(table, 1);
        lv_table_set_cell_value(table, 0, 0, remote ? "Nur Reflector V2" : "-");
        return;
    }
    lv_table_set_row_count(table, entries.size());
    unsigned row = 0;
    for (const auto& entry : entries) {
        lv_table_set_cell_value(table, row, 0, rowText(entry).c_str());
        lv_table_set_cell_ctrl(table, row++, 0, LV_TABLE_CELL_CTRL_TEXT_CROP);
    }
}
struct LevelControl {
    const char* title;
    bool volume;
    lv_obj_t* caption = nullptr;
};

LevelControl outputLevel{"Audio OUT", true};
LevelControl inputLevel{"Mic IN", false};

void levelLabel(LevelControl& setting, unsigned value) {
    const auto percent = setting.volume ? (value * 100 + 127) / 255 : value;
    lv_label_set_text_fmt(setting.caption, "%s %u%%", setting.title, percent);
}

void slider(LevelControl& setting, int x, int position) {
    setting.caption = label(root, setting.title, x, 606 + DashboardOffset, muted(), &lv_font_montserrat_20);
    levelLabel(setting, position);
    auto* control = lv_slider_create(root);
    lv_obj_set_pos(control, x + 6, 644 + DashboardOffset);
    lv_obj_set_size(control, 210, 12);
    lv_slider_set_range(control, 0, setting.volume ? 255 : 100);
    lv_slider_set_value(control, position, LV_ANIM_OFF);
    lv_obj_add_event_cb(control, [](lv_event_t* event) {
        const auto code = lv_event_get_code(event);
        if (code != LV_EVENT_VALUE_CHANGED && code != LV_EVENT_RELEASED &&
            code != LV_EVENT_PRESS_LOST) return;
        auto& setting = *static_cast<LevelControl*>(lv_event_get_user_data(event));
        const auto level = lv_slider_get_value(lv_event_get_target_obj(event));
        levelLabel(setting, level);
        app::level(setting.volume, level, code != LV_EVENT_VALUE_CHANGED);
    }, LV_EVENT_ALL, &setting);
}
}

bool begin() {
#ifdef SAULINK_DESKTOP
    lv_init();
    auto* display = lv_sdl_window_create(1280, 720);
    if (!display) return false;
    lv_sdl_window_set_title(display, (std::string("SAULink Tab5 ") + FirmwareVersion + " | WSL-UI-Test").c_str());
    lv_indev_set_display(lv_sdl_mouse_create(), display);
#else
    if (M5.Display.width() != 1280) M5.Display.setRotation(1);
    if (M5.Display.width() != 1280 || M5.Display.height() != 720) M5.Display.setRotation(3);
    if (M5.Display.width() != 1280 || M5.Display.height() != 720) return false;
    baseRotation = M5.Display.getRotation() ^ 2;
    lv_init();
    // Use internal RAM so pixel transfers into the panel's PSRAM framebuffer
    // do not also read their source from PSRAM.
    constexpr size_t bytes = 1280 * 8 * sizeof(uint16_t);
    auto* buffer = heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!buffer) return false;
    lv_tick_set_cb(millis);
    auto* display = lv_display_create(1280, 720);
    if (!display) return false;
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, buffer, nullptr, bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, displayFlush);
    auto* input = lv_indev_create();
    lv_indev_set_type(input, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(input, inputRead);
#endif
    root = lv_screen_active();
    saverSettings = loadScreensaverSettings();
    pttToggle = loadPttToggle();
    return true;
}

void rotateScreen(bool flipped) {
#ifdef SAULINK_DESKTOP
    (void)flipped;
#else
    M5.Display.setRotation(baseRotation ^ (flipped ? 2 : 0));
    lv_obj_invalidate(root);
#endif
}

namespace {
void refreshSpeakerIcon(lv_obj_t* icon) {
    const bool mute = app::speakerMuted;
    const char* symbol = mute ? LV_SYMBOL_MUTE LV_SYMBOL_CLOSE : LV_SYMBOL_VOLUME_MAX;
    if (std::strcmp(lv_label_get_text(icon), symbol) != 0) {
        lv_label_set_text(icon, symbol);
        lv_obj_set_style_text_color(icon, lv_color_hex(mute ? 0x67BDFF : InkWhite), 0);
    }
}
}

void home(const Profile& profile) {
    paletteDark = profile.dark;
    auto* display = lv_display_get_default();
    lv_display_set_theme(display, lv_theme_default_init(display, lv_color_hex(Accent),
                         lv_color_hex(Red), paletteDark, &lv_font_montserrat_20));
    reset(Home, profile.remote ? "RemoteTrx" : "SVXReflector V2");
    shownRevision = UINT32_MAX;
    displayedTx = true;
    displayedUsable = true;
    pttAvailable = false;
    lv_obj_update_layout(root);
    const int groupWidth = 151 + 119 + 195 + 2 * 18;
    const int buttonsX = (lv_obj_get_x(headerSubtitle) + lv_obj_get_width(headerSubtitle) + 1141 - groupWidth) / 2;
    button("DTMF", buttonsX, 20, 151, 49, dtmfEvent);
    button("OTA", buttonsX + 169, 20, 119, 49, otaEvent);
    button("Einstellungen", buttonsX + 306, 20, 195, 49, settingsEvent);
    batteryStatus = label(root, "", 1141, 30, fg(), &lv_font_montserrat_26);
    lv_obj_set_width(batteryStatus, 107);
    lv_obj_set_style_text_align(batteryStatus, LV_TEXT_ALIGN_RIGHT, 0);
    linkStatus = label(root, "", 31, 89 + DashboardOffset, muted());
    lv_obj_set_width(linkStatus, 1200);
    lv_label_set_long_mode(linkStatus, LV_LABEL_LONG_DOT);

    auto* speakerCard = card("Aktueller Sprecher", 30, 132 + DashboardOffset, 690, 99);
    speakerStatus = label(speakerCard, "", 17, 42, fg(), &lv_font_montserrat_36);
    lv_obj_set_width(speakerStatus, 658);
    lv_label_set_long_mode(speakerStatus, LV_LABEL_LONG_DOT);
    auto* tgCard = card(profile.remote ? "RemoteTrx" : "Talkgroup", 742, 132 + DashboardOffset, 506, 99);
    groupStatus = label(tgCard, profile.remote ? "Audio und PTT" : "", 17, 44, fg(),
                        &lv_font_montserrat_26);
    if (!profile.remote) {
        field(Group, "Talkgroup waehlen", String(profile.tg).c_str(), 745, 250 + DashboardOffset, 10, false, true, 319);
        auto* choose = button("Waehlen", 1080, 281 + DashboardOffset, 165, 46, [](lv_event_t*) {
            uint32_t group;
            if (parseNumber(value(Group), UINT32_MAX, group) && group) app::selectTg(group);
            else message("Talkgroup muss eine positive Ganzzahl sein.");
        });
        textStyle(lv_obj_get_child(choose, 0), InkWhite, &lv_font_montserrat_26);
        auto monitor = String("Monitoring: ") + (profile.monitors.length() ? profile.monitors : "-");
        auto* note = label(root, monitor.c_str(), 746, 345 + DashboardOffset, muted(), &lv_font_montserrat_26);
        lv_obj_set_width(note, 490);
        lv_label_set_long_mode(note, LV_LABEL_LONG_DOT);
    } else {
        label(root, "Talkgroups und Clientlisten stehen in RemoteTrx", 744, 260 + DashboardOffset, muted(),
              &lv_font_montserrat_20);
        label(root, "nicht zur Verfuegung.", 744, 283 + DashboardOffset, muted(), &lv_font_montserrat_20);
    }

    auto* heardCard = card("Last Heard", 30, 253 + DashboardOffset, 398, 275);
    heardList = scrollingList(heardCard, 398);
    heardGroups.clear();
    if (!profile.remote) lv_obj_add_event_cb(heardList, [](lv_event_t* event) {
        uint32_t row, column;
        lv_table_get_selected_cell(lv_event_get_target_obj(event), &row, &column);
        if (column != 0 || row >= heardGroups.size() || !heardGroups[row]) return;
        const auto group = heardGroups[row];
        app::selectTg(group);
        if (app::profile.tg == group)
            lv_textarea_set_text(fields[Group], String(group).c_str());
    }, LV_EVENT_VALUE_CHANGED, nullptr);
    auto* clientsCard = card("Reflector Clients (" LV_SYMBOL_MINUS ")", 448, 253 + DashboardOffset, 272, 275);
    clientTitle = lv_obj_get_child(lv_obj_get_child(clientsCard, 0), 0);
    clientList = scrollingList(clientsCard, 272);
    ptt = button("PTT", 742, 453, 506, 132, nullptr);
    auto* pttTitle = lv_obj_get_child(ptt, 0);
    textStyle(pttTitle, InkWhite, &lv_font_montserrat_36);
    lv_obj_align(pttTitle, LV_ALIGN_TOP_MID, 0, 24);
    pttHint = label(ptt, "", 0, 0, InkWhite);
    lv_obj_align(pttHint, LV_ALIGN_TOP_MID, 0, 78);
    lv_obj_remove_flag(ptt, LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_add_event_cb(ptt, pttEvent, LV_EVENT_ALL, nullptr);
    auto* muteButton = button("", 325, 615 + DashboardOffset, 60, 49,
        [](lv_event_t* event) {
            app::toggleMute();
            refreshSpeakerIcon(lv_obj_get_child(lv_event_get_target_obj(event), 0));
        });
    auto* muteIcon = lv_obj_get_child(muteButton, 0);
    textStyle(muteIcon, InkWhite, &lv_font_montserrat_26);
    refreshSpeakerIcon(muteIcon);
    slider(outputLevel, 30, profile.volume);
    slider(inputLevel, 468, profile.gain);
    clockLabel = label(root, "--.--.----  --:--", 742, 632 + DashboardOffset, muted(), &lv_font_montserrat_20);
    lv_obj_set_width(clockLabel, 506);
    lv_obj_set_style_text_align(clockLabel, LV_TEXT_ALIGN_RIGHT, 0);
    lastClockTick = lv_tick_get() - 1000;
    lv_obj_set_y(feedback, 694);
}

void refreshAudioPeaks() {
    if (page != AudioMenu || lv_tick_elaps(lastPeakUpdate) < 300) return;
    lastPeakUpdate = lv_tick_get();
    const auto peaks = app::takeAudioPeaks();
    lv_label_set_text_fmt(peakLabel, "RX vor Boost: %u / 32768\nRX nach Boost: %u / 32768", peaks.before, peaks.after);
}

namespace {
void closeScreensaver() {
    if (!saverOverlay) return;
    lv_obj_delete(saverOverlay);
    saverOverlay = nullptr;
    lv_display_trigger_activity(nullptr);
}

void showScreensaver() {
    using namespace screensaver;
    static const lv_image_dsc_t logo{
        .header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
                   .w = LogoWidth, .h = LogoHeight, .stride = 2 * LogoWidth},
        .data_size = sizeof(LogoPixels),
        .data = reinterpret_cast<const uint8_t*>(LogoPixels)
    };
    const bool hasLogo = saverSettings.mode == ScreensaverMode::LogoClock;
    saverOverlay = lv_obj_create(root);
    boxStyle(saverOverlay, 0);
    lv_obj_set_style_radius(saverOverlay, 0, 0);
    lv_obj_set_size(saverOverlay, 1280, 720);
    lv_obj_remove_flag(saverOverlay, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(saverOverlay, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(saverOverlay, [](lv_event_t*) { closeScreensaver(); },
                        LV_EVENT_CLICKED, nullptr);
    if (hasLogo) {
        auto* image = lv_image_create(saverOverlay);
        lv_image_set_src(image, &logo);
        lv_obj_align(image, LV_ALIGN_TOP_MID, 0, 80);
    }
    saverTime = label(saverOverlay, "--:--", 0, 0, 0xE5EDF7,
                      &lv_font_montserrat_48);
    saverDate = label(saverOverlay, "--.--.----", 0, 0, 0xAEBDCE, &lv_font_montserrat_36);
    saverStatus = label(saverOverlay, "", 0, 0, 0x839BB6, &lv_font_montserrat_26);
    lv_obj_align(saverTime, LV_ALIGN_TOP_MID, 0, hasLogo ? 380 : 260);
    lv_obj_set_style_transform_pivot_x(saverTime, lv_pct(50), 0);
    lv_obj_set_style_transform_pivot_y(saverTime, lv_pct(50), 0);
    lv_obj_set_style_transform_scale(saverTime, 512, 0);
    lv_obj_align(saverDate, LV_ALIGN_TOP_MID, 0, hasLogo ? 505 : 340);
    lv_obj_align(saverStatus, LV_ALIGN_TOP_MID, 0, hasLogo ? 570 : 413);
    lv_label_set_recolor(saverStatus, true);
    saverAudio = label(saverOverlay, "", 0, 0, InkWhite, &lv_font_montserrat_26);
    lv_obj_align(saverAudio, LV_ALIGN_BOTTOM_RIGHT, -40, -40);
    refreshSpeakerIcon(saverAudio);
}

void refreshScreensaver(const Profile& profile, const Dashboard& data, bool tx) {
    if (tx || touchPtt) {
        closeScreensaver();
        lv_display_trigger_activity(nullptr);
        return;
    }
    const bool start = !saverOverlay && saverSettings.mode != ScreensaverMode::Off &&
        lv_display_get_inactive_time(nullptr) >= SaverMinutes[saverSettings.delayIndex] * 60000;
    if (start) showScreensaver();
    if (!saverOverlay || (!start && lv_tick_elaps(lastSaverUpdate) < 500)) return;
    lastSaverUpdate = lv_tick_get();
    refreshSpeakerIcon(saverAudio);

    const auto now = std::time(nullptr);
    std::tm local{};
    char timeText[8] = "--:--", dateText[16] = "--.--.----";
    if (now >= 1700000000 && localtime_r(&now, &local)) {
        std::strftime(timeText, sizeof(timeText), "%H:%M", &local);
        std::strftime(dateText, sizeof(dateText), "%d.%m.%Y", &local);
    }
    if (start || std::strcmp(lv_label_get_text(saverTime), timeText) != 0)
        lv_label_set_text(saverTime, timeText);
    if (std::strcmp(lv_label_get_text(saverDate), dateText) != 0)
        lv_label_set_text(saverDate, dateText);
    const uint32_t listeningGroup = data.monitorGroup ? data.monitorGroup : profile.tg;
    String status;
    if (data.connected && !profile.remote && data.speakerGroup == listeningGroup &&
        !data.speaker.empty()) {
        auto call = data.speaker;
        std::replace(call.begin(), call.end(), '#', '?');
        status = String(data.monitorGroup ? "#67bdff " LV_SYMBOL_BULLET " MONITOR RX#" : "#67bdff " LV_SYMBOL_BULLET " RX#") +
            " • " + call.c_str() + " • TG " + String(listeningGroup);
    } else {
        status = (profile.remote ? String("RemoteTrx") : "TG " + String(listeningGroup)) +
            (data.connected ? " • Verbunden" : " • Offline");
    }
    if (status != lv_label_get_text(saverStatus)) lv_label_set_text(saverStatus, status.c_str());
}
}

void refresh(const Profile& profile, const Dashboard& data, bool tx, bool usable, int battery) {
    refreshWifiScan();
    if (page == Settings && lv_tick_elaps(lastWifiUpdate) >= 500) refreshWifiAddress();
    if (page != Home) return;
    refreshScreensaver(profile, data, tx);
    if (lv_tick_elaps(lastClockTick) >= 1000) {
        lastClockTick = lv_tick_get();
        const auto now = std::time(nullptr);
        std::tm local{};
        char formatted[24];
        const auto* displayTime = now >= 1700000000 && localtime_r(&now, &local) &&
                std::strftime(formatted, sizeof(formatted), "%d.%m.%Y  %H:%M", &local)
            ? formatted : "--.--.----  --:--";
        if (std::strcmp(lv_label_get_text(clockLabel), displayTime) != 0)
            lv_label_set_text(clockLabel, displayTime);
    }
    if (shownRevision != data.revision) {
        shownRevision = data.revision;
        const String detail = data.status + "  /  Profil " + String(app::active + 1) +
            (profile.call.length() ? "  /  " + profile.call : "");
        lv_label_set_text(linkStatus, detail.c_str());
        auto current = data.speaker;
        if (!current.empty() && data.speakerGroup)
            current += " / TG " + std::to_string(data.speakerGroup);
        lv_label_set_text(speakerStatus, current.empty() ? "-" : current.c_str());
        lv_obj_set_style_text_color(linkStatus, lv_color_hex(data.connected ?
                                    (paletteDark ? 0x67D995 : 0x147042) : muted()), 0);
        updateRows(clientList, data.clients, profile.remote);
        const String clients = data.connected && !profile.remote
            ? String("Reflector Clients (") + String(unsigned(data.clients.size())) + ")"
            : String("Reflector Clients (" LV_SYMBOL_MINUS ")");
        if (clients != lv_label_get_text(clientTitle)) lv_label_set_text(clientTitle, clients.c_str());
        heardGroups.clear();
        if (!profile.remote) {
            heardGroups.reserve(data.heard.size());
            for (const auto& entry : data.heard) heardGroups.push_back(entry.group);
        }
        updateRows(heardList, data.heard, profile.remote);
    }
    pttAvailable = usable || (data.connected && data.monitorGroup != 0);
    if (!profile.remote) {
        const String group = data.monitorGroup ? "Monitor RX / TG " + String(data.monitorGroup) : "TG " + String(profile.tg);
        if (group != lv_label_get_text(groupStatus)) lv_label_set_text(groupStatus, group.c_str());
    }
    String power = battery == BatteryUsb ? LV_SYMBOL_BATTERY_FULL " USB" : "--";
    if (battery >= 0 && battery <= 100) {
        static constexpr const char* icons[] = {LV_SYMBOL_BATTERY_EMPTY, LV_SYMBOL_BATTERY_1,
            LV_SYMBOL_BATTERY_2, LV_SYMBOL_BATTERY_3, LV_SYMBOL_BATTERY_FULL};
        power = String(icons[battery / 25]) + " " + String(battery) + "%";
    }
    if (power != lv_label_get_text(batteryStatus)) lv_label_set_text(batteryStatus, power.c_str());
    if (displayedTx != tx || displayedUsable != pttAvailable) {
        displayedTx = tx;
        displayedUsable = pttAvailable;
        lv_obj_set_style_bg_color(ptt, lv_color_hex(tx ? Red : pttAvailable ? Accent : 0x4E626A), 0);
    }
    auto* pttText = lv_obj_get_child(ptt, 0);
    const char* title = tx ? "SENDEN" : "PTT";
    const char* hint = tx ? (pttToggle ? "Erneut tippen zum Beenden" : "Loslassen zum Beenden") :
        !pttAvailable ? "Offline" :
        data.monitorGroup ? "Eigene TG" : pttToggle ? "Tippen zum Senden" : "Gedrueckt halten";
    if (std::strcmp(lv_label_get_text(pttText), title) != 0) lv_label_set_text(pttText, title);
    if (std::strcmp(lv_label_get_text(pttHint), hint) != 0) lv_label_set_text(pttHint, hint);
}

bool dtmfPageActive() { return page == Dtmf; }

void showReleaseLoading() {
    reset(Update, "GitHub-Versionen");
    label(root, "Versionsliste wird geladen ...", 30, 145, fg(), &lv_font_montserrat_26);
}

void showReleaseList(const std::vector<String>& versions) {
    if (&versions != &githubVersions) githubVersions = versions;
    reset(Update, "GitHub-Versionen");
    label(root, (String("Installiert: ") + FirmwareVersion).c_str(), 30, 126, fg());
    button("Zurueck", 1050, 120, 194, 50, otaEvent);
    String options;
    for (const auto& version : githubVersions) {
        if (options.length()) options += '\n';
        options += version;
        if (version == FirmwareVersion) options += " (installiert)";
    }
    releaseSelector = lv_dropdown_create(root);
    lv_obj_set_pos(releaseSelector, 30, 198);
    lv_obj_set_size(releaseSelector, 500, 60);
    textStyle(releaseSelector, fg());
    lv_obj_set_style_bg_color(releaseSelector, lv_color_hex(surface()), 0);
    lv_dropdown_set_options(releaseSelector, options.c_str());
    auto* list = lv_dropdown_get_list(releaseSelector);
    textStyle(list, fg());
    lv_obj_set_style_bg_color(list, lv_color_hex(surface()), 0);
    lv_obj_set_style_max_height(list, 300, 0);
    button("Version pruefen", 552, 198, 300, 60, showReleaseConfirmation);
}

void showOtaProgress() {
    page = Update;
    touchPtt = false;
    lv_obj_clean(root);
    keyboard = nullptr;
    feedback = nullptr;
    for (auto& field : fields) field = nullptr;
    boxStyle(root, 0x000000);
    lv_obj_set_style_radius(root, 0, 0);
    auto* title = label(root, "Firmware-Update", 0, 0, InkWhite, &lv_font_montserrat_26);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -72);
    otaBar = lv_bar_create(root);
    lv_obj_set_size(otaBar, 500, 20);
    lv_obj_center(otaBar);
    lv_bar_set_range(otaBar, 0, 100);
    lv_obj_set_style_bg_color(otaBar, lv_color_hex(0x263645), LV_PART_MAIN);
    lv_obj_set_style_bg_color(otaBar, lv_color_hex(0x60baff), LV_PART_INDICATOR);
    otaPercent = label(root, "Verbindung wird aufgebaut ...", 0, 0, InkWhite);
    lv_obj_set_width(otaPercent, 600);
    lv_obj_set_style_text_align(otaPercent, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(otaPercent, LV_ALIGN_CENTER, 0, 51);
}

void updateOtaProgress(unsigned percent) {
    lv_bar_set_value(otaBar, percent, LV_ANIM_OFF);
    lv_label_set_text_fmt(otaPercent, "Download %u%%", percent);
}

void showOtaWriting() {
    lv_bar_set_value(otaBar, 100, LV_ANIM_OFF);
    lv_label_set_text(otaPercent, "Geprueft. Firmware wird geschrieben ...");
}

void showOtaError(const char* text) {
    otaEvent(nullptr);
    message(text);
}

void message(const char* text) {
    if (feedback) lv_label_set_text(feedback, text);
}
}
