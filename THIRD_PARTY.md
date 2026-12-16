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
