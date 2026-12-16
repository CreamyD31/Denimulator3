# Pokemon randomisieren in Denimulator3

Unter **Werkzeuge → Pokémon randomisieren…** öffnet sich die Integration.
**PokéRandoZX öffnen** startet die vollständige originale Oberfläche von
Universal Pokemon Randomizer ZX **4.6.1**, entsprechend der gewünschten Version.
Sie läuft in einem eigenen Fenster. Eine portable Java-Laufzeit wird mitgeliefert;
eine separate Java-Installation ist für das heruntergeladene Paket nicht nötig.

## Ablauf für Pokémon Y

1. Im Randomizer **Open ROM** wählen und eine geeignete Ausgangsdatei öffnen.
   Die Originalregeln für unterstützte Spiele und unverschlüsselte 3DS-Dateien gelten.
2. Einstellungen wählen oder über **Load Settings**, **Premade Seed** bzw.
   **Get/Load Settings String** laden.
3. **Randomize (Save)** anklicken. Bei 3DS-Spielen für direktes Öffnen im
   Emulator **Dateiausgabe** wählen und unter einem neuen Namen als `.cxi` speichern.
4. Den erfolgreichen Speichervorgang und gegebenenfalls Log-/Presetdialoge im
   Randomizer abschließen.
5. In Denimulator3 **Gespeicherte 3DS-ROM starten…** wählen und die erzeugte
   Datei öffnen. Der normale Emulator-Ladeweg wird verwendet.

Die Originaldatei aufbewahren. Originalspiele, Firmware, Updates und Schlüssel
werden nicht vom Projekt mitgeliefert. Vorhandene Spielstände werden durch
den Integrationsdialog nicht verschoben oder gelöscht.

## Funktionsumfang

Es wird kein vereinfachter Optionsnachbau verwendet. Das ausgelieferte JAR
ist mit dem offiziellen 4.6.1-Release identisch. Enthalten sind dessen acht Tabs:

- Pokemon Traits: Basiswerte, Typen, Fähigkeiten, Entwicklungen und EXP-Kurven.
- Starters, Statics & Trades: Starter, feste Begegnungen und Tausch-Pokémon.
- Moves & Movesets: Attackendaten, Lernsets und die zugehörigen Regeln.
- Foe Pokemon: Trainer, Teams und spielabhängige Totem-/Ally-Optionen.
- Wild Pokemon: Begegnungen, Gebietstausch, Fangraten und gehaltene Items.
- TM/HMs & Tutors: Attacken und Kompatibilitäten.
- Items: Feld-, Shop- und Pickup-Items.
- Misc. Tweaks: die für das geladene Spiel vorhandenen Zusatzanpassungen.

Zusätzlich bleiben General Options, Pokémon-Limits, Race Mode, Presets,
Einstellungsdateien/-strings, Custom Names Editor, Spielupdates laden/entladen,
Keep Game Loaded und Batch Randomization Settings verfügbar. Wie im Original
sind manche Optionen bei bestimmten Spielen deaktiviert oder nicht anwendbar.

Die Ausgabe als Ordner/LayeredFS bleibt im Randomizer verfügbar. Der
Integrationsdialog installiert solche Mods nicht automatisch; sein Startknopf
öffnet fertige 3DS-Dateien. Die Gen-1-bis-5-Funktionen des Randomizers bleiben
ebenfalls erhalten, während Denimulator3 selbst ein 3DS-Emulator ist.

## Eigene Einstellungen und Fehlerprotokoll

Der Randomizer legt Einstellungen, Custom Names und eigene Fehlerlogs neben
seiner Arbeitskopie im Benutzerverzeichnis ab:
`%APPDATA%/Denimulator3/randomizer-zx` (bei portablem Betrieb unter `user/randomizer-zx`).
Der Knopf **Randomizer-Daten und Protokoll öffnen** öffnet diesen Ordner.
`launcher.log` enthält verfügbare Startausgaben. Die Programminstallation darf
damit schreibgeschützt sein. Das Schließen des Integrationsdialogs oder Emulators
beendet keinen laufenden Speichervorgang im separaten Randomizer-Fenster.

## Entwicklung und Prüfbarkeit

`scripts/prepare_randomizer.py` lädt das festgelegte offizielle Release, prüft
Release- und JAR-SHA-256, archiviert den passenden GPL-Quellcode und erzeugt
die portable Laufzeit. `JAVA_HOME` muss für Windows auf ein Temurin-17-JDK zeigen.
Das Paket enthält auch die zum JDK gehörenden Quellen und Lizenzhinweise.

`tests/RandomizerSmoke.java` prüft mit dem echten JAR reproduzierbare Seeds
und Roundtrips von Einstellungsstrings und -dateien. Der zusätzliche Modus
`--gui` prüft auf einem grafischen Testbildschirm alle acht Tabs und Zusatzmenüs.
Er verändert keine ROM. Für einen Ende-zu-Ende-Test der tatsächlichen
Randomisierung wird weiterhin eine eigene geeignete Spieldatei benötigt.

`integration/randomizer_dialog.h` ist die lesbare Vorlage der Qt-Integration.
Ihr Inhalt ist im Quellcodepatch eingebunden; nach Änderungen muss dieser
ebenfalls aktualisiert werden. Vorbereitung und Paketierung prüfen die Übereinstimmung.
