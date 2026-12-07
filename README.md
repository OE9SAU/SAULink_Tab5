# SAULink Tab5 v0.1.0

![SAULink Tab5 Dashboard im Dark Mode](docs/images/dashboard-dark.png)

*Dashboard-Vorschau anhand des LVGL-Layouts mit Beispielwerten.*

## GitHub-Upload

Den entpackten Projektinhalt ins Repository übernehmen. Die Dateien unter `release/`
können als Anhänge zur GitHub-Pre-release `v0.1.0` hochgeladen werden.
Das zusammengeführte Image wird ab `0x0000` geschrieben.

Entwicklungs-Firmware für M5Stack Tab5 (ESP32-P4, 16 MiB Flash, PSRAM, 1280 × 720). Zielversion v1.0.0 folgt nach dem Geräte- und Abnahmetest.

| Dokument | Inhalt |
|---|---|
| [Windows-Flash-Anleitung](docs/Windows-Flash.md) | USB-Downloadmodus, Flash-Adressen und Prüfung |
| [Konfigurationsanleitung](docs/Konfiguration.md) | Profile, beide Serverarten, PTT, Monitoring und OTA |
| [Build und Technik](docs/Build.md) | Toolchain, Versionen, Protokollquellen und Host-Tests |
| [Prüfbericht](docs/Pruefbericht.md) | Build- und Softwaretest-Ergebnisse |
| [Hardwaretests](docs/Hardwaretests.md) | Ausstehender Geräte- und Abnahmeplan |
| [Versionshistorie](CHANGELOG.md) | Entwicklungsstand und Zielversion |

Die Firmware verwendet das originale SVXReflector-Protokoll **2.0**. Die zweite Betriebsart ist ein **RemoteTrx-2.8-Netzwerkclient** für einen SVXLink-NetUplink. Er kann dessen Empfänger abhören und dessen Sender steuern.

## Quellcode

| Modul | Aufgabe |
|---|---|
| `SAULink.ino` | Geräteinitialisierung, Profilwechsel, WLAN-Reconnect, PTT und Hauptschleife |
| `Ui.cpp` | LVGL-Anzeige, Touch, Einstellungen, DTMF und OTA-Dialog |
| `Link.cpp`, `ProtocolWire.h` | Verbindung, Framing, Authentifizierung, Audio- und Steuernachrichten |
| `Audio.cpp` | M5Unified-Mikrofon und -Lautsprecher, Opus, Pegel und DTMF |
| `Config.cpp` | Eingabeprüfung und Speicherung von vier Profilen in NVS |
| `Ota.cpp` | HTTPS-Download, SHA-256, zweite App-Partition und Startvalidierung |
| `tests/` | Linux-Integrationstest gegen unveränderte SVXLink-Dienste der Version 24.02 |

Im Build werden die exakt referenzierten Upstream-Quellen bezogen. Ihre jeweiligen Lizenztexte liegen in den Downstream-Checkouts. SVXLink wird für den Protokollvergleich und die Host-Tests separat ausgeführt.
