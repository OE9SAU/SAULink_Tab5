# WLAN-Test am Tab5

Die Firmware startet das Dashboard vor der WLAN-Anmeldung. Sie konfiguriert die Tab5-SDIO-Pins des ESP32-C6 explizit. Espressif dokumentiert die fehlende Übernahme der Board-Pins in älteren Arduino-Cores. [Espressif #12016](https://github.com/espressif/arduino-esp32/issues/12016)

Den Test mit installierter v0.3.1 durchführen. Auf einem bereits eingerichteten Tab5 die Firmware per GitHub-OTA aktualisieren. Für USB gelten die Slot-Voraussetzungen der [Windows-Flash-Anleitung](Windows-Flash.md).

1. Tab5 normal starten. Dashboard und Touch am bestehenden Gerät prüfen.
2. Unter **Einstellungen → Profile → WLAN suchen** ein Netz auswählen und bei Bedarf sein Passwort eingeben. **OK** übernimmt die WLAN-Daten ins Profil. Mit **Speichern** das Profil anwenden. Die lokale IPv4-Adresse erscheint in der WLAN-Spalte.
3. Das serielle Protokoll auf `SAULink: WLAN SDIO`, `SAULink: WLAN verbunden` und weitere Fehler prüfen. Bei einem Wiederanlauf nach einem Abbruch während der WLAN-Initialisierung wird die automatische Verbindung pausiert.
4. Bei bestehender WLAN-Verbindung Reflector-Anmeldung und Empfang bei niedriger Lautstärke prüfen.

Reflector-Verbindung und Profilwechsel wurden am Gerät bestätigt. Für einen gezielten WLAN-Reconnect-Test den Access Point aus- und wieder einschalten und prüfen, ob IPv4-Adresse und Reflector-Verbindung zurückkehren.
