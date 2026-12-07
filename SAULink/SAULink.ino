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

SET_LOOP_TASK_STACK_SIZE(24 * 1024);

namespace {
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
std::atomic<const char*> otaFailure{nullptr};
String otaUrl, otaHash;
}

namespace app {
Profile profile;
unsigned active = 0;

void connectProfile() {
    radioLink.ptt(false);
    audio.transmit(false);
    ui::touchPtt = false;
    armed = false;
    toneUntil = 0;
    externalRaw = externalPressed = false;
    if (profile.extPtt) pinMode(ExternalPttPin, INPUT_PULLUP);
    else pinMode(ExternalPttPin, INPUT);
    radioLink.configure(profile);
    audio.gain = profile.gain;
    M5.Speaker.setVolume(profile.volume);
    const bool same = WiFi.status() == WL_CONNECTED && WiFi.SSID() == profile.ssid;
    if (!same) {
        WiFi.disconnect();
        if (profile.ssid.length()) WiFi.begin(profile.ssid.c_str(), profile.password.c_str());
    }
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
    WiFi.disconnect();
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
        M5.Speaker.setVolume(value);
    } else {
        profile.gain = value;
        audio.gain = value;
    }
    if (save && !saveProfile(active, profile)) ui::message("Pegel konnte nicht gespeichert werden.");
}

void startOta(const String& url, const String& hash) {
    if (otaBusy.load()) { ui::message("OTA laeuft bereits."); return; }
    if (WiFi.status() != WL_CONNECTED || !validOtaRequest(url, hash)) {
        ui::message("WLAN, HTTPS-URL und SHA-256 erforderlich.");
        return;
    }
    otaUrl = url;
    otaHash = hash;
    otaBusy.store(true);
    radioLink.suspend();
    audio.transmit(false);
    armed = false;
    toneUntil = 0;
    ui::message("Update laeuft. Stromversorgung verbunden lassen.");
    if (xTaskCreate([](void*) {
        const char* error = installOta(otaUrl, otaHash);
        if (!error) ESP.restart();
        otaFailure.store(error);
        otaBusy.store(false);
        vTaskDelete(nullptr);
    }, "ota", 16000, nullptr, 2, nullptr) != pdPASS) {
        otaBusy.store(false);
        ui::message("OTA konnte nicht gestartet werden.");
    }
}
}

void setup() {
    auto cfg = M5.config();
    cfg.internal_mic = true;
    cfg.internal_spk = true;
    M5.begin(cfg);
    M5.Display.setBrightness(160);
    displayOk = ui::begin();
    if (!displayOk) return;
    audioOk = audio.begin();
    radioLink.onAudio = [](const auto* data, size_t size) { audio.receive(data, size); };
    radioLink.onReceiveEnd = []() { audio.endReceive(); };
    audio.send = [](const auto* data, size_t size) { radioLink.audio(data, size); };
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.setSleep(false);
    app::active = activeProfile();
    app::profile = loadProfile(app::active);
    app::connectProfile();
    ui::home(app::profile);
    if (!audioOk) ui::message("Audiogeraet konnte nicht gestartet werden.");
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
    if (const auto* failure = otaFailure.exchange(nullptr)) ui::message(failure);
    if (otaBusy.load()) { delay(5); return; }

    const bool wifi = WiFi.status() == WL_CONNECTED;
    if (wifi && !sawWifi) configTime(0, 0, "pool.ntp.org", "time.cloudflare.com");
    sawWifi = wifi;
    if (!wifi && app::profile.ssid.length() && time - wifiRetry >= 15000) {
        wifiRetry = time;
        WiFi.reconnect();
    }
    radioLink.poll();
    const bool raw = app::profile.extPtt && digitalRead(ExternalPttPin) == LOW;
    if (raw != externalRaw) {
        externalRaw = raw;
        externalChanged = time;
    }
    if (time - externalChanged >= 30) externalPressed = externalRaw;
    if (toneUntil && static_cast<int32_t>(time - toneUntil) >= 0) toneUntil = 0;
    const bool physical = ui::touchPtt || externalPressed;
    if (!physical && !toneUntil) armed = true;
    const bool usable = audioOk && radioLink.ready();
    if (!usable || (radioLink.transmitting() && time - txStart >= MaxTxDuration)) {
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
    ui::refresh(app::profile, radioLink, radioLink.transmitting(), usable, battery);
    delay(2);
}
