# SAULink Tab5 v0.1.5

Entwicklungs-Firmware für M5Stack Tab5 (ESP32-P4, 16 MiB Flash, 32 MiB PSRAM, 1280 × 720). Zielversion v1.0.0 folgt nach dem Geräte- und Abnahmetest.

![SAULink Tab5 v0.1.3 mit Last Heard, Mute und Uhrzeit](docs/images/dashboard-v0.1.3.png)

*Screenshot der LVGL-Desktop-Demo v0.1.3 im Dunkelmodus (1280 × 720, Beispieldaten).*

## Installation und Version v0.1.5

Die **Mute**-Taste schaltet die Wiedergabe stumm. **Last Heard** zeigt den Beginn einer empfangenen Aussendung in MEZ/MESZ. Datum und Uhrzeit stehen zusätzlich auf Höhe der Schieberegler unter PTT.

Das Firmwarepaket liegt im Ordner [release](release/).

| Datei | Einsatz |
|---|---|
| `SAULink-Tab5-v0.1.5-merged.bin` | Erstinstallation ab `0x0000`. Überschreibt vorhandene Einstellungen. |
| `SAULink-Tab5-v0.1.5-app.bin` | App-Update ab `0x10000` bei vorhandenem SAULink-Layout mit aktivem `app0`. Erhält gespeicherte Profile. |
| `SAULink-Flash.ps1` | Windows-Menü für Erstinstallation und Update. |
| `SHA256SUMS.txt` | Prüfsummen beider Firmwaredateien. |

Das Audioprofil verwendet 37,5 dB analogen Gain am ES7210, bis zu +6 dB digitalen Mic-Boost und bis zu +12 dB für Audio OUT mit Spitzenbegrenzung. Das Gerät nutzt zwei interne Mikrofone, den ES8388 für die Wiedergabe, einen 1-W-Lautsprecher (8 Ω) und 2,4-GHz-WLAN über den ESP32-C6. [M5Stack Tab5](https://docs.m5stack.com/en/core/Tab5)

Seit v0.1.5 lassen sich Display und Touch um 180° drehen. Last Heard zeigt die Sendedauer. Die Dashboard-Uhr steht weiter rechts und zeigt keine Sekunden. Das OTA-Menü kann neuere GitHub-Releases installieren.

## Dokumentation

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
