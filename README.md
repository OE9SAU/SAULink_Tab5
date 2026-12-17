# SAULink Tab5 v0.3.1

SVXLink Austria Entwicklungs-Firmware für M5Stack Tab5 (ESP32-P4, 16 MiB Flash, 32 MiB PSRAM, 1280 × 720) mit oder ohne Akku. Zielversion v1.0.0 folgt nach dem Geräte- und Abnahmetest.

Das Tab5 empfängt und sendet Sprache über einen SVXReflector V2. Die Firmware verwendet das integrierte Mikrofon und den Lautsprecher, LVGL für Anzeige und Touch sowie Opus mit 16 kHz Mono und übernimmt das 2,4-GHz-WLAN.

![Dashboard mit Clientanzahl und aktiver PTT-Taste](docs/images/dashboard-v0.2.9.png)

![Reiter Profile mit Reflector V2 und WLAN](docs/images/profile-v0.3.1.png)

![Reiter Tab5 mit PTT-Einstellung](docs/images/tab5-v0.2.10.png)

*Dashboard und Tab5-Einstellungen im Dunkelmodus (1280 × 720, Beispieldaten).*

![Empfang einer überwachten Talkgroup im Bildschirmschoner](docs/images/screensaver-monitor-v0.2.5.png)

## Installation

Für die Erstinstallation oder einen manuellen Download stehen die BIN-Dateien im GitHub-Release bereit. [SAULink Tab5 v0.3.1](https://github.com/OE9SAU/SAULink_Tab5/releases/tag/SAULink_Tab5_v0.3.1)
Danach kann einfach im Menü **OTA** die gewünschte FW-Version installiert werden. Die gespeicherten Einstellungen bleiben erhalten.

Der Ordner [release](release/) enthält außerdem das Windows-Flashmenü.

| Datei | Einsatz |
|---|---|
| `SAULink-Tab5-v0.3.1-merged.bin` | Erstinstallation ab `0x0000`. Überschreibt vorhandene Einstellungen. |
| `SAULink-Tab5-v0.3.1-app.bin` | App-Update ab `0x10000` bei vorhandenem SAULink-Layout mit aktivem `app0`. Erhält gespeicherte Profile. |
| `SAULink-Flash.ps1` | Windows-Script für Erstinstallation und Update. |
| `SHA256SUMS.txt` | SHA-256-Prüfsummen der veröffentlichten Firmwaredateien. |

## Tab5-Zugang beantragen

In **Einstellungen → Profile** dein OE-Rufzeichen eintragen und **Aktivierungscode** antippen. Auf der Reflektor-Website unter **New User Request** den Verwendungszweck **T5 – SAULink Tab5** auswählen. Dort das Rufzeichen (z. B. `OE0XXX`) und den vierstelligen Code aus dem Dialog eingeben. Nach der Freigabe erhältst du den `AUTH_KEY` wie gewohnt per E-Mail.

![Aktivierungscode-Dialog mit Beispieldaten](docs/images/activation-v0.3.1.png)
*Beispielanzeige mit dem fiktiven Rufzeichen `OE0DEMO` und dem Platzhaltercode `1234`.*

## Dokumentation

| Dokument | Inhalt |
|---|---|
| [Windows-Flash-Anleitung](docs/Windows-Flash.md) | USB-Downloadmodus, Flash-Adressen und Prüfung |
| [Konfigurationsanleitung](docs/Konfiguration.md) | Profile, Tab5-Anmeldung, PTT, Monitoring und OTA |
| [Build und Technik](docs/Build.md) | Toolchain, Versionen, Protokollquellen und Host-Tests |
| [Prüfbericht](docs/Pruefbericht.md) | Build- und Softwaretest-Ergebnisse |
| [Hardwaretests](docs/Hardwaretests.md) | Ausstehender Geräte- und Abnahmeplan |
| [Versionshistorie](CHANGELOG.md) | Änderungen je Version |
| [Dashboard in WSL2](docs/WSL-Dashboard.md) | LVGL-Oberfläche mit Beispieldaten |
| [WLAN-Test am Tab5](docs/WLAN-Test.md) | Verbindungsprüfung und serielles Log |
| [Bildschirmschoner](docs/Bildschirmschoner-Entwurf.md) | Aktuelles Verhalten und frühere Entwürfe |


## Quellcode

| Modul | Aufgabe |
|---|---|
| `SAULink.ino` | Geräteinitialisierung, Profilwechsel, WLAN-Reconnect, PTT und Hauptschleife |
| `Ui.cpp` | LVGL-Anzeige, Touch, Einstellungen, Aktivierungscode, DTMF und OTA-Dialog |
| `Link.cpp`, `ProtocolWire.h` | Verbindung, Framing, Authentifizierung, Audio- und Steuernachrichten |
| `Audio.cpp` | M5Unified-Mikrofon und -Lautsprecher, Opus, Pegel und DTMF |
| `Config.cpp` | Eingabeprüfung und Speicherung von vier Profilen in NVS |
| `Ota.cpp` | HTTPS-Download, SHA-256, zweite App-Partition und Startvalidierung |
| `tests/` | Linux-Integrationstest gegen unveränderte SVXLink-Dienste der Version 24.02 |

Im Build werden die exakt referenzierten Upstream-Quellen bezogen. Ihre jeweiligen Lizenztexte liegen in den Downstream-Checkouts. SVXLink wird für den Protokollvergleich und die Host-Tests separat ausgeführt.



![SAULink Tab5](docs/images/TAB5_1.png)
*Mit einem 3D gedruckten Ständer passt es in jeden Shack oder auf den Küchentisch.:-)*
