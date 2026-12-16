# Flash-Anleitung für Windows

Benötigt werden ein **M5Stack Tab5 mit 16 MiB Flash**, ein USB-C-Datenkabel, Python 3 und PowerShell. Der Erstflash mit dem zusammengeführten Image überschreibt die bisherige ESP32-P4-Firmware samt Partitionstabelle, OTA-Metadaten und NVS. Vorhandene Einstellungen und Dateien sichern. Der ESP32-C6-WLAN-Koprozessor behält seine Firmware.

Bei installiertem SAULink ist **OTA → GitHub-Versionen → v0.2.10** der reguläre Updateweg. Für die USB-Installation gibt es die BIN-Dateien im Release und das Flashmenü im getaggten Quellarchiv. [GitHub-Release v0.2.10](https://github.com/OE9SAU/SAULink_Tab5/releases/tag/SAULink_Tab5_v0.2.10)

## Flashmenü

Das GitHub-Quellarchiv entpacken und PowerShell in dessen Ordner `release` öffnen. Das Skript und die BIN-Dateien müssen im selben Ordner liegen. Den seriellen Monitor schließen und Esptool installieren, falls es noch fehlt.

```powershell
py -m pip install esptool==5.1.0
powershell -NoProfile -ExecutionPolicy Bypass -File .\SAULink-Flash.ps1
```

- **1 · Erstinstallation** schreibt das vollständige Image ab `0x0000`. Vorher fragt das Menü nach `LOESCHEN`.
- **2 · App-Update** schreibt die App-BIN ab `0x10000` und erhält die Einstellungen. Voraussetzung sind das vorhandene SAULink-Flashlayout und ein aktiver Slot `app0`. Wenn du zuletzt per OTA aktualisiert hast und der aktive Slot unklar ist, nutze für das Update die OTA-Funktion.
- **Enter** bricht ab.

## 1. Esptool installieren und Dateien prüfen

PowerShell im Ordner mit der BIN und `SHA256SUMS.txt` öffnen.

```powershell
py -m pip install esptool==5.1.0
Get-FileHash -Algorithm SHA256 .\SAULink-Tab5-v0.2.10-merged.bin
```

Den Hash mit `SHA256SUMS.txt` vergleichen. Für vorbefüllte Profile wäre ein separates Provisioning nötig. Das Release-Image verwendet leere WLAN- und Zugangsdaten.

## 2. Downloadmodus und Flash

1. Tab5 mit dem PC verbinden. Die Power-Taste halten, bis die grüne LED blinkt, dann loslassen.
2. Im Windows-Geräte-Manager den COM-Port des USB-Serial/JTAG-Geräts nachsehen. Im Beispiel steht er auf `COM7`.
3. Chip erkennen und das zusammengeführte Image ab Adresse **0x0** schreiben.

```powershell
py -m esptool --chip esp32p4 --port COM7 flash-id
py -m esptool --chip esp32p4 --port COM7 --baud 460800 write-flash 0x0 .\SAULink-Tab5-v0.2.10-merged.bin
```

Falls die Übertragung bei 460800 Baud Fehler meldet, mit `--baud 115200` wiederholen. Nach erfolgreicher Überprüfung durch Esptool das Tab5 neu starten, falls es im Downloadmodus bleibt. Im Hauptbildschirm erscheint **Profil konfigurieren**. Anweisungen des Herstellers zum Downloadmodus stehen auf der Produktseite. [M5Stack Tab5](https://docs.m5stack.com/en/products/sku/k145)

## Flash-Layout

| Adresse | Komponente |
|---|---|
| `0x0000` | Startadresse für das zusammengeführte Image |
| `0x2000` | ESP32-P4-Bootloader |
| `0x8000` | Partitionstabelle |
| `0x9000` | NVS mit WLAN- und Verbindungsprofilen |
| `0xE000` | Initiale OTA-Metadaten |
| `0x10000` | App 0 beim Erstflash |

Die App-BIN aus dem Paket ist zusätzlich für den eingebauten OTA-Dialog geeignet, wenn sie gemäß der Konfigurationsanleitung per HTTPS bereitgestellt wird.

## App-Test mit vorhandenen Profilen

Bei bereits installiertem SAULink-Flashlayout und aktivem Slot app0 kann eine ausgewiesene Test-App als einzelne BIN nach `0x10000` geschrieben werden. Das erhält NVS und Einstellungen. Für reguläre Updates erhält auch die OTA-Funktion die Profile. Das zusammengeführte 16-MiB-Image ist für den Erstflash vorgesehen und überschreibt die NVS-Partition.
