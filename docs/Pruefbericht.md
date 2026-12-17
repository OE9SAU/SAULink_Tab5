# Prüfbericht · SAULink Tab5

## Aktueller Stand v0.3.2

- **ESP32-P4-Build:** Arduino-ESP32 3.3.2, 2.241.746 Bytes Programmspeicher, 69.712 Bytes statische globale Daten.
- **WLAN-Logik:** Simulierter WLAN-Treiber prüfte Start ohne Verbindung, Wiederholungsversuch, Scan bei bestehender Verbindung und Wiederherstellung des automatischen Reconnects nach Erfolg und Fehler.
- **OTA-Paket:** App-Header, SHA-256, Versionsvergleich, App-Offset und unveränderte Partitionstabelle gegenüber v0.3.1 geprüft.
- **Hardware:** WLAN-Suche ohne aktive Verbindung und OTA-Installation am Tab5 stehen zum Test aus.

## v0.3.1

| Prüfung | Ergebnis |
|---|---|
| ESP32-P4-Build | Bestanden mit Arduino-ESP32 3.3.2. Programmspeicher 2.241.458 von 6.553.600 Bytes, statische globale Daten 69.704 Bytes. |
| App und Erstinstallationsimage | ESP32-P4-App-Image, App-Offset `0x10000`, 16-MiB-Gesamtimage, SHA-256 und unveränderte Partitionstabelle gegen v0.3.0 geprüft. |
| OTA | Versionsvergleich von v0.3.0 zu v0.3.1 und Auswertung des SHA-256-Eintrags mit der Firmware-Logik geprüft. |
| Desktop-Oberfläche | Gleiche Breite der acht Reflector-Felder, fehlerhaftes Rufzeichen, Anzeigen und Schliessen des Dialogs sowie WLAN-Suche und PTT geprüft. |
| SVXLink 24.02 | Host-Integrationstests für Reflector V2 und RemoteTrx 2.8 bestanden. |
| Webformular | Sieben Fälle für Rufzeichen, Codeprüfung und Übergabe an einen Datenbank-Ersatz bestanden. |
| Ausstehend | Update und Aktivierungscode am Tab5 sowie Anmeldung und Telegram-Versand am Live-Webserver. |

## v0.2.8

| Prüfung | Ergebnis |
|---|---|
| ESP32-P4-Build | Bestanden mit Arduino-ESP32 3.3.2. Programmspeicher 2.226.010 von 6.553.600 Bytes, statische globale Daten 69.600 Bytes. |
| App und Erstinstallationsimage | App-Offset `0x10000`, 16-MiB-Gesamtimage und unveränderte Partitionstabelle gegen v0.2.7 geprüft. Beide veröffentlichten Downloads stimmen mit ihren SHA-256-Einträgen überein. |
| OTA-Auswahl | Release-Tag `SAULink_Tab5_v0.2.8`, Versionsvergleich mit v0.2.7 sowie der SHA-256-Eintrag der App wurden geprüft. |
| Desktop-Oberfläche | Anzeige des vollen Batteriesymbols mit USB-Text geprüft. |
| Tab5 und Reflector | Speichern bei laufender Verbindung, Profilwechsel und Reflector-V2-NodeInfo am Gerät bestätigt. |
| Offener Akkutest | Batteriesymbol und Prozentwert mit eingesetztem Akku im Akkubetrieb und beim Laden prüfen. |

Der [Geräteabnahmeplan](Hardwaretests.md) enthält die Einzelprüfungen.

## Frühere Prüfstände

Die folgenden Abschnitte dokumentieren die Ergebnisse zum jeweiligen Entwicklungsstand.

### v0.1.5 · 9. Dezember 2026

| Prüfung | Ergebnis |
|---|---|
| ESP32-P4-Compile und Link | Bestanden mit Arduino CLI 1.3.1, Arduino-ESP32 3.3.2, RISC-V-Toolchain 14.2.0 und ESP-IDF v5.5.1-255-g07e9bf4970. Alle eingebundenen Firmwarebibliotheken wurden für das M5Tab5-Ziel übersetzt und gelinkt. |
| Grösse | Sketch laut Build 1.978.360 Bytes (29 %). Statische globale Variablen 53.736 Bytes. |
| Firmware-Image | Esptool 5.1.0 erkennt Bootloader und App als ESP32-P4 und validiert beide Checksummen und Image-Hashes. Das 16-MiB-Image enthält bytegleich Bootloader bei 0x2000, Partitionstabelle bei 0x8000, OTA-Metadaten bei 0xE000 und App bei 0x10000. |
| Reflector-Protokoll | Bestanden gegen SVXReflector 24.02. HMAC-Authentifizierung und Ablehnung eines falschen Schlüssels, UDP-Anmeldung, Monitor-Ereignis auf nicht ausgewählter TG, Talkgroup-Wechsel, Opus-Empfang, Sprecher und Last Heard, Audio-Flush, Clientwechsel und Wiederverbindung. |
| RemoteTrx | Bestanden gegen RemoteTrx 24.02. Versionsabgleich 2.8, Challenge, Opus in beide Richtungen über zwei lokale UDP-PCM-Anschlüsse, Sendersteuerung und DTMF-Nachricht an den Dienst. |
| Opus 1.5.2 | 5/5 Upstream-Host-Tests im früheren Entwicklungsstand bestanden. Decode, Padding, API, Encode, Extensions. |
| Dashboard-Uhr | Desktop-Test für Datumsformat, Reglerhöhe, Minutenanzeige und Rechtsausrichtung bestanden. |
| Sendedauer | Host-Test gegen SVXReflector 24.02 mit Start- und Stop-Ereignis bestanden. |
| Archivprüfung | Quellcode-ZIP per CRC gelesen und Download-Dateien mit SHA-256 erfasst. |

Die POSIX-Testadapter führen den produktiven Protokollcode aus. Die Gegenstellen sind SVXLink-Dienste mit lokalem Testprofil. Die Tests schicken kein Audio über einen Funksender.

Die Laufzeitprüfung auf dem Tab5, insbesondere für DSI/Touch, I²S-Audio, ESP-Hosted-WLAN, Akku und OTA-Rollback, ist offen. Das Image wurde in dieser Umgebung ohne angeschlossenes Tab5 für den Windows-Flash vorbereitet. Siehe [Hardwaretests](Hardwaretests.md).

### v0.2.3

ESP32-P4-Build mit Arduino-ESP32 3.3.2 erfolgreich. Die App passt in den vorhandenen OTA-Slot. Partitionstabelle und App-Offset wurden gegen v0.2.2 geprüft.

Der LVGL-Desktop-Test prüfte das Dropdown, alle drei Varianten, die Wartezeit, Aufwecken und DTMF-Bedienung. Die Protokolltests gegen SVXReflector V2 und RemoteTrx 2.8 liefen erfolgreich.

Die Geräteprüfung von Bildschirmschoner, Touch, NVS und OTA ist offen.

### v0.2.4

ESP32-P4-Build mit Arduino-ESP32 3.3.2 erfolgreich. Die App passt in den vorhandenen OTA-Slot. Partitionstabelle und App-Offset wurden gegen v0.2.3 geprüft.

Der LVGL-Desktop-Test prüfte die Drehungsauswahl, den Helligkeitsregler, die große Uhr in beiden Schoneransichten, RX, Monitor-RX und die Rückkehr zum Verbindungsstatus. Die Protokolltests gegen SVXReflector V2 und RemoteTrx 2.8 liefen erfolgreich.

Die Geräteprüfung von Bildschirmschoner, Touch, NVS und OTA ist offen.

### v0.2.5

ESP32-P4-Build mit Arduino-ESP32 3.3.2 erfolgreich. Die App passt in den vorhandenen OTA-Slot. Partitionstabelle und App-Offset wurden gegen v0.2.4 geprüft.

Der LVGL-Desktop-Test prüfte die WLAN-Adressanzeige bei Verbindungswechsel, die Lautsprechersymbole und den Helligkeitsregler. Die Kennlinie wurde auf streng monotonen Verlauf und ihre Eckwerte geprüft. Die Protokolltests gegen SVXReflector V2 und RemoteTrx 2.8 liefen erfolgreich.

Die Geräteprüfung von Bildschirmschoner, Touch, NVS und OTA ist offen.

### v0.2.6

ESP32-P4-Build mit Arduino-ESP32 3.3.2 erfolgreich. Die App passt in den vorhandenen OTA-Slot. Partitionstabelle und App-Offset wurden gegen v0.2.5 geprüft.

Der LVGL-Desktop-Test und die Protokolltests gegen SVXReflector V2 und RemoteTrx 2.8 liefen erfolgreich. Ein HTTP-Test gegen SvxReflector 24.02 bestätigte die NodeInfo-Felder in /status und die Aktualisierung der Beschreibung bei laufender Sitzung.

Die Geräteprüfung von Bildschirmschoner, Touch, NVS und OTA ist offen.

### v0.2.7

ESP32-P4-Build mit Arduino-ESP32 3.3.2 erfolgreich. Die App passt in den vorhandenen OTA-Slot. Partitionstabelle und App-Offset wurden gegen v0.2.6 geprüft.

Der LVGL-Desktop-Test und die Protokolltests gegen SVXReflector V2 und RemoteTrx 2.8 liefen erfolgreich. Der HTTP-Test bestätigte swVer ohne führendes v. Simulierte Akku-Messreihen deckten stabile Spannung, Spannungssprünge und die Wiedererkennung eines Akkus ab.

Die Prüfung der Akkuanzeige am Tab5 und der Darstellung im lokalen Reflector-Dashboard ist offen.

## v0.2.9

ESP32-P4-Build mit Arduino-ESP32 3.3.2 erfolgreich. Die App passt in den vorhandenen OTA-Slot. Partitionstabelle und App-Offset wurden gegen v0.2.8 geprüft.

Desktop-Tests bestätigten die drei Registerkarten, PTT halten und umschalten sowie die Clientanzahl für verbundene, leere und getrennte Listen. Reflector V2 und RemoteTrx bestanden die Protokolltests.

Die Geräteprüfung für PTT-Umschalten und die Akkuanzeige mit eingesetztem Akku steht aus.

## v0.2.10

ESP32-P4-Build mit Arduino-ESP32 3.3.2 erfolgreich. Die App passt in den vorhandenen OTA-Slot. Partitionstabelle und App-Offset wurden gegen v0.2.9 geprüft.

Der Desktop-Test bestätigte beide Registerkarten, die gemeinsame Anzeige von Reflector und WLAN sowie die Übernahme von Änderungen nach einem Reiterwechsel.

Die Geräteprüfung für PTT-Umschalten und die Akkuanzeige mit eingesetztem Akku steht aus.

## v0.3.0

ESP32-P4-Build mit Arduino-ESP32 3.3.2 erfolgreich. Die App passt in den vorhandenen OTA-Slot. Partitionstabelle und App-Offset wurden gegen v0.2.10 geprüft.

Der Desktop-Test mit Beispielnetzen bestätigte Netzwerkliste, Passworteingabe, Abbrechen, offenes WLAN und Speichern des Profils.

Die WLAN-Suche mit echten Netzen in v0.3.0 wurde vom Nutzer am Tab5 erfolgreich geprüft.
