# Dashboard in WSL2 testen

Der Desktop-Build verwendet die gemeinsame LVGL-Oberfläche in einem SDL2-Fenster mit 1280 × 720 Pixeln. Er verwendet Beispieldaten und hält Profiländerungen im Arbeitsspeicher. Das Fenster kann Talkgroup-Auswahl, PTT, DTMF, Einstellungen, Bildschirmschoner und beide Farbschemata demonstrieren. Display-, Akku-, WLAN- und Audioelektronik werden am echten Tab5 geprüft. Es sendet weder Audio noch Steuerbefehle und verbindet sich mit keinem Funkdienst.

Unter Ubuntu 22.04 in WSL2 mit WSLg zuerst die Desktop-Werkzeuge installieren.

```bash
sudo apt install build-essential cmake pkg-config libsdl2-dev libssl-dev git
```

Im Projektverzeichnis starten.

```bash
bash tools/run-desktop.sh
```

Beim ersten Start baut CMake LVGL. Wenn `.deps/lvgl` aus dem Firmware-Build vorhanden ist, verwendet das Skript diesen Checkout. Wartet der Build auf Rechenzeit, erscheint das Fenster erst nach dem Linken.

Die Maus ersetzt die Touch-Eingabe. Für den Wechsel des Farbschemas unter **Einstellungen** Dark oder Light wählen und mit **Speichern** anwenden. Die Beispieldaten bleiben lokal. Zum Beenden das Fenster schliessen.

Ein kurzer Test für beide Farbschemata kann ohne sichtbares Fenster laufen.

```bash
SDL_VIDEODRIVER=dummy bash tools/run-desktop.sh --smoke
```
