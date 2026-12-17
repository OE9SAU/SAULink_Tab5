# Versionshistorie

## v0.3.2

- WLAN-Suche unterbricht einen noch laufenden Verbindungsversuch und erhält Vorrang vor dem automatischen Wiederverbinden. Eine bestehende WLAN-Verbindung bleibt während der Suche aktiv.
- Vorübergehende Scan-Startfehler werden automatisch erneut versucht.

## v0.3.1

- Neuer Dialog für den vierstelligen Aktivierungscode zur Tab5-Anmeldung auf der Reflektor-Website.
- Reflector-Eingabefelder im Profilreiter in zwei gleich breite Spalten gesetzt.

## v0.3.0

**WLAN suchen** im Reiter **Profile** zeigt gefundene Netze mit Verschlüsselung und Signalstärke. Die Auswahl eines geschützten Netzes öffnet die Passworteingabe. **OK** übernimmt die Eingaben in das Formular. **Speichern** sichert das ausgewählte Profil und verbindet bei geänderten WLAN-Daten neu.

## v0.2.10

Der Reiter **Profile** zeigt für das gewählte Profil links Reflector V2 und rechts WLAN. Die geräteweiten Einstellungen stehen im eigenen Reiter **Tab5**.

## v0.2.9

Die Einstellungen sind in **Reflector V2**, **WLAN** und **Tab5** aufgeteilt. Beim Speichern eines Profils ist Reflector V2 die einzige angebotene Betriebsart. **PTT halten** und **PTT umschalten** stehen als zwei direkt antippbare Optionen im Reiter Tab5. Die Dashboard-Taste zeigt **PTT** oder **SENDEN** mit einem mittigen Bedienhinweis. DTMF, OTA und Einstellungen sind zwischen Betriebsart und Akkuanzeige zentriert. Die Reflector-Clientliste zeigt ihre aktuelle Anzahl im Titel.

## v0.2.8

Bei erkannt fehlendem Akku erscheint das volle Batteriesymbol mit **USB**. Diese Version stellt die Korrektur als reguläres GitHub-OTA-Update bereit.

## v0.2.7

Bei erkannt fehlendem Akku zeigt der ursprüngliche Build **USB**. Ein erkannter Akku wird mit Symbol und Prozentwert angezeigt. Ein zusätzlicher v0.2.7-Download ergänzte das volle Batteriesymbol neben **USB**. Diese Anzeige ist ab v0.2.8 regulär per OTA verfügbar. Reflector V2 erhält die Firmware-Version in `swVer` ohne führendes `v`.

## v0.2.6 · 13. Dezember 2026

Beim Speichern bleibt eine laufende Verbindung erhalten, solange Profil, Server- und WLAN-Daten unverändert sind und WLAN verbunden ist. Talkgroup, Monitoring und Reflector-Infos können während der Sitzung aktualisiert werden. Der Reflector-V2-Client meldet Clientname, Firmware-Version, Gerätemodell sowie den optionalen Sysop und die Beschreibung.

## v0.2.5 · 11. Dezember 2026

Der Helligkeitsregler verteilt den mittleren PWM-Bereich über mehr Reglerweg. Die WLAN-Spalte zeigt die aktuelle lokale IP-Adresse. Im Dashboard ersetzt eine kompakte Lautsprechertaste die Mute-Texttaste. Der Bildschirmschoner zeigt den Tonstatus mit demselben Symbol unten rechts.

## v0.2.4 · 11. Dezember 2026

Die Display-Drehung ist als Dropdown mit **0°** und **180°** ausgeführt. Ein Schieberegler stellt die Display-Helligkeit von 10 bis 100 % ein. Der Bildschirmschoner mit Logo zeigt die große Uhr aus Variante E. Beim Reflector-Empfang zeigt der Schoner **RX** oder **MONITOR RX**, das Rufzeichen und die Talkgroup.

## v0.2.3 · 11. Dezember 2026

Die Einstellungen sind in SVX, WLAN und Tab unterteilt. Der Bildschirmschoner bietet **AUS**, **EIN mit Logo/UHR** und **EIN mit UHR**. Die Wartezeit ist separat einstellbar. Ein Tipp auf den Bildschirmschoner öffnet wieder das Dashboard. Die Einstellung für externe PTT ist ausgeblendet.

## v0.2.2 · 11. Dezember 2026

Fünf Tipps auf den Seitentitel **Einstellungen** öffnen das Audio-Menü. Analoger Gain, Mic IN, Mic Boost, Audio OUT und RX Boost sind einstellbar. Die RX-Pegelanzeige vergleicht den Pegel vor und nach dem Boost. Talkgroup-Auswahl und Monitoring verwenden größere Schrift. Antippen einer Last-Heard-Zeile übernimmt die Talkgroup im Reflector-Modus.

## v0.2.1 · 10. Dezember 2026

Das SAULink-Startlogo bleibt vor dem Dashboard mindestens 2,6 Sekunden sichtbar. Die Einstellungsseite ist mittig angeordnet und nutzt größere Schrift. Im Header stehen Firmware-Version und Modus auf derselben Schriftgrundlinie wie SAULink Tab5. Die DTMF-Tastatur in RemoteTrx sammelt bis zu 24 Zeichen und sendet den Befehl nach Antippen von **Senden**. Bei direkter SVXReflector-V2-Verbindung ist das Tastenfeld ausgegraut.

## v0.2.0 · 10. Dezember 2026

Das OTA-Menü zeigt veröffentlichte GitHub-Versionen. Ältere Versionen lassen sich nach eigener Bestätigung installieren. Der vollständige Download wird vor dem Schreiben per SHA-256 geprüft. Während des Downloads bleibt der Fortschritt sichtbar. Beim Schreiben und bis zum Neustart ist die Hintergrundbeleuchtung aus.

## v0.1.9 · 10. Dezember 2026

Der gemeinsame Mikrofonpfad erfasst direkt mit 16 kHz. Die Aufnahme verwendet fortlaufend nachgefüllte Puffer. RemoteTrx und SVXReflector V2 senden mit Festkomma-Opus, VOIP, Komplexität 0 und 20 kbit/s.

Der lokale PCM- und Opus-Hörvergleich war sauber. Der Sendeklang über RemoteTrx und den direkten Reflector bleibt am Gerät zu prüfen.

## v0.1.8 · 9. Dezember 2026

Größere Schrift im Dashboard, in Einstellungen und OTA. Flachere PTT-Taste, breitere Last-Heard-Liste mit Dauer am Zeilenende und gemeinsame rechte Kante für Uhr und Akkuanzeige.

## v0.1.7 · 9. Dezember 2026

Dashboard unter dem Header zentriert. Die aktuelle Version steht im OTA-Menü. OTA zeigt den Fortschritt und kann die Prüfsumme für SAULink-GitHub-URLs abrufen.

## v0.1.6 · 9. Dezember 2026

GitHub-Update und manuelle Installation stehen nebeneinander im OTA-Menü.

## v0.1.5 · 9. Dezember 2026

- Display und Touch lassen sich in den Einstellungen gemeinsam um 180° drehen. Die Auswahl wird gespeichert.
- Last Heard zeigt die Sendedauer nach Talker-Stop. Die Dashboard-Uhr steht weiter rechts und zeigt Stunden und Minuten.
- GitHub-OTA aus v0.1.4 ist enthalten.

## v0.1.4 · Entwicklung

GitHub-OTA für neuere veröffentlichte SAULink-Releases mit SHA-256-Prüfung.

## v0.1.3 · 9. Dezember 2026

Datum und Uhrzeit in MEZ/MESZ unter der PTT-Taste.

## v0.1.2 · 9. Dezember 2026

- **Mute** schaltet nur den Lautsprecher stumm. Der gespeicherte Audio-OUT-Pegel bleibt erhalten.
- **Last Heard** zeigt die lokale Uhrzeit beim Beginn einer empfangenen Aussendung. Die Uhr wird per NTP synchronisiert und verwendet MEZ/MESZ. Ohne gültige Zeit erscheint `--:--:--`.

## v0.1.1 · 9. Dezember 2026

Zusammengeführtes Erstflash-Image mit dem aktuellen Audioprofil ohne Kompressor.

Mic IN und Audio OUT zeigen den eingestellten Pegel in Prozent. Der ES7210 wird bei Sendestart auf 37,5 dB analogen Gain gesetzt. Das Mikrofonsignal erhält bis zu +6 dB und das Lautsprechersignal bis zu +12 dB digitale Verstärkung mit Begrenzung bei hohen Spitzen. Gespeicherte Pegel werden übernommen. Frühere Mic-IN-Werte über 100 % werden auf 100 % begrenzt.

## v0.1.0 · 7. Dezember 2026

Erster Entwicklungsbuild für M5Stack Tab5. Er enthält native LVGL-Oberfläche, SVXReflector 2.0 und RemoteTrx 2.8, Opus-Audio, Profile, PTT, DTMF, Talkgroup-Aktivität sowie HTTPS-OTA. ESP32-P4-Build und Host-Interop werden im Prüfbericht ausgewiesen. Der Abnahmestatus am Tab5 bleibt offen.

Die Dashboard-Überarbeitung innerhalb von v0.1.0 bringt marineblaue Kartenköpfe, blaue Akzente, einen grünen Verbindungsstatus und Tabellenzeilen für Last Heard und Reflector Clients.

## v1.0.0 · Ziel

Die Freigabe setzt bestandene Tab5-Hardwaretests, OTA- und Wiederanlaufprüfungen sowie erfolgreiche Ende-zu-Ende-Tests an den vorgesehenen Gegenstellen voraus.
