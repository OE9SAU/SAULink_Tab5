# Konfiguration

## Profile und WLAN

Unter **Einstellungen** eines von vier Profilen wählen. WLAN-SSID, WLAN-Passwort, Serveradresse und Port eintragen. Das Tab5 verwendet das 2,4-GHz-WLAN des integrierten ESP32-C6. Für ein offenes WLAN kann das Passwort leer bleiben. Serveradresse als DNS-Name oder IPv4-Adresse eingeben, ohne Schema und Pfad.

Mit **Speichern und verbinden** wird das Profil aktiv. Ein Wechsel der Profilnummer im Einstellungsformular lädt den gespeicherten Inhalt und verwirft offene Änderungen im bisherigen Formular. Rufzeichen werden in Grossbuchstaben gespeichert. Light/Dark, Lautstärke, Mikrofonpegel und externe PTT gelten je Profil. Die ESP32-NVS speichert die Zugangsdaten lokal. Dieses Entwicklungsimage verwendet keine NVS-Verschlüsselung.

## SVXReflector V2

- **Reflector V2** wählen. Standardport `5300` für TCP und UDP verwenden oder den vom Betreiber genannten Port eintragen.
- Rufzeichen und den zugehörigen **AUTH_KEY** setzen. Der Server muss V2.0 zulassen und `OPUS` als Codec anbieten.
- **Talkgroup** steht anfangs auf **2329**. Monitoring nimmt eine kommaseparierte Liste von bis zu 32 TG-Nummern auf.
- Am Startbildschirm wechselt **Waehlen** die Talkgroup und speichert sie im Profil.
- Ist die gewählte Talkgroup ruhig, hört das Tab5 bei Aktivität automatisch auf einer überwachten TG mit. Die Anzeige nennt **Monitor RX** und deren TG-Nummer. PTT unterbricht das Mithören und baut die Verbindung auf der eingestellten TG neu auf. PTT dabei bis zur Anzeige SENDEN gedrückt halten. DTMF bleibt im Mithörbetrieb gesperrt. Nach Ende der Monitor-Aktivität kehrt das Gerät zur gewählten Talkgroup zurück, sofern keine weitere überwachte TG aktiv ist. Aktivität auf der gewählten Talkgroup hat Vorrang.
- **Audio OUT** und **Mic IN** zeigen jeweils 0 bis 100 Prozent. Audio OUT 100 % entspricht dem M5Unified-Treiberwert 255. Die Firmware verwendet 37,5 dB analogen ES7210-Gain, bis zu +6 dB digitalen Mikrofon-Boost und bis zu +12 dB digitalen Wiedergabeboost. Bei hohen Spitzen fällt die Anhebung geringer aus.

Minimales Beispiel für einen eigenen SVXReflector 24.02. Platzhalter an beiden Enden durch die vereinbarten Werte ersetzen.

```ini
[GLOBAL]
LISTEN_PORT=5300
CODECS=OPUS

[USERS]
MEINRUFZEICHEN=Tab5

[PASSWORDS]
Tab5=EIGENEN_AUTH_KEY_EINTRAGEN
```

## Stummschaltung und Uhrzeit

**Mute** schaltet den Lautsprecher stumm. **Ton einschalten** stellt den gewählten Audio-OUT-Pegel wieder her. PTT und Mikrofon bleiben verfügbar. Nach einem Neustart ist Mute aus.

**Last Heard** zeigt neben dem Rufzeichen die lokale Uhrzeit beim Empfang des Talker-Start-Ereignisses. Nach WLAN-Verbindung synchronisiert NTP die Uhr. Die Anzeige verwendet MEZ/MESZ mit automatischer Sommerzeit. Die laufende Uhr mit Datum steht unter der PTT-Taste auf Reglerhöhe. Einträge vor der Synchronisierung behalten `--:--:--`.

## SVXLink RemoteTrx

**RemoteTrx 2.8** wählen. Adresse, TCP-Port des **NetUplink** und dessen AUTH_KEY eintragen. Beim üblichen NetUplink-Beispiel ist der TCP-Port **5210**. Der Tab5 übernimmt die Client-Rolle und ersetzt die davon belegte SVXLink-NetRx/NetTx-Verbindung. Ein NetUplink aus SVXLink 24.02 erlaubt jeweils einen Client. Opus muss im RemoteTrx-Build verfügbar sein. Die Konfiguration des Uplinks und seiner RX-/TX-Kanäle liegt auf der Serverseite.

Im Modus RemoteTrx schaltet PTT den entfernten Sender. Die Empfangsanzeige übernimmt die Squelch-Aktivität. DTMF verwendet die native SendDtmf-Nachricht des Uplinks. Das Protokoll enthält keine Reflector-Teilnehmerliste, Talkgroup-Auswahl oder verlässliche Rufzeichenhistorie.

Beide historischen Protokolle authentifizieren per HMAC-SHA1-Challenge. Für den Transport ein vertrauenswürdiges Netz oder ein VPN nutzen. Sprachdaten und Steuerpakete werden unverschlüsselt übertragen.

## PTT und DTMF

- Im Hauptbildschirm **PTT halten**. Loslassen oder Verlassen der Tastenfläche beendet die Sendung. Eine Sendung endet nach höchstens 60 Sekunden. Zum erneuten Senden zuerst loslassen. Nach einem Verbindungsabbruch muss PTT erneut betätigt werden.
- Für externe PTT **Externe PTT** im Profil einschalten. Die Firmware erwartet einen potentialfreien Schliesser zwischen **GND und GPIO53** am Grove-Port (SDA, 3,3-V-Logik, interner Pull-up, aktiv-low). GND und GPIO53 anhand der Tab5-Pinbelegung identifizieren. Den VCC-Pin frei lassen. Der Port dient in dieser Konfiguration dem Taster.
- Unter **DTMF** stehen 16 Tasten zur Verfügung. Im Reflector-Modus sendet jede Ziffer einen 100-ms-Zweifrequenzton im Opus-Kanal der ausgewählten TG. Ob eine Gegenstelle daraus einen Steuerbefehl ableitet, hängt von deren DTMF-Decoder und Logik ab.
- Die Audio-Schnittstelle des Tab5 arbeitet in dieser Firmware halbduplex. Der Lautsprecher wird beim lokalen Senden pausiert.

## OTA

Die Datei `SAULink-Tab5-v0.1.3-app.bin` per HTTPS mit einem öffentlich vertrauenswürdigen TLS-Zertifikat und fester `Content-Length` bereitstellen. Im Menü **OTA** die direkte URL ohne Redirect und den zugehörigen SHA-256 aus `SHA256SUMS.txt` eintragen. Zeitabgleich via NTP und funktionierendes WLAN sind Voraussetzung.

Bei einem Fehler bleibt die aktive App ausgewählt. Nach erfolgreicher Prüfung wird die zweite App-Partition als Bootziel gesetzt und das Tab5 neu gestartet. NVS und Profile bleiben bei einem regulären App-OTA erhalten. Der neue Start wird nach Initialisierung von LVGL und Audio bestätigt. Verhalten des Bootloader-Rollbacks und der Wiederanlauf nach Stromverlust werden am Gerät geprüft.
