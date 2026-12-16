# Randomizer im Emulator und eigene Profile

**Werkzeuge → Pokémon randomisieren…** öffnet ein angedocktes Panel im
Denimulator3-Fenster. Die neun deutschen Tabs enthalten allgemeine Optionen
und die acht Bereiche von PokéRandoZX: Eigenschaften, Starter & Tausch,
Attacken, Trainer, wilde Pokémon, TM & Tutoren, Items und Zusatzoptionen.
142 Einstellungen sind direkt bedienbar. Hinweise erscheinen beim Verweilen
mit der Maus auf einer Option.

## Pokémon Y randomisieren

1. **ROM laden…** wählen und eine entschlüsselte Pokémon-3DS-Datei öffnen.
   Beim Laden werden Spiel und verfügbare Starter erkannt. Die Arbeit der
   Engine läuft im Hintergrund, damit das Emulatorfenster bedienbar bleibt.
2. Optionen einstellen oder eine Vorlage auswählen und **Profil laden** anklicken.
3. Einen Seed eingeben oder das Feld für einen neuen zufälligen Seed leer lassen.
4. **Neue CXI-Datei** und **Randomisieren und speichern…** wählen. Einen neuen
   Dateinamen verwenden. Vorhandene ROMs, Ausgaben und Begleitdateien werden
   vom nativen Randomizer nicht überschrieben.
5. Nach erfolgreicher Ausgabe **Ergebnis spielen** anklicken.

Der verwendete Seed erscheint nach dem Speichern im Feld. Neben der Ausgabe
liegen ein Randomizer-Protokoll (`.log`) und die wirksamen Optionen (`.rnqs`).
Spielabhängig unpassende Einstellungen kann die Engine anpassen. Das Panel
meldet solche Anpassungen; die erzeugte `.rnqs` enthält die wirksamen Werte.

Mit einem **Spielupdate** ist wie beim Original die Ausgabe als
**LayeredFS-Ordner** erforderlich. Dafür einen übergeordneten Ordner und einen
neuen Unterordnernamen wählen. LayeredFS muss anschließend als Mod installiert
werden; **Ergebnis spielen** öffnet nur eine erzeugte CXI-Datei.

## Profile

Die mitgelieferten Vorlagen sind veränderbare Ausgangspunkte:

- **Zufällige Starter:** zufällige Basis-Pokémon mit zwei Entwicklungen.
- **Nuzlocke-Basis:** zufällige Starter, Gebietstausch für wilde Pokémon und
  zufällige Trainer mit ähnlicher Stärke; unmögliche Entwicklungen werden
  ermöglicht. Fanglimits und besiegte Pokémon musst du selbst verwalten.
- **Schwierigere Trainer:** zufällige Teams, 20 Prozent höhere Trainer-Level,
  bessere Attackensets und passende Items für Boss-Pokémon.
- **Unverändert:** setzt die Optionen auf den Ausgangszustand zurück.

Über **Profil speichern…** einen eigenen Namen vergeben. Gespeichert werden
alle Optionen und der Inhalt des Seed-Feldes. Ein leerer Seed erzeugt bei jeder
Randomisierung einen neuen Lauf; ein fester Seed erlaubt mit derselben ROM,
Engine und denselben Einstellungen reproduzierbare Ergebnisse. Ein Profil
speichert keine ROM, kein Update und keine Spielstände.

Eigene Profile bleiben beim erneuten Öffnen und bei Programmupdates erhalten.
Ein vorhandener eigener Profilname kann nach Rückfrage ersetzt werden.
**Profile und Protokolle öffnen** zeigt den Datenordner; unter `profiles` liegen
die JSON-Dateien zum Sichern oder Weitergeben. Profile gelten für Engine 4.6.1.
Die Engine prüft die Werte vor dem Laden eines Profils.

## Originaldateien und weitere Werkzeuge

**Einstellungen laden/speichern…** tauscht `.rnqs`-Dateien mit dem Original
PokéRandoZX 4.6.1 aus. **Einstellungsstring…** zeigt einen kopierbaren Originalstring
oder lädt einen eingefügten String derselben Version.

Unter **Originaloberfläche / weitere Werkzeuge…** bleibt zusätzlich die
vollständige Originalanwendung verfügbar, insbesondere Custom Names Editor,
Premade Seed und Batch Randomization Settings sowie Gen-1-bis-5-Unterstützung.
Diese zusätzlichen Werkzeuge öffnen weiterhin ein eigenes Fenster. Änderungen
zwischen beiden Oberflächen lassen sich über `.rnqs` austauschen; sie werden
nicht automatisch synchronisiert. Denimulator3 spielt weiterhin nur 3DS-Spiele ab.

## Speicherung und Technik

Profile und Startprotokolle liegen unter
`%APPDATA%/Denimulator3/randomizer-zx`, bei portablem Betrieb unter
`user/randomizer-zx`. Das native Protokoll heißt `native-launcher.log`.
Während ein nativer Auftrag läuft, wird das Beenden des Emulators verhindert,
damit eine laufende Ausgabe fertiggeschrieben werden kann. Das Panel kann
währenddessen ausgeblendet werden. Vor dem letzten Dateischritt arbeitet die
Engine in einem eigenen temporären Ausgabeordner.

Die originale Engine 4.6.1 bleibt bytegenau unverändert. Die native Qt-Oberfläche
ruft einen separaten GPL3-Java-Adapter auf; eine portable Java-Laufzeit gehört
zum Paket. Java muss vom Anwender nicht zusätzlich installiert werden.
`scripts/prepare_randomizer.py` prüft das offizielle Release, kompiliert den
Adapter und erstellt die Laufzeit aus dem Temurin-17-JDK in `JAVA_HOME`.

`tests/test_native_bridge.py` prüft den realen Adapter mit der Originalengine:
Optionsschema, Einstellungsdateien/-strings, ungültige Werte, ungültige ROMs und
Überschreibschutz. `tests/native_randomizer.cpp` prüft das angedockte Panel,
Vorlagen, dauerhaft gespeicherte Profile und große Seeds ohne Präzisionsverlust.
Ein vollständiger Test der ROM-Randomisierung benötigt weiterhin eine eigene
geeignete Spieldatei; die Tests enthalten keine Spiele oder Schlüssel.

`integration/randomizer_dialog.h` ist die Vorlage der Qt-Integration. Ihr Inhalt
liegt ebenfalls im Emulator-Quellcodepatch. Vorbereitung und Paketierung prüfen
die Übereinstimmung. Adapter und Sprachkatalog liegen im selben Verzeichnis und
werden im entsprechenden Quellcodepaket mitgeliefert.
