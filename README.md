# Denimulator3

Windows-3DS-Emulator auf Basis von **Azahar 2123.3 / Citra**.
Erstes Kompatibilitätsziel: eine lokal vorhandene Pokémon-Y-CXI-Datei,
die in Citra Nightly 2104 funktioniert.

**Stand:** Der Nutzer hat Pokémon Y mit dem MSVC-Build aus Commit `92dca38`
unter Windows erfolgreich gestartet, im Spiel gespeichert und den Spielstand
nach vollständigem Schließen und erneutem Start geladen. MSVC ist deshalb
der empfohlene Windows-Build. Diese Rückmeldung ersetzt keinen vollständigen
Spieldurchlauf oder Kompatibilitätstests anderer Spiele.
Die vorhandene Emulation wird aus Quellcode als eigene Anwendung gebaut.

## Empfohlener Download: Windows/MSVC

1. Öffne [Windows build (MSVC)](https://github.com/CreamyD31/Denimulator3/actions/workflows/windows-msvc.yml).
2. Wähle einen erfolgreichen Durchlauf und lade unter **Artifacts**
   **Denimulator3-windows-msvc-x64** herunter.
3. Entpacke die ZIP vollständig (gegebenenfalls auch die enthaltene ZIP) in
   einen eigenen Ordner und starte `Denimulator3.exe`. Alle DLLs und der
   Pluginordner gehören zum Programm und bleiben daneben liegen.

Vorhandene Benutzerdaten unter `%APPDATA%/Denimulator3` werden weiterverwendet.
Für einen Wechsel vom MSYS2-Build ist keine erneute Datenmigration erforderlich.

## MSYS2-Build (experimentell)

Diese Variante baut und startet, blieb beim bisherigen Pokémon-Y-Test aber
nach der Sprachauswahl hängen. Zur Entwicklung und zum Vergleich bleibt der
Workflow **Windows MSYS2 (experimental)** manuell ausführbar; er startet nicht
mehr automatisch bei jedem Push. Für das Spielen den MSVC-Build verwenden.

1. Installiere [MSYS2](https://www.msys2.org/) und öffne **MSYS2 CLANG64**.
2. Aktualisiere mit `pacman -Syu`. Falls ein Neustart der Shell verlangt wird,
   öffne CLANG64 erneut und führe den Befehl nochmals aus.
3. Installiere die Werkzeuge:

   ```bash
   pacman -S --needed git make \
     mingw-w64-clang-x86_64-toolchain mingw-w64-clang-x86_64-cmake \
     mingw-w64-clang-x86_64-ninja mingw-w64-clang-x86_64-python \
     mingw-w64-clang-x86_64-spirv-tools mingw-w64-clang-x86_64-openssl \
     mingw-w64-clang-x86_64-qt6-base mingw-w64-clang-x86_64-qt6-multimedia \
     mingw-w64-clang-x86_64-qt6-multimedia-wmf \
     mingw-w64-clang-x86_64-qt6-tools mingw-w64-clang-x86_64-qt6-translations
   ```

4. Klone dieses Repository, wechsle hinein und führe aus:

   ```bash
   bash scripts/build-windows.sh
   ```

Der erste Build lädt den festgelegten Emulator-Commit und dessen Submodule.
Für TLS verwendet der MSYS2-Build die OpenSSL-Bibliothek von MSYS2 über
Azahars `USE_SYSTEM_OPENSSL`-Option. Sie muss gefunden werden; es gibt keinen
stillen Rückfall auf die alte LibreSSL-Kopie mit dem Windows-Compilerfehler.
Plane mehrere GB Speicher und einige Zeit ein. Standardmäßig laufen vier
Compilerprozesse; `BUILD_JOBS=2 bash scripts/build-windows.sh` reduziert den
Speicherbedarf. Das Skript stoppt auch bei fehlgeschlagenen Tests.
Vor erneutem Verpacken ein vorhandenes `dist/Denimulator3-windows-x64`
verschieben; es wird nicht automatisch überschrieben.

Nach erfolgreichem Build liegt das Paket unter `dist/Denimulator3-windows-x64.zip`.
Entpacke den **ganzen Ordner** an einen beschreibbaren Ort und starte
`Denimulator3.exe`; die DLLs werden mitgeliefert.
Alternativ erzeugt der manuell gestartete Workflow **Windows MSYS2 (experimental)**
das Artefakt. Ein erfolgreicher Build allein bestätigt keine Spielkompatibilität.

## Pokémon Y testen

1. Starte Denimulator3 und öffne über **File → Load File** deine `.cxi`-Datei.
   Sprache und Steuerung lassen sich in den Emulationseinstellungen ändern.
2. Verwende zunächst native Auflösung (1×) und OpenGL oder Vulkan mit aktuellem
   NVIDIA-Treiber. Teste Titelbild, Spielstart, Bewegung, einen Kampf und Ton.
3. Speichere im Spiel, beende den Emulator und prüfe nach erneutem Start,
   ob der Spielstand geladen werden kann.
4. Bei Fehlern notiere Renderer, Fehlermeldung und den letzten Abschnitt des
   Protokolls. ROM oder Schlüssel müssen nicht hochgeladen werden.

Unter Windows verwendet der Build `%APPDATA%/Denimulator3` für Benutzerdaten.
Ein vorhandener `user`-Ordner neben der EXE aktiviert wie bei Azahar den
portablen Modus. Die Upstream-Migrationsabfrage kann den Import alter
Citra-Daten anbieten; für den ersten unabhängigen Test ablehnen. Vor einem
späteren Import Citra-Spielstände separat sichern. Die Build-Skripte übernehmen
keine bestehenden Spielstände oder Einstellungen.

CXI-Unterstützung stammt vom unveränderten Azahar-NCCH-Loader. Daraus folgt
keine Garantie gleicher Kompatibilität wie Citra 2104. Manche Dateien benötigen
zusätzliche lokal vorhandene Konsolendaten; das Projekt liefert diese nicht mit.

## Entwicklung

`scripts/prepare.py` prüft den exakten Commit und wendet die Änderungen aus
`patches/denimulator3.patch` an. Fremde Änderungen werden nicht überschrieben.
Angepasst werden EXE-Name, Fenstertitel, Über-Dialog und Windows-Datenverzeichnis.
Andere Dialoge und Grafiken können weiterhin Azahar nennen.
Der Patch ergänzt außerdem `<exception>` in der HTTP-Bibliothek, damit
`std::exception_ptr` mit aktuellen C++-Standardbibliotheken vollständig definiert ist.
Der Artic-Netzwerkclient bindet seine verwendeten Standardtypen ebenfalls direkt
ein, insbesondere `<vector>`. Vor dem vollständigen Windows-Build wird sein
Header separat kompiliert, damit fehlende Includes früh auffallen.
Nach dem Laden der Submodule ergänzt `patches/dynarmic-vector.patch` den
fehlenden `<vector>`-Header in Dynarmic. Auch diese Änderung wird gegen einen
festgelegten Commit geprüft und im Quellcodepaket mitgeliefert.

Vorbereitungslogik testen: `python -m unittest discover -s tests -v`.
Diese Tests ersetzen weder Windows-Build noch Spieltest.
Lizenz und Herkunft: [THIRD_PARTY.md](THIRD_PARTY.md).

## Pokémon-Randomizer

**Werkzeuge → Pokémon randomisieren…** öffnet deutsche Randomizer-Tabs direkt
im Emulatorfenster. Eigene Profile speichern Optionen und optional den Seed;
Vorlagen für zufällige Starter, Nuzlocke und schwierigere Trainer sind enthalten.
Die unveränderte **PokéRandoZX-4.6.1-Engine** erzeugt neue CXI-Dateien oder
LayeredFS-Ordner. Die Java-Laufzeit gehört zum Paket. Weitere Originalwerkzeuge
bleiben über einen eigenen Knopf erreichbar.

Ablauf, Funktionsumfang, spielabhängige Grenzen und technische Details stehen
unter [docs/randomizer.md](docs/randomizer.md).

## Eigenes App-Logo

Das vom Nutzer gelieferte Emblem ersetzt die Pflanze im Windows-EXE-Symbol,
in Haupt- und Spielfenstern sowie im Über-Dialog. Für helle und dunkle Themes
wird dieselbe transparente PNG verwendet. Die Vorlage wird proportional mit
transparentem Rand in ein Quadrat eingepasst; es wird nichts abgeschnitten.

Vorlage und Exporte liegen unter `assets/branding`. Zur erneuten Konvertierung
mit installiertem Pillow `python scripts/generate-icons.py` ausführen. Die
Exporte werden im Quellcodepatch eingebunden; ein normaler Build benötigt
Pillow nicht. Bei einer neuen Vorlage müssen auch die Logo-Dateien im Patch
aktualisiert werden.

Bereits heruntergeladene EXE-Dateien ändern sich dadurch nicht. Nach einem
erfolgreichen MSVC-Build das neue Paket separat entpacken und dessen EXE
starten. Falls Windows eine alte Verknüpfung noch mit Pflanzenlogo zeigt,
die Verknüpfung auf die neue EXE neu anlegen.

## Diagnose des Stillstands nach der Sprachauswahl

Der bisherige MSYS2-Windows-Test erreicht die Sprachauswahl von Pokémon Y, bleibt
danach aber reproduzierbar bei einem ungültigen Speicherzugriff stehen:
`Read32 0x2083DC70`, `PC 0x006C048C`. Der Fehler tritt mit OpenGL und Vulkan
auf. Die angeglichenen Region-, LLE-Applet- und Plugin-Einstellungen haben
ihn nicht behoben. Citra Nightly 2104 führt dieselbe Datei laut Benutzertest aus.
Die verglichenen CRO-Laderoutinen stimmen im Quellcode überein; eine Ursache
in diesen Routinen ist damit weder bestätigt noch ausgeschlossen.

Dieser Diagnosebuild protokolliert beim ersten ungültigen skalaren Lesezugriff
die CPU-Register und verfügbare Instruktionswörter um den Programmzähler.
Weitere Lesezugriffsfehler werden nach den ersten 32 nur noch bei Zweierpotenzen
gezählt und geloggt. Das Rückgabeverhalten für ungültige Speicherzugriffe bleibt
unverändert. Dies ist eine Diagnosehilfe, noch kein bestätigter Kompatibilitätsfix.

Zum Test die neue ZIP separat entpacken, die bisherige Konfiguration beibehalten
und die CXI einmal bis zum Fehler starten. Danach das Log vor einem weiteren
Start sichern. Es sollte `Denimulator3 first invalid read` enthalten.

## MSVC-Build für Entwickler

Der empfohlene Workflow **Windows build (MSVC)** baut dieselbe festgelegte
Azahar-Version und dieselben Patches mit Visual Studio statt MSYS2/Clang.
Er verwendet Qt 6.9.2 für MSVC sowie die von Upstream unterstützte gebündelte
LibreSSL-Bibliothek. Dadurch lässt sich ein möglicher Einfluss der Werkzeugkette
untersuchen. Der Nutzer hat mit diesem Build Spielstart, Speichern und Laden
bestätigt. Welche einzelne Compiler-, Laufzeit- oder Bibliotheksdifferenz den
MSYS2-Fehler verursacht, ist weiterhin offen.
Der Bundle-Patch erkennt die Qt-Werkzeuge sowohl unter ihren MSYS2-Namen
(`windeployqt6`, `qtpaths6`) als auch unter den offiziellen MSVC-Namen.

Nach erfolgreichem Windows-Lauf heißt das Artefakt
`Denimulator3-windows-msvc-x64`. Separat entpacken und zunächst mit derselben
Benutzerkonfiguration und Spieldatei testen. `BUILD-INFO.json` nennt die
Werkzeugkette. Der bestehende MSYS2-Build bleibt als manueller Vergleich verfügbar.

Für lokale Entwickler: In einer x64 Visual-Studio-Entwicklershell mit Python,
Temurin-17-JDK (`JAVA_HOME` gesetzt), CMake, Ninja,
Qt 6.9.2 (MSVC, inklusive Multimedia und Übersetzungswerkzeugen)
und Vulkan SDK 1.4.304.1 `./scripts/build-windows-msvc.ps1` ausführen.
Qt muss über `CMAKE_PREFIX_PATH` auffindbar sein.
