# Build und Quellen

## Warum Arduino-ESP32

Arduino-ESP32 **3.3.2** basiert auf dem mitgelieferten ESP-IDF-5.5-SDK und hat ein eigenes ESP32-P4-Boardprofil für M5Tab5. Dieses Profil hinterlegt die SDIO-Pins des ESP32-C6, das 16-MiB-Flashlayout, PSRAM und die DSI-fähige P4-Toolchain. Das erlaubt die direkte Nutzung der M5Unified-/M5GFX-Treiber sowie der IDF-OTA- und TLS-APIs. Das offizielle M5Tab5-UserDemo verwendet ESP-IDF 5.4.2. Für dieses Projekt bietet die Arduino-Variante kürzere Integrationswege für Audio und Power-Management.

| Abhängigkeit | Pin | Einstieg |
|---|---|---|
| Arduino CLI | 1.3.1 | [Release](https://github.com/arduino/arduino-cli/releases/tag/v1.3.1) |
| Arduino-ESP32 | 3.3.2 | [Tab5-Variante](https://github.com/espressif/arduino-esp32/tree/3.3.2/variants/m5stack_tab5) |
| M5Tab5 UserDemo, analysiert | `fe8aa051beb9385468f7e46b909e764169df3f7a` | [BSP](https://github.com/m5stack/M5Tab5-UserDemo/tree/fe8aa051beb9385468f7e46b909e764169df3f7a/platforms/tab5) |
| M5Unified | 0.2.29, `44952cb8e4ac88bf04ad23b9dfd6f4b05c788348` | [Gerätetreiber](https://github.com/m5stack/M5Unified/tree/0.2.29) |
| M5GFX | 0.2.36, `7cb26b44ab31bb41a0a597196dd2c6d868869a21` | [DSI-Display und Touch](https://github.com/m5stack/M5GFX/tree/0.2.36) |
| LVGL | 9.3.0, `c033a98afddd65aaafeebea625382a94020fe4a7` | [Upstream-Quellen](https://github.com/lvgl/lvgl/tree/v9.3.0) |
| Opus | 1.5.2, `ddbe48383984d56acd9e1ab6a090c54ca6b735a6` | [Upstream-Quellen](https://github.com/xiph/opus/tree/v1.5.2) |
| SVXLink Referenz | 24.02, `12c9d9b6378ebcc33418d21375485685fc2c89df` | [Referenzstand](https://github.com/sm0svx/svxlink/tree/24.02) |

M5GFX enthält Tab5-Pfade für ILI9881C, ST7121 und ST7123. M5Unified konfiguriert die internen Audio- und Power-Komponenten. Die portable C-Implementierung von Opus baut für RISC-V ohne architekturspezifische Intrinsics. LVGL zeichnet RGB565 in einen 8-Zeilen-Puffer im internen RAM. Die Hardwaretestliste beschreibt die ausstehende Laufzeitprüfung der eingebundenen Treiber.

## Reproduzierbarer Build unter Linux oder WSL

Git, Bash, Python 3 und Arduino CLI 1.3.1 installieren. Für den veröffentlichten Stand den Quellcode von Tag `SAULink_Tab5_v0.2.8` verwenden. Der Projektpfad und der Abhängigkeitspfad sollen wegen der Arduino-Compilerparameter keine Leerzeichen enthalten.

```bash
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.3.2 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
bash tools/build.sh --jobs 3
```

Im entpackten Quellordner ausführen. Buildziel ist `esp32:esp32:m5stack_tab5:USBMode=hwcdc,CDCOnBoot=cdc`. Das Skript prüft die ausgecheckten Bibliotheks-Commits und leitet die Arduino-Opus-Bibliothek aus den offiziellen Quellenlisten ab. Es verwendet standardmässig `.deps/` für die Bibliotheken und `build/` für Binärdateien. Mit `ARDUINO_CLI`, `SAULINK_DEPS` und `SAULINK_BUILD` können diese Pfade überschrieben werden. Zeitstempel der Toolchain können Build-Hashes beeinflussen.

`build/SAULink.ino.merged.bin` ist das vollständige Flash-Image. `build/SAULink.ino.bin` ist das OTA-App-Image. `build/partitions.csv` und das generierte ELF dienen zur Diagnose.

## Abgleich mit SVXLink

- Reflector V2.0 verwendet 32-Bit-TCP-Längen in Netzwerk-Byteordnung und 16-Bit-Nachrichtentypen. Strings, Arrays und Sets haben 16-Bit-Anzahlfelder. Nach Authentifizierung und ServerInfo registriert ein UDP-Heartbeat die Gegenstelle. UDP verwendet Typ, Client-ID und Sequenznummer mit je 16 Bit. Talkgroup-Auswahl, Monitor-Set, Sprecher- sowie Client-Ereignisse folgen der V2-Definition. [ReflectorMsg.h](https://github.com/sm0svx/svxlink/blob/24.02/src/svxlink/reflector/ReflectorMsg.h) · [AsyncFramedTcpConnection.cpp](https://github.com/sm0svx/svxlink/blob/24.02/src/async/core/AsyncFramedTcpConnection.cpp) · [Reflector.cpp](https://github.com/sm0svx/svxlink/blob/24.02/src/svxlink/reflector/Reflector.cpp)
- RemoteTrx 2.8 verwendet gepackte Little-Endian-Felder. Der Server sendet Version und Auth-Challenge. Der Client wählt OPUS für RX und TX. Er verwendet Transmitter-Steuerung und Flush gemäss NetTrx und übergibt DTMF per SendDtmf. [NetTrxMsg.h](https://github.com/sm0svx/svxlink/blob/24.02/src/svxlink/trx/NetTrxMsg.h) · [NetUplink.cpp](https://github.com/sm0svx/svxlink/blob/24.02/src/svxlink/remotetrx/NetUplink.cpp)
- Opus läuft mono mit 16 kHz und 20-ms-Sendeframes. Die Clientdaten sind rohe Opus-Pakete wie bei `AsyncAudioEncoderOpus`. [AudioEncoderOpus](https://github.com/sm0svx/svxlink/blob/24.02/src/async/audio/AsyncAudioEncoderOpus.cpp)

## Host-Test ausführen

Unter Linux werden ein C++17-Compiler, `pkg-config`, `libopus-dev`, `libssl-dev`, SVXReflector 24.02 und RemoteTrx 24.02 benötigt. Die Tests starten die Originalserver auf Testports und verwenden die Firmware-Klasse `Link` mit POSIX-Sockets als Ersatz für Arduino-Transportadapter. Opus und HMAC sind echte Bibliotheksaufrufe. Testports 15300 TCP/UDP und 15210–15212 müssen frei sein. Die Server nur im isolierten Testnetz starten.

```bash
bash tests/run-host.sh
```

Der Host-Test prüft Reflector-Anmeldung, UDP-Registrierung, Monitoring, TG-Wechsel, Opus-Weiterleitung, Last Heard, Flush und Client-Liste. RemoteTrx wird mittels UDP-PCM-Geräten ohne Funkgerät in beiden Audio-Richtungen geprüft. Die Tests prüfen getrennt von der Zielplattform und benutzen keine M5-Hardware.

Der ESP32-P4-Build von v0.2.8 meldet 2.226.010 Bytes Programmspeicher und 69.600 Bytes statische globale Daten. Die App passt in den OTA-Slot mit 6.553.600 Bytes. Der [Prüfbericht](Pruefbericht.md) dokumentiert die Abnahmegrenzen.
