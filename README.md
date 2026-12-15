# SAULink Tab5 v0.2.6

SVXLink Austria Entwicklungs-Firmware für M5Stack Tab5 (ESP32-P4, 16 MiB Flash, 32 MiB PSRAM, 1280 × 720). Zielversion v1.0.0 folgt nach dem Geräte- und Abnahmetest.

Nach einer Anmeldung am Reflektor kann dieses Tab als RX/TX Device verwendet werden.

![SAULink Tab5 v0.2.5](docs/images/dashboard-v0.2.5.png)

![Dreispaltige Einstellungen in v0.2.6](docs/images/settings-v0.2.6.png)

*Dashboard und Einstellungen im Dunkelmodus (1280 × 720, Beispieldaten).*

![Empfang einer überwachten Talkgroup im Bildschirmschoner](docs/images/screensaver-monitor-v0.2.5.png)

## Installation

Das Firmwarepaket liegt im Ordner [release](release/).

| Datei | Einsatz |
|---|---|
| `SAULink-Tab5-v0.2.6-merged.bin` | Erstinstallation ab `0x0000`. Überschreibt vorhandene Einstellungen. |
| `SAULink-Tab5-v0.2.6-app.bin` | App-Update ab `0x10000` bei vorhandenem SAULink-Layout mit aktivem `app0`. Erhält gespeicherte Profile. |
| `SAULink-Flash.ps1` | Windows-Menü für Erstinstallation und Update. |
| `SHA256SUMS.txt` | Prüfsummen beider Firmwaredateien. |

## Dokumentation

| Dokument | Inhalt |
|---|---|
| [Windows-Flash-Anleitung](docs/Windows-Flash.md) | USB-Downloadmodus, Flash-Adressen und Prüfung |
| [Konfigurationsanleitung](docs/Konfiguration.md) | Profile, beide Serverarten, PTT, Monitoring und OTA |
| [Build und Technik](docs/Build.md) | Toolchain, Versionen, Protokollquellen und Host-Tests |
| [Prüfbericht](docs/Pruefbericht.md) | Build- und Softwaretest-Ergebnisse |
| [Hardwaretests](docs/Hardwaretests.md) | Ausstehender Geräte- und Abnahmeplan |
| [Versionshistorie](CHANGELOG.md) | Entwicklungsstand und Zielversion |

Die Firmware verwendet das originale SVXReflector-Protokoll **2.0**. Die zweite Betriebsart ist ein **RemoteTrx-2.8-Netzwerkclient -noch in Arbeit** für einen SVXLink-NetUplink. Er kann dessen Empfänger abhören und dessen Sender steuern.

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

![SAULink Tab5](docs/images/TAB5_1.png)

![SAULink Tab5](docs/images/TAB5_2.png)
*Mit einem 3D gedruckten Ständer passt es in jeden Shack oder auf den Küchentisch.:-)*
