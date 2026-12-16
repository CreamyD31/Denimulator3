# Herkunft und Lizenz

Denimulator3 basiert auf Azahar 2123.3, Commit
`01dc2bb7769befd791006ee83d3cc014cb1db3bd`:
https://github.com/azahar-emu/azahar/tree/01dc2bb7769befd791006ee83d3cc014cb1db3bd

Azahar basiert auf Citra, Lime3DS und dem Citra-Fork von PabloMK7.
Die Urhebervermerke und Lizenzdateien der Originalquellen bleiben erhalten.
Die Anpassungen stehen unter GPL-2.0-or-later; siehe LICENSE.
Die Änderungen sind in patches/denimulator3.patch dokumentiert.
`patches/dynarmic-vector.patch` ergänzt in der festgelegten Dynarmic-Version
den fehlenden Standardheader `<vector>`; dessen 0BSD-Urhebervermerk bleibt erhalten.
Denimulator3 ist kein offizieller Build dieser Projekte.

Die Bibliotheken haben eigene Lizenzen. Das Paket enthält den zugehörigen
Quellcode einschließlich der Lizenzdateien der Submodule. Vor einer öffentlichen
Veröffentlichung müssen zusätzlich die Lizenzanforderungen der mitgelieferten
MSYS2-/Qt-Laufzeitbibliotheken geprüft und erfüllt werden. Die Pipeline erzeugt
ein Entwicklungsartefakt, keine öffentliche Veröffentlichung.

Spiele, Firmware, Schlüssel und Spielstände sind nicht Bestandteil des Projekts.

Das App-Emblem unter `assets/branding` wurde vom Nutzer bereitgestellt.
Die Programmlizenz trifft keine eigenständige Aussage über Rechte an diesem
Emblem. Herkunft und technische Konvertierung stehen im dortigen README.

## Universal Pokemon Randomizer ZX

Die Integration startet die unveränderte offizielle Version 4.6.1 von
Ajarmar/UPR-ZX (basierend auf Dabomstews Universal Pokemon Randomizer) als
eigenständigen Prozess. Das native Panel verwendet die unveränderte Engine
über `integration/RandomizerBridge.java` (GPL-3.0-or-later). Der deutsche
Sprachkatalog steht ebenfalls unter GPL-3.0-or-later. Beide liegen unter
`denimulator3/integration` im `corresponding-source.tar.gz` des Gesamtpakets.
Die vollständige Originaloberfläche bleibt zusätzlich erreichbar.
Quellcode-Commit: `7f00eb866ed35c8fe3963f078b6a2e0979dc2b8c`.
Quelle: https://github.com/Ajarmar/universal-pokemon-randomizer-zx/tree/7f00eb866ed35c8fe3963f078b6a2e0979dc2b8c

Die GPL-3.0-Lizenz liegt im Paket unter `randomizer/LICENSE-Randomizer-GPL3.txt`,
der passende Quellcode unter `randomizer/randomizer-corresponding-source.tar.gz`.
Das JAR bleibt bytegenau unverändert; Release- und JAR-SHA-256 sowie die
Quellcodeversion stehen in `randomizer/BUILD-INFO.json`.

Die Java-Laufzeit wird aus einem Temurin-17-JDK mit jlink erzeugt.
Ihre Lizenzhinweise bleiben unter `randomizer/runtime/legal` erhalten.
Das zur JDK-Version passende offizielle Quellarchiv liegt im Windows-Paket
unter `randomizer/java-corresponding-source.tar.gz`; die Herkunft und geprüfte
Release-Prüfsumme werden ebenfalls in der Randomizer-Buildinformation gespeichert.
