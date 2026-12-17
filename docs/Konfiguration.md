# Konfiguration

## Profile und WLAN

Unter **Einstellungen → Profile** eines von vier Profilen wählen. Links stehen die Reflector-Daten. Rechts stehen WLAN-SSID, Passwort und die lokale IPv4-Adresse. WLAN-SSID, WLAN-Passwort, Serveradresse und Port eintragen. Das Tab5 verwendet das 2,4-GHz-WLAN des integrierten ESP32-C6. Für ein offenes WLAN kann das Passwort leer bleiben. Serveradresse als DNS-Name oder IPv4-Adresse eingeben, ohne Schema und Pfad.

Mit **Speichern** wird das Profil aktiv. Ein Wechsel der Profilnummer im Einstellungsformular lädt den gespeicherten Inhalt und verwirft offene Änderungen im bisherigen Formular. Rufzeichen werden in Grossbuchstaben gespeichert. Light/Dark, Lautstärke, Mikrofonpegel und externe PTT gelten je Profil. Die ESP32-NVS speichert die Zugangsdaten lokal. Dieses Entwicklungsimage verwendet keine NVS-Verschlüsselung.

### WLAN suchen

1. Im Reiter **Profile** oben rechts auf **WLAN suchen** tippen. Die Liste zeigt SSID, Verschlüsselung und Signalstärke in dBm.
2. Das gewünschte Netz antippen. Bei einem geschützten Netz das Passwort eingeben und mit **OK** in das Formular übernehmen. Bei einem offenen Netz übernimmt die Firmware die SSID direkt und leert das Passwortfeld.
3. In der Profilübersicht **Speichern** antippen. Dadurch werden WLAN- und Reflector-Einstellungen zusammen gespeichert. Geänderte WLAN-Daten lösen eine neue Verbindung aus.

Bis zum Speichern zeigt der Verbindungsstatus die aktuelle Geräteverbindung. **Abbrechen** schließt die Suche oder Passworteingabe und verwirft deren Auswahl.

## SVXReflector V2

- **Reflector V2** wählen. Standardport `5300` für TCP und UDP verwenden oder den vom Betreiber genannten Port eintragen.
- Rufzeichen und den zugehörigen **AUTH_KEY** setzen. Der Server muss V2.0 zulassen und `OPUS` als Codec anbieten.
- **Talkgroup** steht anfangs auf **2329**. Monitoring nimmt eine kommaseparierte Liste von bis zu 32 TG-Nummern auf.
- Am Startbildschirm wechselt **Waehlen** die Talkgroup und speichert sie im Profil.
- Ist die gewählte Talkgroup ruhig, hört das Tab5 bei Aktivität automatisch auf einer überwachten TG mit. Die Anzeige nennt **Monitor RX** und deren TG-Nummer. PTT unterbricht das Mithören und wechselt zur eingestellten TG innerhalb der Reflector-Verbindung. PTT dabei bis zur Anzeige SENDEN gedrückt halten. DTMF bleibt im Mithörbetrieb gesperrt. Nach Ende der Monitor-Aktivität kehrt das Gerät zur gewählten Talkgroup zurück, sofern keine weitere überwachte TG aktiv ist. Aktivität auf der gewählten Talkgroup hat Vorrang.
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

Die Lautsprechertaste zwischen **Audio OUT** und **Mic IN** schaltet stumm und stellt beim erneuten Tippen den gewählten Audio-OUT-Pegel wieder her. PTT und Mikrofon bleiben verfügbar. Nach einem Neustart ist Mute aus.

**Last Heard** zeigt neben dem Rufzeichen die lokale Uhrzeit beim Empfang des Talker-Start-Ereignisses. Nach WLAN-Verbindung synchronisiert NTP die Uhr. Die Anzeige verwendet MEZ/MESZ mit automatischer Sommerzeit. Einträge vor der Synchronisierung behalten `--:--:--`.

## SVXLink RemoteTrx 2.8

Bereits gespeicherte RemoteTrx-Profile können weiter verbinden. In v0.2.9 bietet das Einstellungsformular Reflector V2 an. Beim Speichern wird das Profil als Reflector-V2-Profil gespeichert. Für bestehende RemoteTrx-Profile gelten die bisherigen Parameter. Adresse, TCP-Port des **NetUplink** und dessen AUTH_KEY eintragen. Beim üblichen NetUplink-Beispiel ist der TCP-Port **5210**. Der Tab5 übernimmt die Client-Rolle und ersetzt die davon belegte SVXLink-NetRx/NetTx-Verbindung. Ein NetUplink aus SVXLink 24.02 erlaubt jeweils einen Client. Opus muss im RemoteTrx-Build verfügbar sein. Die Konfiguration des Uplinks und seiner RX-/TX-Kanäle liegt auf der Serverseite.

Im Modus RemoteTrx schaltet PTT den entfernten Sender. Die Empfangsanzeige übernimmt die Squelch-Aktivität. DTMF verwendet die native SendDtmf-Nachricht des Uplinks. Das Protokoll enthält keine Reflector-Teilnehmerliste, Talkgroup-Auswahl oder verlässliche Rufzeichenhistorie.

Beide historischen Protokolle authentifizieren per HMAC-SHA1-Challenge. Für den Transport ein vertrauenswürdiges Netz oder ein VPN nutzen. Sprachdaten und Steuerpakete werden unverschlüsselt übertragen.

## PTT und DTMF

- Unter **Einstellungen → Tab5 → PTT-Taste** zwischen **PTT halten** und **PTT umschalten** wählen und **Speichern** antippen. Im Haltemodus beendet Loslassen oder Verlassen der Tastenfläche die Sendung. Im Umschaltmodus startet der erste Tipp und beendet der zweite Tipp das Senden.
- Die PTT-Taste zeigt **SENDEN** in Rot mit einem Hinweis zum Beenden. Die Sendung endet spätestens nach 60 Sekunden. Nach einem Verbindungsabbruch, Seitenwechsel oder dem Erreichen des Zeitlimits muss PTT erneut betätigt werden.
- Die Option für externe PTT ist in v0.2.3 ausgeblendet. Eine bereits gespeicherte Aktivierung gilt weiter. Die Firmware erwartet einen potentialfreien Schliesser zwischen **GND und GPIO53** am Grove-Port (SDA, 3,3-V-Logik, interner Pull-up, aktiv-low). GND und GPIO53 anhand der Tab5-Pinbelegung identifizieren. Den VCC-Pin frei lassen. Der Port dient in dieser Konfiguration dem Taster.
- Unter **DTMF** im RemoteTrx-Modus den Befehl eingeben und **Senden** antippen. Zeichen lassen sich einzeln löschen oder komplett leeren. Bei direkter SVXReflector-V2-Verbindung ist die Eingabe ausgegraut.
- Die Audio-Schnittstelle des Tab5 arbeitet in dieser Firmware halbduplex. Der Lautsprecher wird beim lokalen Senden pausiert.

Unter **Einstellungen → Tab5** wählst du die Display-Drehung **0°** oder **180°**. Der Regler **Helligkeit** ändert die Anzeige sofort. Nach dem Loslassen bleibt die Einstellung gespeichert. Beide Werte gelten geräteweit. Die Dashboard-Uhr steht auf Reglerhöhe und zeigt Datum sowie Stunden und Minuten. Last Heard zeigt eine laufende Aussendung als `live` und nach Talker-Stop die gemessene Dauer. Fehlt das Endereignis, steht `--`.

## Tab5-Anmeldung

1. Unter **Einstellungen → Profile** das Profil auswählen und das OE-Rufzeichen eintragen.
2. **Aktivierungscode** antippen. Der Dialog zeigt das Rufzeichen für das Webformular und den vierstelligen Code. Dazu kann das Profil noch ungespeichert sein.
3. Auf der Reflektor-Website unter **New User Request** im Dropdown **T5 – SAULink Tab5** auswählen.
4. Das im Dialog gezeigte Rufzeichen und den Code in ihre jeweiligen Felder eintragen. Das Formular ergänzt die Endung `-T5` serverseitig.
5. Nach der Freigabe das zugewiesene Rufzeichen mit `-T5` und den per E-Mail erhaltenen `AUTH_KEY` im Reflector-Profil eintragen und speichern.

Für den Webserver gehören die angepassten Dateien `index.php` und `aufnahme_svx.php` zusammen. Der vorhandene Datenbank- und Telegram-Handler in `save_to_db.php` wird weiterverwendet. Die Darstellung nutzt die vorhandene `styles.css`.

## OTA direkt von GitHub

Im Dashboard **OTA → GitHub-Versionen** öffnen. Die Auswahl zeigt veröffentlichte reguläre Releases von `OE9SAU/SAULink_Tab5`. Für v0.3.2 die Version auswählen, **Version prüfen** und dann **Update starten** antippen. WLAN und eine per NTP synchronisierte Uhr sind erforderlich. Die Firmware prüft TLS, SHA-256 und das ESP32-P4-App-Image. Bei Erfolg schreibt sie in den inaktiven App-Slot und startet neu. Die NVS-Profile bleiben erhalten.

Für **Manuell installieren** die direkte HTTPS-URL der App-BIN und deren SHA-256 eintragen. Bei der offiziellen SAULink-URL mit Release-Tag und Standarddateinamen darf das SHA-Feld leer bleiben. Dann liest die Firmware den Hash aus der zugehörigen `SHA256SUMS.txt`. Der Server muss die Dateilänge per `Content-Length` angeben.

### GitHub-Release für OTA vorbereiten

Der veröffentlichte Release-Tag folgt dem Muster `SAULink_Tab5_vX.Y.Z`. Im getaggten Commit liegen `release/SAULink-Tab5-vX.Y.Z-app.bin` und `release/SHA256SUMS.txt`. Die Prüfsummendatei enthält die SHA-256 der App-BIN im Ausgabeformat von `sha256sum`. Im Release wird der passende Commit als Ziel und das Release als **Latest** gewählt. Der OTA-Download verwendet den getaggten Repository-Inhalt, sodass separate Release-Anhänge optional sind.

Bei einem Download-, Hash- oder Imagefehler bleibt die aktuelle App als Bootziel gesetzt. Der neue Start wird nach Initialisierung von LVGL und Audio bestätigt. Die Verhaltenstests bei Stromverlust und Bootloader-Rollback stehen am Gerät aus.

## Firmware-Version über GitHub wählen

Die Bestätigungsseite zeigt die installierte und die gewählte Version. Für eine ältere Version **Rücksprung starten** wählen. Die GitHub-Auswahl überspringt die bereits installierte Versionsnummer.

Der Download zeigt einen Fortschrittsbalken. Beim Schreiben bleibt die Hintergrundbeleuchtung absichtlich aus. Der Tab5 startet nach erfolgreicher Installation selbstständig neu. Die Behandlung eines Startfehlers übernimmt der ESP-IDF-Bootloader, wenn das installierte Bootloader-Image Rollback unterstützt.

## Audio-Entwicklermodus

Auf der Einstellungsseite fünfmal den Seitentitel **Einstellungen** antippen.
Das Audio-Menü bietet analogen ES7210-Gain, Mic IN, Mic Boost, Audio OUT und
RX Boost sowie die RX-Spitzenpegel vor und nach dem Boost. Der analoge Gain
greift beim nächsten Sendestart. **Speichern** übernimmt die Werte dauerhaft,
**Zurück** verwirft ungespeicherte Änderungen und **Standardwerte** lädt die
bisherigen Pegel als Vorschau.

Mic IN und Audio OUT werden pro aktivem Profil gespeichert. Analoger Gain und
die beiden Boost-Werte gelten für das ganze Gerät.

Im Dashboard kann im Reflector-Modus eine Talkgroup auch durch Antippen
eines Eintrags in **Last Heard** gewählt werden.

## Bildschirmschoner

Unter **Einstellungen → Tab5 → Bildschirmschoner** stehen **AUS**, **EIN mit Logo/UHR** und **EIN mit UHR**. Die Wartezeit von 1, 2, 5 oder 10 Minuten gilt für das Dashboard. Die Auswahl und Wartezeit gelten für alle Verbindungsprofile. Tippe auf den Bildschirmschoner, um zum Dashboard zurückzukehren.

Die Uhr übernimmt die Systemzeit des Tab5. Im Reflector-Modus zeigt die Statuszeile die Talkgroup, im RemoteTrx-Modus den Modusnamen.

Seit v0.2.4 sitzt das Logo in Variante E oberhalb der großen Uhr. Bei Empfang am Reflector zeigt die Statuszeile **RX** oder **MONITOR RX** in Hellblau, gefolgt von Rufzeichen und empfangener Talkgroup. Nach dem Durchgang erscheint der Verbindungsstatus.

## WLAN-IP-Adresse und Tonstatus

Unter **Einstellungen → Profile** rechts im Bereich **WLAN** steht die lokale IPv4-Adresse des Tab5. Ohne aktuelle Adresse steht dort **„Nicht verbunden“**. Die Anzeige aktualisiert sich beim WLAN-Wechsel über DHCP.

Die Lautsprechertaste zwischen **Audio OUT** und **Mic IN** schaltet den Ton um. In beiden Bildschirmschoner-Varianten zeigt das Lautsprechersymbol unten rechts den aktuellen Zustand. Ein hellblaues Kreuz bedeutet stumm.

Der Helligkeitsregler umfasst 10 bis 100 %. Die Kennlinie verteilt den mittleren PWM-Bereich über mehr Reglerweg. Die Voreinstellung von 63 % behält ihren PWM-Wert.

## Reflector-Infos und Speichern

**Sysop** und **Beschreibung** sind optionale Angaben je Profil und können im Reflector-Dashboard für andere sichtbar werden. Firmware und Gerätemodell meldet das Tab5 automatisch. Standortdaten werden nicht übertragen.

Nach der V2-Anmeldung sendet die Firmware `NodeInfo` (Typ 111). SvxReflector 24.02 reicht die Felder unter `nodes.<Rufzeichen>` in `/status` weiter:

| Feld | Inhalt |
|---|---|
| `sw` | `SAULink Tab5` |
| `swVer` | Installierte Firmware, ab v0.2.7 ohne führendes `v`, beispielsweise `0.2.7` |
| `hardware` | `M5Stack Tab5` |
| `sysop` | Optionaler Sysop |
| `description` | Optionale Beschreibung |

Das Dashboard kann diese Felder je Teilnehmer auslesen. Aktuelle und überwachte Talkgroups stammen weiterhin aus dem Reflector-Status.

**Speichern** erhält die Verbindung, wenn Profil und Zugangsdaten gleich bleiben und das WLAN verbunden ist. Talkgroup, Monitoring und NodeInfo werden bei Bedarf innerhalb der Sitzung aktualisiert. Ein Profilwechsel oder neue Serverdaten starten die Serververbindung neu. Neue WLAN-Daten oder fehlendes WLAN starten auch die WLAN-Verbindung neu.

## Anzeige für Akku und USB

Oben rechts zeigt das Dashboard bei erkanntem Akku ein Batteriesymbol und den geschätzten Prozentwert. Bei erkannt fehlendem Akku erscheinen ein volles Batteriesymbol und **USB**. Bei fehlenden Messwerten steht `--`.

Die Erkennung nutzt die Spannung am 2S-Akkuanschluss. Unter 6 V oder bei einem Sprung um mehr als 1 V zwischen zwei Messungen geht die Firmware von einem fehlenden Akku aus. Nach diesem Befund muss die Spannung rund eine Minute plausibel bleiben, bevor wieder Prozent erscheinen. Das Symbol neben **USB** ist eine Statusanzeige für diesen Betriebsfall. [Offener Akkutest](Hardwaretests.md)


## Einstellungsansichten

[Profile](images/profile-v0.3.1.png) · [Aktivierungscode](images/activation-v0.3.1.png) · [Tab5](images/tab5-v0.2.10.png)

Im Dashboard zählt **Reflector Clients** die Einträge der aktuellen Reflector-Liste. Bei getrennter Verbindung steht ein Strich. Eine bestätigte leere Liste zeigt **0**.
