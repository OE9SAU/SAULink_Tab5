# Flash-Anleitung für Windows

Benötigt werden ein **M5Stack Tab5 mit 16 MiB Flash**, ein USB-C-Datenkabel, Python 3 und PowerShell. Der Erstflash mit dem zusammengeführten Image überschreibt die bisherige ESP32-P4-Firmware samt Partitionstabelle, OTA-Metadaten und NVS. Vorhandene Einstellungen und Dateien sichern. Der ESP32-C6-WLAN-Koprozessor behält seine Firmware.

## 1. Esptool installieren und Dateien prüfen

PowerShell im entpackten Release-Verzeichnis öffnen.

```powershell
py -m pip install esptool==5.1.0
Get-FileHash -Algorithm SHA256 .\SAULink-Tab5-v0.1.0-merged.bin
```

Den Hash mit `SHA256SUMS.txt` vergleichen. Für vorbefüllte Profile wäre ein separates Provisioning nötig. Das Release-Image verwendet leere WLAN- und Zugangsdaten.

## 2. Downloadmodus und Flash

1. Tab5 mit dem PC verbinden. Die Power-Taste halten, bis die grüne LED blinkt, dann loslassen.
2. Im Windows-Geräte-Manager den COM-Port des USB-Serial/JTAG-Geräts nachsehen. Im Beispiel steht er auf `COM7`.
3. Chip erkennen und das zusammengeführte Image ab Adresse **0x0** schreiben.

```powershell
py -m esptool --chip esp32p4 --port COM7 flash-id
py -m esptool --chip esp32p4 --port COM7 --baud 460800 write-flash 0x0 .\SAULink-Tab5-v0.1.0-merged.bin
```

Falls die Übertragung bei 460800 Baud Fehler meldet, mit `--baud 115200` wiederholen. Nach erfolgreicher Überprüfung durch Esptool das Tab5 neu starten, falls es im Downloadmodus bleibt. Im Hauptbildschirm erscheint **Profil konfigurieren**. Anweisungen des Herstellers zum Downloadmodus stehen auf der Produktseite. [M5Stack Tab5](https://docs.m5stack.com/en/products/sku/k145)

## Flash-Layout

| Adresse | Komponente |
|---|---|
| `0x0000` | Startadresse für das zusammengeführte Image |
| `0x2000` | ESP32-P4-Bootloader |
| `0x8000` | Partitionstabelle |
| `0xE000` | Initiale OTA-Metadaten |
| `0x10000` | App 0 beim Erstflash |

Die separate Datei `SAULink-Tab5-v0.1.0-ota.bin` ist für den eingebauten OTA-Dialog vorgesehen. Beim USB-Erstflash das zusammengeführte Image verwenden.
