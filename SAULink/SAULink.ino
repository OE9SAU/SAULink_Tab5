#include <Arduino.h>
#include <Wire.h>
#include <M5Unified.h>
#include <lvgl.h>
#include <SAULinkOpus.h>
#include "Audio.h"
#include "Config.h"
#include "Link.h"
#include "Ota.h"
#include "OtaRelease.h"
#include "Version.h"
#include "StartupLogo.h"
#include "Ui.h"
#include "Backlight.h"
#include "BatteryStatus.h"
#include <atomic>
#include <esp_attr.h>
#include <esp_system.h>
#include <esp_wifi.h>
#include <cstdio>

// Opus SILK uses stack scratch space during TX.
SET_LOOP_TASK_STACK_SIZE(64 * 1024);

namespace {
constexpr uint32_t WifiStartupMarker = 0x5344494f;
RTC_NOINIT_ATTR uint32_t wifiStartup;
bool wifiEnabled = false;
bool wifiRequested = false;
bool wifiScanning = false;
bool wifiScanStarted = false, wifiScanAutoReconnect = false;
unsigned wifiScanAttempts = 0;
uint32_t wifiScanAttemptAt = 0;
constexpr unsigned WifiScanMaxAttempts = 4;
constexpr uint32_t WifiScanRetryMs = 150;
uint32_t monitorPttDeadline = 0;
constexpr int ExternalPttPin = 53;
constexpr uint32_t MaxTxDuration = 60000;
Link radioLink;
Audio audio;
bool displayOk = false, audioOk = false;
bool armed = false, sawWifi = false, externalRaw = false, externalPressed = false;
uint32_t txStart = 0, externalChanged = 0, wifiRetry = 0, lastBattery = 0;
std::string dtmfCommand;
size_t dtmfPosition = 0;
uint32_t dtmfNext = 0;
BatteryStatus batteryStatus;
int battery = BatteryUnknown;
std::atomic<bool> otaBusy{false};
std::atomic<bool> otaRestart{false};
std::atomic<unsigned> otaProgress{0};
bool otaPending = false;
unsigned otaDisplayed = 0;
uint32_t otaLastDraw = 0;
std::atomic<const char*> otaFailure{nullptr};
String otaUrl, otaHash;
std::atomic<bool> otaWriteRequested{false}, otaDisplayBlanked{false};
bool releaseLoading = false;
std::atomic<bool> releaseLoaded{false};
std::vector<String> releaseVersions;
const char* releaseError = nullptr;
constexpr uint32_t StartupLogoMinMs = 2600;
bool enableWifi() {
    if (!wifiEnabled) {
        puts("SAULink: WLAN SDIO CLK=12 CMD=13 D0=11 D1=10 D2=9 D3=8 RST=15");
        wifiEnabled = WiFi.setPins(12, 13, 11, 10, 9, 8, 15) && WiFi.mode(WIFI_STA);
        if (wifiEnabled) {
            WiFi.setAutoReconnect(true);
            WiFi.setSleep(false);
        }
    }
    return wifiEnabled;
}

}

namespace app {
Profile profile;
AudioTuning audioTuning;
unsigned active = 0;
bool speakerMuted = false;
bool screenFlipped = false;

uint8_t displayBrightness = DefaultDisplayBrightness;

bool setScreenRotation(bool next) {
    if (next == screenFlipped) return true;
    Preferences preferences;
    if (!preferences.begin("saulink") || preferences.putBool("screen180", next) != 1)
        return false;
    screenFlipped = next;
    ui::rotateScreen(screenFlipped);
    return true;
}

bool setDisplayBrightness(uint8_t percent, bool save) {
    if (save && percent != displayBrightness) {
        Preferences preferences;
        if (!preferences.begin("saulink") || preferences.putUChar("screenBright", percent) != 1) {
            setDisplayBrightness(displayBrightness, false);
            return false;
        }
        displayBrightness = percent;
    }
    M5.Display.setBrightness(tab5BacklightLevel(percent));
    return true;
}

String wifiAddress() {
    if (!wifiEnabled || WiFi.status() != WL_CONNECTED) return {};
    const auto ip = WiFi.localIP();
    return ip == IPAddress(0, 0, 0, 0) ? String() : ip.toString();
}

bool startWifiScan() {
    if (wifiScanning || otaBusy.load()) return false;
    if (!wifiEnabled) {
        wifiStartup = WifiStartupMarker;
        const bool enabled = enableWifi();
        wifiStartup = 0;
        if (!enabled) return false;
    }
    wifiScanAutoReconnect = WiFi.getAutoReconnect();
    WiFi.setAutoReconnect(false);
    wifiScanning = true;
    wifiScanStarted = false;
    wifiScanAttempts = 0;
    wifiScanAttemptAt = millis() - WifiScanRetryMs;
    return true;
}

WifiScanState pollWifiScan(std::vector<WifiNetwork>& networks) {
    if (!wifiScanning) return WifiScanState::Failed;
    int count = WIFI_SCAN_FAILED;
    if (!wifiScanStarted) {
        const auto now = millis();
        if (now - wifiScanAttemptAt < WifiScanRetryMs) return WifiScanState::Running;
        wifiScanAttemptAt = now;
        // Arduino disconnect() skips the driver call before layer-2 association.
        // Cancel an in-flight connection while keeping an existing association.
        if (!WiFi.STA.connected()) esp_wifi_disconnect();
        wifiScanStarted = WiFi.scanNetworks(true, false, false, 120) == WIFI_SCAN_RUNNING;
        if (wifiScanStarted || ++wifiScanAttempts < WifiScanMaxAttempts) return WifiScanState::Running;
        puts("SAULink: WLAN-Suche konnte nicht gestartet werden");
    } else {
        count = WiFi.scanComplete();
        if (count == WIFI_SCAN_RUNNING) return WifiScanState::Running;
    }
    for (int i = 0; i < count && i < 256; ++i) {
        const auto ssid = WiFi.SSID(i);
        if (!ssid.length()) continue;
        const auto auth = WiFi.encryptionType(i);
        const char* security = "Geschuetzt";
        switch (auth) {
            case WIFI_AUTH_OPEN: security = "Offen"; break;
            case WIFI_AUTH_WEP: security = "WEP"; break;
            case WIFI_AUTH_WPA_PSK: security = "WPA"; break;
            case WIFI_AUTH_WPA2_PSK: security = "WPA2"; break;
            case WIFI_AUTH_WPA_WPA2_PSK: security = "WPA/WPA2"; break;
            case WIFI_AUTH_WPA3_PSK: security = "WPA3"; break;
            case WIFI_AUTH_WPA2_WPA3_PSK: security = "WPA2/WPA3"; break;
            default: break;
        }
        networks.push_back({ssid, security, WiFi.RSSI(i), auth == WIFI_AUTH_OPEN});
    }
    WiFi.scanDelete();
    WiFi.setAutoReconnect(wifiScanAutoReconnect);
    wifiScanning = false;
    return count >= 0 ? WifiScanState::Complete : WifiScanState::Failed;
}

void applyAudioTuning() {
    audio.tuning = audioTuning;
    audio.gain = profile.gain;
    M5.Speaker.setVolume(speakerMuted ? 0 : profile.volume);
}

bool saveAudioTuning() {
    Preferences preferences;
    const uint32_t packed = audioTuning.codecGain | (uint32_t(audioTuning.micBoost) << 8) |
        (uint32_t(audioTuning.rxBoost) << 16);
    return saveProfile(active, profile) && preferences.begin("saulink") &&
        preferences.putUInt("audioTune", packed) == sizeof(packed);
}

RxPeaks takeAudioPeaks() { return audio.takeRxPeaks(); }

void toggleMute() {
    speakerMuted = !speakerMuted;
    M5.Speaker.setVolume(speakerMuted ? 0 : profile.volume);
}

void connectProfile(bool restartWifi = true) {
    radioLink.ptt(false);
    audio.transmit(false);
    ui::touchPtt = false;
    armed = false;
    monitorPttDeadline = 0;
    externalRaw = externalPressed = false;
    if (profile.extPtt) pinMode(ExternalPttPin, INPUT_PULLUP);
    else pinMode(ExternalPttPin, INPUT);
    radioLink.configure(profile);
    audio.gain = profile.gain;
    M5.Speaker.setVolume(speakerMuted ? 0 : profile.volume);
    if (restartWifi) {
        wifiRequested = profile.ssid.length() != 0;
        wifiRetry = millis();
    }
}

void apply(unsigned index, const Profile& next) {
    if (otaBusy.load()) { ui::message("OTA laeuft"); return; }
    const bool switchProfile = index != active;
    const bool restartWifi = !wifiEnabled || WiFi.status() != WL_CONNECTED ||
        wifiSettingsChanged(profile, next);
    const bool restartLink = restartWifi || switchProfile || linkSettingsChanged(profile, next);
    if (!saveProfile(index, next) || (switchProfile && !selectProfile(index))) {
        ui::message("Profil konnte nicht gespeichert werden.");
        return;
    }
    profile = next;
    active = index;
    if (restartLink) connectProfile(restartWifi);
    else {
        radioLink.refreshProfile(profile);
        applyAudioTuning();
    }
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

static bool canSendDtmf() {
    return profile.remote && radioLink.ready() && audioOk && !otaBusy.load() && !radioLink.monitoredReceiveGroup();
}

void sendDtmf(const char* command) {
    const std::string candidate(command ? command : "");
    if (candidate.empty() || candidate.size() > MaxDtmfDigits ||
        candidate.find_first_not_of(DtmfKeys) != std::string::npos) {
        ui::message("Bitte einen DTMF-Befehl eingeben.");
        return;
    }
    if (!dtmfCommand.empty()) { ui::message("DTMF wird bereits gesendet."); return; }
    if (!canSendDtmf()) { ui::message("Keine sendebereite Sprachverbindung."); return; }
    dtmfCommand = candidate;
    dtmfPosition = 0;
    dtmfNext = millis();
    ui::message("DTMF wird gesendet ...");
}

static void pollDtmf(uint32_t now) {
    if (dtmfCommand.empty()) return;
    if (!ui::dtmfPageActive() || !canSendDtmf()) {
        dtmfCommand.clear();
        if (ui::dtmfPageActive()) ui::message("DTMF abgebrochen.");
        return;
    }
    if (static_cast<int32_t>(now - dtmfNext) < 0) return;
    if (dtmfPosition == dtmfCommand.size()) {
        dtmfCommand.clear();
        ui::message("DTMF gesendet.");
        return;
    }
    radioLink.dtmf(dtmfCommand[dtmfPosition++]);
    dtmfNext = millis() + 320;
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

static void runOta(const String& url, const String& hash) {
    if (otaBusy.load() || releaseLoading) { ui::message("OTA laeuft bereits."); return; }
    if (WiFi.status() != WL_CONNECTED || !validOtaRequest(url, hash)) {
        ui::message("WLAN, HTTPS-URL und gueltige Pruefsumme erforderlich.");
        return;
    }
    otaUrl = url;
    otaHash = hash;
    otaBusy.store(true);
    radioLink.suspend();
    audio.transmit(false);
    armed = false;
    otaProgress.store(0);
    otaWriteRequested.store(false);
    otaDisplayBlanked.store(false);
    otaDisplayed = 0;
    otaPending = true;
    ui::showOtaProgress();
}

static void launchOtaTask() {
    if (xTaskCreate([](void*) {
        auto progress = [](unsigned percent) { otaProgress.store(percent); };
        auto beforeWrite = []() {
            otaWriteRequested.store(true);
            const auto started = millis();
            while (!otaDisplayBlanked.load() && millis() - started < 5000) delay(5);
            return otaDisplayBlanked.load();
        };
        const char* error = installOta(otaUrl, otaHash, progress, beforeWrite);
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
    runOta(url, hash);
}

void loadGithubVersions() {
    if (releaseLoading || otaBusy.load()) return;
    if (WiFi.status() != WL_CONNECTED) { ui::message("WLAN fuer GitHub erforderlich."); return; }
    releaseLoading = true;
    ui::showReleaseLoading();
    if (xTaskCreate([](void*) {
        releaseError = fetchGithubReleases(releaseVersions);
        releaseLoaded.store(true);
        vTaskDelete(nullptr);
    }, "ota-list", 12000, nullptr, 2, nullptr) != pdPASS) {
        releaseLoading = false;
        ui::showOtaError("Versionsliste konnte nicht gestartet werden.");
    }
}

void startGithubOta(const String& version) {
    if (version == FirmwareVersion) { ui::message("Diese Version ist bereits installiert."); return; }
    runOta(githubOtaUrl(version), "");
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
    M5.Display.setBrightness(0);
    displayOk = ui::begin();
    if (!displayOk) { puts("SAULink: LVGL-Initialisierung fehlgeschlagen"); return; }
    {
        Preferences preferences;
        if (preferences.begin("saulink", true)) {
            app::screenFlipped = preferences.getBool("screen180", false);
            app::displayBrightness = std::clamp(preferences.getUChar("screenBright", app::DefaultDisplayBrightness),
                app::MinDisplayBrightness, uint8_t{100});
            const uint32_t packed = preferences.getUInt("audioTune", 0x000c060e);
            app::audioTuning.codecGain = std::min<uint32_t>(packed & 0xffu, 14u);
            app::audioTuning.micBoost = std::min<uint32_t>((packed >> 8) & 0xffu, 12u);
            app::audioTuning.rxBoost = std::min<uint32_t>((packed >> 16) & 0xffu, 12u);
        }
    }
    ui::rotateScreen(app::screenFlipped);
    M5.Display.fillScreen(0);
    const bool logoDrawn = M5.Display.drawPng(startup::LogoPng, sizeof(startup::LogoPng),
        (M5.Display.width() - startup::LogoWidth) / 2,
        (M5.Display.height() - startup::LogoHeight) / 2);
    if (logoDrawn) {
        M5.Display.waitDisplay();
        app::setDisplayBrightness(app::displayBrightness, false);
    }
    const auto logoShownAt = millis();
    app::active = activeProfile();
    app::profile = loadProfile(app::active);
    app::connectProfile();
    ui::home(app::profile);
    const auto logoVisibleMs = millis() - logoShownAt;
    if (logoDrawn && logoVisibleMs < StartupLogoMinMs) delay(StartupLogoMinMs - logoVisibleMs);
    M5.Display.setBrightness(0);
    lv_refr_now(nullptr);
    M5.Display.waitDisplay();
    app::setDisplayBrightness(app::displayBrightness, false);
    puts("SAULink: Display bereit, Audio initialisieren");
    audioOk = audio.begin();
    app::applyAudioTuning();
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

    if (otaRestart.load()) {
        ESP.restart();
        return;
    }
    if (const auto* failure = otaFailure.exchange(nullptr)) {
        otaWriteRequested.store(false);
        ui::showOtaError(failure);
        if (otaDisplayBlanked.exchange(false)) {
            lv_refr_now(nullptr);
            M5.Display.waitDisplay();
            app::setDisplayBrightness(app::displayBrightness, false);
        }
    }
    if (otaDisplayBlanked.load()) { delay(5); return; }
    if (otaWriteRequested.exchange(false)) {
        ui::showOtaWriting();
        lv_refr_now(nullptr);
        M5.Display.waitDisplay();
        delay(200);
        M5.Display.setBrightness(0);
        otaDisplayBlanked.store(true);
        return;
    }
    M5.update();
    lv_timer_handler();
    const auto time = millis();
    if (releaseLoaded.exchange(false)) {
        releaseLoading = false;
        if (releaseError) ui::showOtaError(releaseError);
        else ui::showReleaseList(releaseVersions);
    }
    if (otaPending) {
        otaPending = false;
        lv_refr_now(nullptr);
        app::launchOtaTask();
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
    if (time - lastBattery > 3000) {
        lastBattery = time;
        battery = batteryStatus.sample(M5.Power.getBatteryVoltage());
        if (audioOk) confirmRunningImage();
    }

    if (wifiRequested && !wifiScanning) {
        wifiRequested = false;
        wifiStartup = WifiStartupMarker;
        enableWifi();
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
    if (wifiEnabled && !wifi && !wifiScanning && app::profile.ssid.length() && millis() - wifiRetry >= 15000) {
        wifiRetry = millis();
        WiFi.reconnect();
    }
    const bool raw = app::profile.extPtt && digitalRead(ExternalPttPin) == LOW;
    if (raw != externalRaw) {
        externalRaw = raw;
        externalChanged = time;
    }
    if (time - externalChanged >= 30) externalPressed = externalRaw;
    const bool physical = ui::touchPtt || externalPressed;
    if (!physical) armed = true;
    if (!physical || ui::page != 0) monitorPttDeadline = 0;
    const bool wantsPtt = audioOk && armed && physical && ui::page == 0;
    if (wantsPtt && radioLink.monitoredReceiveGroup() && !monitorPttDeadline)
        monitorPttDeadline = time + 8000;
    radioLink.prioritizeTransmit(wantsPtt);
    radioLink.poll();
    app::pollDtmf(time);
    const bool usable = audioOk && radioLink.ready() && !radioLink.monitoredReceiveGroup();
    const bool waitingForGroup = radioLink.ready() && monitorPttDeadline &&
        static_cast<int32_t>(millis() - monitorPttDeadline) < 0;
    if (usable || !waitingForGroup) monitorPttDeadline = 0;
    if ((physical && !usable && !waitingForGroup) ||
        (radioLink.transmitting() && time - txStart >= MaxTxDuration)) {
        armed = false;
        ui::touchPtt = false;
    }
    const bool requested = usable && armed && physical && ui::page == 0;
    if (!requested) {
        radioLink.ptt(false);
        audio.transmit(false);
    } else if (!radioLink.transmitting()) {
        if (audio.transmit(true)) {
            txStart = millis();
            radioLink.ptt(true);
        } else {
            armed = false;
            ui::touchPtt = false;
        }
    }
    audio.poll();
    ui::refreshAudioPeaks();
    const ui::Dashboard dashboard{radioLink.revision(), radioLink.status(), radioLink.currentSpeaker(),
        radioLink.currentSpeakerGroup(), radioLink.clients(), radioLink.lastHeard(), radioLink.ready(), radioLink.monitoredReceiveGroup()};
    ui::refresh(app::profile, dashboard, radioLink.transmitting(), usable, battery);
    delay(2);
}
