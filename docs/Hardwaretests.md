# Ausstehende Hardwaretests

Alle folgenden Prüfungen sind **offen**. Das Buildziel ist für den ESP32-P4 verifiziert, im Buildsystem war kein Tab5 per USB angeschlossen. Hosttests prüfen das Funkprotokoll ohne Display, Touch, Akku oder Audioelektronik.

| Test | Durchführung und Abnahme |
|---|---|
| Erstflash und Boot | Gemergtes Image über USB nach 0x0 flashen. P4-Chip und Flashgrösse per Esptool prüfen. Bootlog auf Fehler bei PSRAM, SDIO und Watchdog prüfen. Kaltstart und Neustart je fünfmal wiederholen. Prüfen, ob das Startlogo nach der Display-Initialisierung sichtbar ist und sauber ins Dashboard wechselt. Beide gespeicherten Displayausrichtungen prüfen. |
| Displayrevisionen | Auf ILI9881C- und ST7123-Tab5, sofern verfügbar, 1280 × 720, native Rotation, Farben und Touch in allen Ecken prüfen. Dark/Light, Tastatur und Scrollen in Clientlisten prüfen. |
| C6-WLAN und DNS | Mit werkseitiger C6-Firmware prüfen. Verbinden, AP aus/ein, DHCP-Wechsel, falsches Passwort, DNS- und IPv4-Ziel testen. Nach Wiederverbindung darf PTT nur nach erneuter Betätigung senden. |
| Reflector V2 | Gegen Betreiberinstanz anmelden. Falschen AUTH_KEY und V3-only-Server prüfen. TG 2329 wählen, überwachte TG aktivieren, zu dieser wechseln, aktuelle Sprecher, Last Heard und Clientwechsel nachvollziehen. |
| RemoteTrx 2.8 | Mit realem NetUplink und OPUS RX/TX in beide Richtungen abhören. Touch-PTT, DTMF, TX-Nachlauf und Verhalten bei Verbindungsabbruch messen. |
| Audio | Internes Mikrofon, Lautsprecher, Wiedergabe unter WLAN-Verlust, Umschalten von RX auf TX sowie Pegelregler prüfen. Sprachqualität, Clipping, Aussetzer und Ende-zu-Ende-Latenz dokumentieren. |
| PTT | Touch loslassen, Taste verlassen, Seitenwechsel, 60-s-Limit und mechanisch prellenden Grove-Taster prüfen. Mit gehaltenem Taster WLAN und Server aus- und einschalten. |
| Akku | Messung im Akku- und USB-Betrieb, Anzeige leer/voll, Laden und Verhalten nach Standby prüfen. |
| OTA | Von v0.1.9 auf v0.2.0 aktualisieren, danach GitHub-Versionsauswahl, Rücksprung auf v0.1.9 und erneutes Upgrade prüfen. Profilpersistenz kontrollieren. Downloadfortschritt, abgeschaltete Hintergrundbeleuchtung beim Schreiben und Übergang beim Neustart auf beiden Displayrevisionen prüfen. Falsche Prüfsumme, fehlendes NTP, Zertifikatsfehler und Stromverlust beim Download prüfen. Neuen Bootfehler provozieren und Rollback der unveränderten Altpartition verifizieren. |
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

## Einstellungen und NodeInfo ab v0.2.6

- Während eines Empfangs Anzeigeeinstellungen speichern und kontrollieren, dass WLAN und Reflector verbunden bleiben.
- WLAN trennen, dann speichern. Danach Profilwechsel sowie Änderungen an Server und Zugangsdaten separat prüfen.
- Sysop und Beschreibung mit Umlauten und Satzzeichen setzen, speichern, im Reflector-Status prüfen und nach Neustart erneut kontrollieren.
- Die Darstellung im lokalen Reflector-Dashboard anhand der Felder aus `/status` prüfen.

## USB- und Akkuanzeige

- Tab5 ohne Akku am USB-Netzteil starten. Wenn die Akkuschiene unter 6 V fällt oder zwischen aufeinanderfolgenden Messungen um mehr als 1 V springt, soll **USB** statt wechselnder Prozentwerte erscheinen.
- Einen eingesetzten 2S-Akku beim Laden, voll geladen und ohne USB-Kabel prüfen. Ein plausibler Akkustand soll als Symbol und Prozentwert angezeigt werden.
- Nach erkannter Akku-Abwesenheit einen Akku einsetzen. Die Prozentanzeige soll nach etwa einer Minute plausibler Messungen wieder erscheinen.
- Das lokale Reflector-Dashboard mit einem verbundenen Tab5 gegen `/status` prüfen. `swVer` enthält die Firmware-Version als Zahlentext ohne führendes `v`.
