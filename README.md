# SAULink Tab5 v0.1.0

![SAULink Tab5 Dashboard im Dark Mode](docs/images/dashboard-dark.png)

*Dashboard-Vorschau anhand des LVGL-Layouts mit Beispielwerten.*

SAULink_Tab5 ist eine Entwicklungs-Firmware für das M5Stack Tab5. Sie verbindet das Gerät direkt mit einem SVXReflector V2 oder als RemoteTrx-Client mit einem SVXLink-NetUplink. Die native LVGL-Oberfläche unterstützt Hell- und Dunkelmodus.

![SAULink Tab5 Dashboard im Dark Mode](docs/images/dashboard-dark.png)

*Dashboard-Vorschau mit Beispieldaten.*

## Hardware

| Komponente | M5Stack Tab5 |
|---|---|
| Prozessor | ESP32-P4NRW32, 32-Bit-RISC-V, Dual-Core mit bis zu 360 MHz |
| Speicher | 16 MiB Flash und 32 MiB Octal-PSRAM |
| Display | 5-Zoll-IPS-Touchdisplay, 1280 × 720 Pixel im Querformat |
| WLAN | ESP32-C6 als WLAN-Koprozessor, 2,4 GHz Wi-Fi 6 |
| Audio | Integrierte Mikrofone mit ES7210, ES8388-Audiocodec und integrierter 1-W-Lautsprecher |
| Akku | Wechselbarer NP-F550-Akku mit 7,4 V und 2000 mAh |
| USB | USB-C-Datenverbindung zum Flashen und zur seriellen Diagnose |
| Externe PTT | Optionaler potentialfreier Taster zwischen GPIO53 (SDA am Grove-Port) und GND. Aktiv bei LOW mit internem Pull-up. VCC bleibt frei. |

Das eingebaute Mikrofon und der Lautsprecher werden im Halbduplexbetrieb genutzt. Während des lokalen Sendens pausiert die Wiedergabe. Die Pinbelegung für externe PTT ist in der [Konfigurationsanleitung](docs/Konfiguration.md) beschrieben. Weitere Gerätespezifikationen stehen auf der [M5Stack-Produktseite](https://docs.m5stack.com/en/products/sku/k145).

## Betriebsarten

- **SVXReflector V2.0** mit AUTH_KEY, Opus, Talkgroup-Auswahl, Monitoring, Sprecheranzeige, Last Heard und Clientliste. Standard-Talkgroup ist **2329**.
- **SVXLink RemoteTrx 2.8** mit bidirektionaler Opus-Sprachübertragung, PTT-Steuerung und DTMF über einen SVXLink-NetUplink.

Die Firmware bietet vier Verbindungsprofile, automatischen Reconnect, Touch-PTT, optionale externe PTT, einstellbaren Mikrofonpegel und Lautstärke, Akkuanzeige sowie HTTPS-OTA.

## Flash und OTA

- **USB-Erstflash:** `SAULink-Tab5-v0.1.0-merged.bin` ab Adresse `0x0000` schreiben.
- **OTA:** `SAULink-Tab5-v0.1.0-ota.bin` und den zugehörigen SHA-256-Wert verwenden.

Die BINs und Prüfsummen im Ordner `release/` eignen sich als Anhänge für die GitHub-Vorabversion `v0.1.0`.

## Dokumentation

| Dokument | Inhalt |
|---|---|
| [Windows-Flash-Anleitung](docs/Windows-Flash.md) | USB-Downloadmodus, Flash-Adressen und Prüfung |
| [Konfigurationsanleitung](docs/Konfiguration.md) | WLAN, Profile, Server, PTT, Talkgroups und OTA |
| [Build und Technik](docs/Build.md) | Reproduzierbarer Build, feste Bibliotheksversionen und Protokollquellen |
| [Prüfbericht](docs/Pruefbericht.md) | ESP32-P4-Build, Image-Prüfung und Softwaretests |
| [Hardwaretests](docs/Hardwaretests.md) | Ausstehende Prüfungen am Tab5 |
| [Versionshistorie](CHANGELOG.md) | Entwicklungsstand und Zielversion |

## Quellcode

| Modul | Aufgabe |
|---|---|
| `SAULink.ino` | Geräteinitialisierung, Profilwechsel, WLAN-Reconnect und PTT |
| `Ui.cpp` | LVGL-Dashboard, Touch, Einstellungen, DTMF und OTA-Dialog |
| `Link.cpp`, `ProtocolWire.h` | Verbindung, Framing, Authentifizierung und Protokollnachrichten |
| `Audio.cpp` | Mikrofon, Lautsprecher, Opus, Pegel und DTMF |
| `Config.cpp` | Eingabeprüfung und Speicherung der Profile in NVS |
| `Ota.cpp` | HTTPS-Download, SHA-256 und Wechsel der App-Partition |
| `tests/` | Linux-Integrationstests mit SVXReflector und RemoteTrx 24.02 |

## Entwicklungsstand

Der ESP32-P4-Build, die Image-Prüfung und die Protokolltests gegen SVXLink 24.02 sind bestanden. Die Geräteabnahme am physischen Tab5 steht vor der Zielversion **v1.0.0** aus.
