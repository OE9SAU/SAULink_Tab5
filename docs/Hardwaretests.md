# Hardwaretests für SAULink Tab5

## Am Gerät bestätigt

- **Einstellungen und Profilwechsel:** Normale Einstellungen lassen die Verbindung bestehen. Ein Profilwechsel baut die Verbindung wie vorgesehen neu auf.
- **Reflector V2:** Die Übertragung und Anzeige der NodeInfo-Daten wurde geprüft. `swVer` wird seit v0.2.7 ohne führendes `v` übertragen.

## Offener Test mit eingesetztem Akku

Bei erkannt fehlendem Akku zeigt das Dashboard ein volles Batteriesymbol mit **USB**. Mit eingesetztem Akku im reinen Akkubetrieb und beim Laden über USB prüfen, ob Batteriesymbol und Prozentwert stabil erscheinen. Auch mit voll geladenem Akku prüfen. Nach erkannter Akku-Abwesenheit braucht die Firmware rund eine Minute plausibler Messwerte, bevor die Prozentanzeige zurückkehrt.

## Weitere Prüfpunkte für die Geräteabnahme

Die folgenden Punkte bilden den erweiterten Abnahmeplan. Das ESP32-P4-Buildsystem und die Hosttests decken Display, Touch, Akku und analoge Audioelektronik am Gerät nur teilweise ab.

| Test | Durchführung und Abnahme |
|---|---|
| Erstflash und Boot | Gemergtes Image über USB nach 0x0 flashen. P4-Chip und Flashgrösse per Esptool prüfen. Bootlog auf Fehler bei PSRAM, SDIO und Watchdog prüfen. Kaltstart und Neustart je fünfmal wiederholen. Prüfen, ob das Startlogo nach der Display-Initialisierung sichtbar ist und sauber ins Dashboard wechselt. Beide gespeicherten Displayausrichtungen prüfen. |
| Displayrevisionen | Auf ILI9881C- und ST7123-Tab5, sofern verfügbar, 1280 × 720, native Rotation, Farben und Touch in allen Ecken prüfen. Dark/Light, Tastatur und Scrollen in Clientlisten prüfen. |
| C6-WLAN und DNS | Mit werkseitiger C6-Firmware prüfen. Verbinden, AP aus/ein, DHCP-Wechsel, falsches Passwort, DNS- und IPv4-Ziel testen. Nach Wiederverbindung darf PTT nur nach erneuter Betätigung senden. |
| Reflector V2 | Gegen Betreiberinstanz anmelden. Falschen AUTH_KEY und V3-only-Server prüfen. TG 2329 wählen, überwachte TG aktivieren, zu dieser wechseln, aktuelle Sprecher, Last Heard und Clientwechsel nachvollziehen. |
| RemoteTrx 2.8 | Mit realem NetUplink und OPUS RX/TX in beide Richtungen abhören. Touch-PTT, DTMF, TX-Nachlauf und Verhalten bei Verbindungsabbruch messen. |
| Audio | Internes Mikrofon, Lautsprecher, Wiedergabe unter WLAN-Verlust, Umschalten von RX auf TX sowie Pegelregler prüfen. Sprachqualität, Clipping, Aussetzer und Ende-zu-Ende-Latenz dokumentieren. |
| PTT | Touch loslassen, Taste verlassen, Seitenwechsel, 60-s-Limit und mechanisch prellenden Grove-Taster prüfen. Mit gehaltenem Taster WLAN und Server aus- und einschalten. |
| OTA | Von v0.3.0 auf v0.3.1 aktualisieren und bei Bedarf Rücksprung und erneutes Upgrade prüfen. Profilpersistenz kontrollieren. Downloadfortschritt, abgeschaltete Hintergrundbeleuchtung beim Schreiben und Übergang beim Neustart auf beiden Displayrevisionen prüfen. Falsche Prüfsumme, fehlendes NTP, Zertifikatsfehler und Stromverlust beim Download prüfen. Neuen Bootfehler provozieren und Rollback der unveränderten Altpartition verifizieren. |
| Dauerbetrieb | 8 Stunden Empfangsbereitschaft und ca. 100 PTT-Wechsel. Heap/Stack, Jitter, Lautsprecher, Last Heard und Reconnect beobachten. |

## Bildschirmschoner ab v0.2.3

- Die drei Varianten sowie die Wartezeit am Tab5 einstellen und nach einem Neustart prüfen.
- Beide Ansichten mit 0° und 180° prüfen. Der erste Tipp soll das Dashboard wecken, ohne eine dahinterliegende Taste zu bedienen.
- Während des Bildschirmschoners RX und Touch-Wakeup prüfen. Beim Senden bleibt das Dashboard sichtbar.

## Display und RX-Anzeige ab v0.2.4

- Beide Dropdown-Werte für die Display-Drehung wählen und die Touch-Ausrichtung nach jedem Wechsel prüfen.
- Helligkeit ändern, neu starten und die gespeicherte Helligkeit kontrollieren.
- Bei aktivem Bildschirmschoner auf der eigenen und auf einer überwachten Talkgroup empfangen. Die Statuszeile soll Sprecher und TG zeigen und am Ende zur Verbindungsanzeige zurückkehren.

## Helligkeit, WLAN und Tonstatus ab v0.2.5

- Die sichtbaren Helligkeitsunterschiede bei 10, 25, 40, 63, 80, 90 und 100 % am Panel prüfen und die Ergebnisse festhalten. Die neue Kennlinie basiert auf der Treiberlogik und dem Bedienfeedback.
- Bei offener Einstellungsseite WLAN trennen und wieder verbinden. Die Anzeige soll die lokale IPv4-Adresse beziehungsweise „Nicht verbunden“ zeigen.
- Ton über die Symboltaste umschalten. Beide Schoner-Varianten sollen den aktuellen Tonstatus unten rechts zeigen.

## PTT und Einstellungsreiter ab v0.2.9

- PTT halten und loslassen. Danach im Umschaltmodus beim ersten Tipp senden und beim zweiten Tipp auf Empfang zurückkehren.
- Während der Sendung Verbindungsabbruch, Seitenwechsel und 60-Sekunden-Limit prüfen. Zum erneuten Senden muss PTT erneut betätigt werden.
- Clientzahl bei An- und Abmeldung, nach Abruf der Liste und nach Verlust der Verbindung prüfen.

## WLAN-Suche ab v0.3.0

**Am Tab5 bestätigt.** Der Nutzer hat die WLAN-Suche in v0.3.0 erfolgreich getestet. Die folgenden Punkte dienen als Prüffolge für spätere Änderungen.

- Am Tab5 aus einem leeren WLAN-Profil und bei bestehender Verbindung suchen. Netzwerknamen, Verschlüsselung und ungefähre Signalstärke vergleichen.
- Geschütztes Netz mit Passwort und offenes Netz auswählen. Prüfen, dass **OK** bzw. die Auswahl die Profilfelder füllt. **Abbrechen** soll die Felder erhalten.
- Das ausgewählte Profil speichern, WLAN-Verbindung und Reflector prüfen und die Einstellungen erneut öffnen.

## Tab5-Anmeldung ab v0.3.1

- Nach dem OTA-Update unter **Einstellungen → Profile** die Feldbreiten und den Aktivierungscode-Dialog in Light und Dark prüfen.
- Im Webformular ein OE-Rufzeichen mit **T5 – SAULink Tab5** anmelden. Den gültigen Code, einen ungültigen Code und einen Antrag mit anderem Verwendungszweck prüfen.
- Prüfen, ob nach einem erfolgreichen Datenbankeintrag die Telegram-Nachricht mit dem vollständigen T5-Rufzeichen eingeht. Nach Freigabe die Reflector-Anmeldung testen.

Der Test am Tab5 und der Versand über den Live-Webserver stehen noch aus.

## WLAN-Suche ohne Verbindung ab v0.3.2

Die Suche in v0.3.1 wurde bei bestehender Verbindung am Tab5 bestätigt. Die Abnahme des Fixes ohne WLAN-Verbindung steht aus. [Prüffolge](WLAN-Test.md#wlan-suche-ohne-verbindung)
