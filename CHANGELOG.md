# Changelog

## 1.0.0 - 2026-11-26

Erste Version.

### Bogen & Etiketten
- A4-Etikettenbögen mit frei einstellbaren Rändern, Etikettengröße und Abständen (alle Maße in mm, Komma und
  Punkt als Dezimaltrennzeichen). Raster automatisch aus den Maßen oder manuell als Spalten × Zeilen, mit
  Anzeige der Etiketten pro Blatt und des ungenutzten Rands. Ungültige Werte werden rot markiert.
- Maßstabsgetreue Vorschau des Bogens mit echter Schriftgröße. Ein Klick auf ein Etikett wählt die
  Startposition, damit angebrochene Bögen weiterverwendet werden können; Rechtsklick zum Bearbeiten oder Leeren.
- Die Schrift wird nie automatisch verkleinert: Zu lange Texte werden rot markiert und beim Druck am
  Etikettenrand abgeschnitten.

### Inhalt
- Serien: Die letzte Zahl in *Start* wird bis *Ende* hochgezählt (`1234.5.1` bis `100`, oder Ende in voller
  Form `1234.5.100`), optional mit führenden Nullen (`A001` … `A120`).
- Fester Text *Anzahl* mal oder bis zum Blattende, *Kopien pro Etikett*, Fortsetzung auf weiteren Bögen.

### Schrift
- Alle installierten Schriftarten, feste Größe in pt (mit −/+), fett, kursiv, unterstrichen, durchgestrichen,
  Großbuchstaben, horizontale/vertikale Ausrichtung und Innenabstand.

### Drucken
- Native GDI-Druckausgabe, A4 in 100 %. Jeder Druckauftrag enthält genau einen Bogen für die manuelle Zufuhr;
  gedruckte Bögen werden mit ✓ markiert und das Programm fordert zum Einlegen des nächsten Bogens auf.
- Drucker wird einmal gewählt und im Setup gespeichert. *Rahmen drucken* für Testdrucke, *Kalibrierblatt
  drucken* und Druckversatz X/Y zum Ausgleichen von Druckerversatz.

### Setups & Einstellungen
- Benannte Setups in `LabelPrinter.ini` neben der EXE (atomar gespeichert, beschädigte Datei wird als `.bak`
  gesichert). Speichern, Speichern unter, Umbenennen, Löschen, Markierung ungespeicherter Änderungen.
- Helles/dunkles Design nach Windows (live) oder fest, High-DPI (Per-Monitor v2). Fensterposition und
  aufgeklappte Bereiche werden gespeichert.
- Selbsttest mit `LabelPrinter.exe --selftest`.
