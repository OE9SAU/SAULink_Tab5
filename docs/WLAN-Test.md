# WLAN-Test am Tab5

Der Testbuild übernimmt die am Gerät bestätigten Display- und Touch-Änderungen aus dem Paneltest. Er startet das Dashboard vor WLAN und konfiguriert die Tab5-SDIO-Pins des ESP32-C6 explizit. Espressif dokumentiert die fehlende Übernahme der Board-Pins in älteren Arduino-Cores. [Espressif #12016](https://github.com/espressif/arduino-esp32/issues/12016)

Bei Geräten mit dem verifizierten SAULink-Erstflash wird nur die App bei 0x10000 ersetzt. Esptool muss die geschriebenen Daten bestätigen. Die Partitionstabelle und die Firmware des ESP32-C6 bleiben erhalten.

1. Tab5 normal starten. Dashboard und Touch am bestehenden Gerät prüfen.
2. Unter Einstellungen das WLAN-Profil ergänzen und mit Speichern und verbinden starten.
3. Das serielle Protokoll auf `SAULink: WLAN SDIO`, `SAULink: WLAN verbunden` und weitere Fehler prüfen. Bei einem Wiederanlauf nach einem Abbruch während der WLAN-Initialisierung wird die automatische Verbindung pausiert.
4. Bei bestehender WLAN-Verbindung Reflector-Anmeldung und Empfang bei niedriger Lautstärke prüfen.

WLAN und Audio sind auf dem physischen Tab5 mit diesem Build noch zu bestätigen.
