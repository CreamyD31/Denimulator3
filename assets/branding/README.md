# Denimulator3-App-Symbol

`source.png` ist die unveränderte, vom Nutzer bereitgestellte PNG-Datei aus
`Emblema_e_UÇK-së.svg.zip` (der Archivname nennt SVG, der Inhalt ist PNG).
Das Motiv wird vollständig und proportional auf transparenter quadratischer
Fläche verwendet. Es wird nicht zugeschnitten oder nachgezeichnet.

Die PNGs, das Windows-ICO und die SVG-Hülle mit eingebettetem PNG werden mit
`python scripts/generate-icons.py` erzeugt. Dafür wird Pillow benötigt; beim
normalen Emulator-Build ist keine Bildbibliothek erforderlich.

Das ICO enthält 16, 20, 24, 32, 40, 48, 64, 128 und 256 Pixel große Varianten.
Die SVG-Hülle ist keine neue Vektorzeichnung des Emblems.

Die erzeugten Dateien sind auch im Quellcodepatch eingebunden, damit Windows-
Ressourcencompiler und Qt sie ohne lokale Zusatzschritte verwenden.
