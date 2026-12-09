#include <Arduino.h>
#include <Wire.h>
#include <M5Unified.h>
#include <lvgl.h>
#include <SAULinkOpus.h>
#include "Audio.h"
#include "Config.h"
#include "Link.h"
#include "Ota.h"
#include "Ui.h"
#include <atomic>
#include <esp_attr.h>
#include <esp_system.h>
#include <cstdio>

// Opus SILK uses stack scratch space during TX.
SET_LOOP_TASK_STACK_SIZE(64 * 1024);

namespace {
constexpr uint32_t WifiStartupMarker = 0x5344494f;
RTC_NOINIT_ATTR uint32_t wifiStartup;
bool wifiEnabled = false;
bool wifiRequested = false;
uint32_t monitorPttDeadline = 0;
constexpr int ExternalPttPin = 53;
constexpr uint32_t MaxTxDuration = 60000;
Link radioLink;
Audio audio;
bool displayOk = false, audioOk = false;
bool armed = false, sawWifi = false, externalRaw = false, externalPressed = false;
uint32_t txStart = 0, externalChanged = 0, wifiRetry = 0, lastBattery = 0;
uint32_t toneUntil = 0;
int battery = -1;
std::atomic<bool> otaBusy{false};
std::atomic<bool> otaRestart{false};
std::atomic<unsigned> otaProgress{0};
bool otaPending = false;
unsigned otaDisplayed = 0;
uint32_t otaLastDraw = 0;
std::atomic<const char*> otaFailure{nullptr};
String otaUrl, otaHash;
}

namespace app {
Profile profile;
unsigned active = 0;
bool speakerMuted = false;
bool screenFlipped = false;

bool toggleScreen() {
    Preferences preferences;
    const bool next = !screenFlipped;
    if (!preferences.begin("saulink") || preferences.putBool("screen180", next) != 1)
        return false;
    screenFlipped = next;
    ui::rotateScreen(screenFlipped);
    return true;
}

void toggleMute() {
    speakerMuted = !speakerMuted;
    M5.Speaker.setVolume(speakerMuted ? 0 : profile.volume);
}

void connectProfile() {
    radioLink.ptt(false);
    audio.transmit(false);
    ui::touchPtt = false;
    armed = false;
    monitorPttDeadline = 0;
    toneUntil = 0;
    externalRaw = externalPressed = false;
    if (profile.extPtt) pinMode(ExternalPttPin, INPUT_PULLUP);
    else pinMode(ExternalPttPin, INPUT);
    radioLink.configure(profile);
    audio.gain = profile.gain;
    M5.Speaker.setVolume(speakerMuted ? 0 : profile.volume);
    wifiRequested = profile.ssid.length() != 0;
    wifiRetry = millis();
}

void apply(unsigned index, const Profile& next) {
    if (otaBusy.load()) { ui::message("OTA laeuft"); return; }
    if (!saveProfile(index, next) || !selectProfile(index)) {
        ui::message("Profil konnte nicht gespeichert werden.");
        return;
    }
    profile = next;
    active = index;
    connectProfile();
    ui::home(profile);
}

void selectTg(uint32_t group) {
    if (profile.remote || radioLink.transmitting() || otaBusy.load()) return;
    auto next = profile;
    next.tg = group;
    if (!saveProfile(active, next)) { ui::message("Talkgroup konnte nicht gespeichert werden."); return; }
    profile = next;
    radioLink.talkgroup(group);
    ui::message("");
}

void digit(char value) {
    if (otaBusy.load()) return;
    if (radioLink.monitoredReceiveGroup()) { ui::message("Monitor-TG: nur Empfang."); return; }
    if (!radioLink.ready() || !audioOk) { ui::message("Keine Sprachverbindung."); return; }
    if (profile.remote) { radioLink.dtmf(value); return; }
    if (toneUntil && static_cast<int32_t>(millis() - toneUntil) < 0) return;
    if (!audio.transmit(true)) { ui::message("Mikrofon nicht verfuegbar."); return; }
    radioLink.ptt(true);
    if (!radioLink.transmitting()) { audio.transmit(false); return; }
    txStart = millis();
    audio.dtmf(value);
    toneUntil = txStart + 180;
}

void level(bool volume, unsigned value, bool save) {
    if (volume) {
        profile.volume = value;
        M5.Speaker.setVolume(speakerMuted ? 0 : value);
        if (save)
            printf("SAULink: Lautsprecherpegel %u/255\n", static_cast<unsigned>(M5.Speaker.getVolume()));
    } else {
        profile.gain = value;
        audio.gain = value;
    }
    if (save && !saveProfile(active, profile)) ui::message("Pegel konnte nicht gespeichert werden.");
}

static void runOta(const String& url, const String& hash, bool github) {
    if (otaBusy.load()) { ui::message("OTA laeuft bereits."); return; }
    if (WiFi.status() != WL_CONNECTED || (!github && !validOtaRequest(url, hash))) {
        ui::message(github ? "WLAN fuer GitHub-Update erforderlich." : "WLAN, HTTPS-URL und SHA-256 erforderlich.");
        return;
    }
    otaUrl = url;
    otaHash = hash;
    otaBusy.store(true);
    radioLink.suspend();
    audio.transmit(false);
    armed = false;
    toneUntil = 0;
    otaProgress.store(0);
    otaDisplayed = 0;
    otaPending = true;
    ui::showOtaProgress();
}

static void launchOtaTask() {
    if (xTaskCreate([](void*) {
        auto progress = [](unsigned percent) { otaProgress.store(percent); };
        const char* error = otaUrl.isEmpty()
            ? installGithubOta(progress) : installOta(otaUrl, otaHash, progress);
        if (!error) otaRestart.store(true);
        else otaFailure.store(error);
        otaBusy.store(false);
        vTaskDelete(nullptr);
    }, "ota", 16000, nullptr, 2, nullptr) != pdPASS) {
        otaBusy.store(false);
        ui::showOtaError("OTA konnte nicht gestartet werden.");
    }
}
void startOta(const String& url, const String& hash) {
    runOta(url, hash, false);
}

void startGithubOta() {
    runOta("", "", true);
}

}

void setup() {
    Serial.begin(115200);
    const auto reset = esp_reset_reason();
    const bool wifiCrash = wifiStartup == WifiStartupMarker &&
        (reset == ESP_RST_PANIC || reset == ESP_RST_SW ||
         reset == ESP_RST_TASK_WDT || reset == ESP_RST_INT_WDT || reset == ESP_RST_WDT);
    wifiStartup = 0;
    puts("SAULink: Display initialisieren");
    auto cfg = M5.config();
    cfg.internal_mic = true;
    cfg.internal_spk = true;
    M5.begin(cfg);
    M5.Display.setBrightness(160);
    displayOk = ui::begin();
    if (!displayOk) { puts("SAULink: LVGL-Initialisierung fehlgeschlagen"); return; }
    {
        Preferences preferences;
        if (preferences.begin("saulink", true))
            app::screenFlipped = preferences.getBool("screen180", false);
    }
    ui::rotateScreen(app::screenFlipped);
    app::active = activeProfile();
    app::profile = loadProfile(app::active);
    app::connectProfile();
    ui::home(app::profile);
    lv_refr_now(nullptr);
    puts("SAULink: Display bereit, Audio initialisieren");
    audioOk = audio.begin();
    radioLink.onAudio = [](const auto* data, size_t size) { audio.receive(data, size); };
    radioLink.onReceiveEnd = []() { audio.endReceive(); };
    audio.send = [](const auto* data, size_t size) { radioLink.audio(data, size); };
    if (!audioOk) ui::message("Audiogeraet konnte nicht gestartet werden.");
    if (wifiCrash) {
        wifiRequested = false;
        puts("SAULink: WLAN nach Startabbruch pausiert");
        ui::message("WLAN pausiert. In Einstellungen erneut verbinden.");
    } else if (!wifiRequested) {
        puts("SAULink: WLAN wartet auf Profil");
    }
}

void loop() {
    if (!displayOk) { delay(100); return; }
    M5.update();
    lv_timer_handler();
    const auto time = millis();
    if (time - lastBattery > 3000) {
        lastBattery = time;
        battery = M5.Power.getBatteryLevel();
        if (audioOk) confirmRunningImage();
    }
    if (otaPending) {
        otaPending = false;
        lv_refr_now(nullptr);
        app::launchOtaTask();
    }
    if (const auto* failure = otaFailure.exchange(nullptr)) ui::showOtaError(failure);
    if (otaRestart.load()) {
        ui::updateOtaProgress(100);
        lv_refr_now(nullptr);
        delay(300);
        ESP.restart();
    }
    if (otaBusy.load()) {
        const auto percent = otaProgress.load();
        if (percent != otaDisplayed && time - otaLastDraw >= 250) {
            otaDisplayed = percent;
            otaLastDraw = time;
            ui::updateOtaProgress(percent);
        }
        delay(5);
        return;
    }

    if (wifiRequested) {
        wifiRequested = false;
        wifiStartup = WifiStartupMarker;
        if (!wifiEnabled) {
            puts("SAULink: WLAN SDIO CLK=12 CMD=13 D0=11 D1=10 D2=9 D3=8 RST=15");
            wifiEnabled = WiFi.setPins(12, 13, 11, 10, 9, 8, 15) && WiFi.mode(WIFI_STA);
            if (wifiEnabled) {
                WiFi.setAutoReconnect(true);
                WiFi.setSleep(false);
            }
        }
        if (wifiEnabled) {
            WiFi.disconnect();
            WiFi.begin(app::profile.ssid.c_str(), app::profile.password.c_str());
            wifiRetry = millis();
        } else {
            wifiStartup = 0;
            puts("SAULink: WLAN-Initialisierung fehlgeschlagen");
            ui::message("WLAN-Initialisierung fehlgeschlagen.");
        }
    }

    const bool wifi = wifiEnabled && WiFi.status() == WL_CONNECTED;
    if (wifiStartup && (wifi || millis() - wifiRetry >= 15000)) wifiStartup = 0;
    if (wifi && !sawWifi) {
        printf("SAULink: WLAN verbunden, IP %s\n", WiFi.localIP().toString().c_str());
        configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.cloudflare.com");
    }
    sawWifi = wifi;
    if (wifiEnabled && !wifi && app::profile.ssid.length() && millis() - wifiRetry >= 15000) {
        wifiRetry = millis();
        WiFi.reconnect();
    }
    const bool raw = app::profile.extPtt && digitalRead(ExternalPttPin) == LOW;
    if (raw != externalRaw) {
        externalRaw = raw;
        externalChanged = time;
    }
    if (time - externalChanged >= 30) externalPressed = externalRaw;
    if (toneUntil && static_cast<int32_t>(time - toneUntil) >= 0) toneUntil = 0;
    const bool physical = ui::touchPtt || externalPressed;
    if (!physical && !toneUntil) armed = true;
    if (!physical || ui::page != 0) monitorPttDeadline = 0;
    const bool wantsPtt = audioOk && armed && physical && ui::page == 0;
    if (wantsPtt && radioLink.monitoredReceiveGroup()) monitorPttDeadline = time + 8000;
    radioLink.prioritizeTransmit(wantsPtt);
    radioLink.poll();
    const bool usable = audioOk && radioLink.ready() && !radioLink.monitoredReceiveGroup();
    const bool waitingForGroup = monitorPttDeadline &&
        static_cast<int32_t>(millis() - monitorPttDeadline) < 0;
    if (usable || !waitingForGroup) monitorPttDeadline = 0;
    if ((!usable && !waitingForGroup) || (radioLink.transmitting() && time - txStart >= MaxTxDuration)) {
        armed = false;
        toneUntil = 0;
    }
    const bool requested = usable && (toneUntil || (armed && physical && ui::page == 0));
    if (!requested) {
        radioLink.ptt(false);
        audio.transmit(false);
    } else if (!radioLink.transmitting()) {
        if (audio.transmit(true)) {
            txStart = millis();
            radioLink.ptt(true);
        } else armed = false;
    }
    audio.poll();
    const ui::Dashboard dashboard{radioLink.revision(), radioLink.status(), radioLink.currentSpeaker(),
        radioLink.currentSpeakerGroup(), radioLink.clients(), radioLink.lastHeard(), radioLink.ready(), radioLink.monitoredReceiveGroup()};
    ui::refresh(app::profile, dashboard, radioLink.transmitting(), usable, battery);
    delay(2);
}
