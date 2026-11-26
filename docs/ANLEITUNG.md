# LabelPrinter – Anleitung

[← zurück zur Übersicht](../README.md)

## Bedienung

Links liegen die Einstellungen (Setup, Blatt & Ränder, Etikett, Schrift, Drucken, Einstellungen),
rechts die maßstabsgetreue Vorschau des A4-Bogens.

1. **Setup wählen** oder anpassen: Ränder, Etikettengröße, Abstände, Raster (automatisch aus den Maßen
   oder manuell Spalten × Zeilen), Schrift, Ausrichtung und Innenabstand. Alle Maße in mm. Zahlen
   werden mit dem Dezimaltrennzeichen aus den Windows-Regionseinstellungen angezeigt (z. B. de-CH
   `6.35`, de-DE `6,35`; Änderungen werden live übernommen); bei der Eingabe werden Komma und
   Punkt beide akzeptiert. Ungültige Werte werden rot markiert, die Meldung steht direkt
   neben dem Feld und in der Statuszeile.
   Die Schriftgröße lässt sich mit **−/+** in 1-pt-Schritten ändern (gedrückt halten wiederholt).
   Schriftstile: **Fett**, **Kursiv**, **Unterstrichen**, **Durchgestrichen** und
   **Großbuchstaben** (druckt alle Texte in Großbuchstaben, der eingegebene Inhalt bleibt unverändert).
2. **Startposition wählen:** Ein Klick auf ein Etikett in der Vorschau legt fest, wo begonnen wird.
   Davor liegende Etiketten bleiben leer – so lassen sich angebrochene Bögen weiterverwenden.
3. **Inhalt einfügen** (öffnet sich nach dem Klick, oder über „Inhalt einfügen…“), siehe unten.
4. **Drucken:** einmalig „Drucker wählen…“, danach „Aktuelles Blatt drucken“.

Rechtsklick auf ein Etikett: „Bearbeiten“ (Text dieses einen Etiketts ändern) oder „Leeren“.
„Alles leeren“ entfernt alle Inhalte. Hinweise und Statusmeldungen stehen links neben den
Druck-Schaltflächen in fest reservierten Zeilen – Schaltflächen und Fensterbereiche verschieben sich
dadurch nie. Die Schrift wird nie automatisch verkleinert: Passt ein Text
nicht in sein Etikett, wird es rot markiert und eine Warnung angezeigt; beim Druck wird der Text am
Etikettenrand abgeschnitten.

### Start / Ende

| Start        | Ende         | Ergebnis                                   |
|--------------|--------------|--------------------------------------------|
| `1234.5.1`   | `100`        | `1234.5.1`, `1234.5.2`, … `1234.5.100`     |
| `1234.5.1`   | `1234.5.100` | dasselbe (Ende in voller Form)             |
| `Etikett1`   | `100`        | `Etikett1` … `Etikett100`                  |
| `A001`       | `120`        | mit „Führende Nullen beibehalten“: `A001` … `A120`, sonst `A1` … `A120` |
| `Lager A`    | *(leer)*     | fester Text, „Anzahl“ mal                  |

- **Serie:** Start enthält eine Zahl und Ende ist ausgefüllt. Gezählt wird die **letzte Zahl** in
  Start; alles davor/danach bleibt als Präfix/Suffix erhalten. Wird Ende in voller Form eingegeben,
  müssen Präfix und Suffix zu Start passen.
- **Fester Text:** Ende leer oder Start ohne Zahl. Der Text wird „Anzahl“ mal gedruckt, oder mit
  „Bis Blattende füllen“ auf alle restlichen Etiketten des Bogens.
- „Kopien pro Etikett“ wiederholt jedes Etikett n-mal hintereinander.
- Fehler (Start leer, Ende keine Zahl, Ende kleiner als Start, Präfix/Suffix passen nicht) werden
  rot angezeigt, OK ist dann gesperrt. Enter = OK, Esc = Abbrechen.
- Reicht ein Bogen nicht, geht es auf weiteren Bögen weiter (`◀ Blatt 2 / 5 ▶`).

### Manuelle Bogenzufuhr

Jeder Druckauftrag enthält **genau einen Bogen** (Auftragsname `Etiketten – Blatt N/M`):

1. Bogen einlegen, „Aktuelles Blatt drucken“.
2. Der Bogen wird mit ✓ markiert, die Vorschau springt zum nächsten ungedruckten Bogen und es erscheint
   „Bitte nächsten Etikettenbogen einlegen – Blatt 3 / 5“.
3. Nächsten Bogen einlegen und erneut drucken. Es wird nie automatisch weitergedruckt.

Jeder Bogen kann erneut gedruckt werden; „Druck zurücksetzen“ entfernt die ✓-Markierungen.
„Rahmen drucken“ druckt zusätzlich die Etikettenränder (für Testausdrucke auf Normalpapier).

### Druckversatz kalibrieren

Viele Drucker setzen den Druck um ein bis zwei Millimeter versetzt auf das Papier.

1. „Kalibrierblatt drucken“ auf **Normalpapier** (Versatz X/Y zunächst 0). Gedruckt werden die
   Etikettenumrisse, Winkelmarken um das Raster und vier Kreuze, deren Mitte jeweils **10 mm vom
   Papierrand** entfernt sein sollte.
2. Mit dem Lineal messen, wo die Kreuzmitte tatsächlich liegt (vom linken und vom oberen Rand).
3. Versatz = Soll − Ist eintragen. Positive Werte verschieben den Druck nach rechts (X) bzw.
   nach unten (Y).
   Beispiel: Kreuz liegt 11,2 mm vom linken Rand → `X = -1,2`; 9,5 mm vom oberen Rand → `Y = 0,5`.
4. Kalibrierblatt erneut drucken – jetzt sollten die Kreuze bei 10 mm liegen. Dann „Speichern“,
   damit der Versatz im Setup gespeichert wird.

Optional zur Kontrolle: Kalibrierblatt auf Normalpapier drucken und gegen einen Etikettenbogen ans
Licht halten.

## Konfigurationsdatei

Alle Setups stehen in **`LabelPrinter.ini` im selben Ordner wie die `LabelPrinter.exe`**
(unabhängig vom Arbeitsverzeichnis). Es gibt keine eingebauten Vorlagen.

- **Erster Start:** Fehlt die Datei, wird sie mit genau einem Setup „Serienummern“
  (Etikett 15,24 × 6,35 mm, Breite × Höhe) angelegt.
- **Beschädigte Datei:** Sie wird als `LabelPrinter.ini.bak` gesichert, das Standard-Setup wird
  geladen und eine Warnung angezeigt.
- Gespeichert wird atomar (`.tmp`-Datei, dann Ersetzen). Die Datei kann mit einem Texteditor
  bearbeitet werden, während das Programm nicht läuft. Zahlen stehen immer mit Punkt, Maße in mm,
  Schriftgröße in pt. Die Etiketteninhalte werden nicht gespeichert.
- Setups werden über die Schaltflächen „Speichern“, „Speichern unter…“, „Umbenennen“ und „Löschen“
  verwaltet; ungespeicherte Änderungen sind mit `*` markiert.

```ini
[Allgemein]
letztesSetup=Serienummern
; auto | hell | dunkel
theme=auto
fensterX=100
fensterY=100
fensterBreite=1400
fensterHoehe=900
fensterMaximiert=0
; Bereiche links: 1 = aufgeklappt, 0 = zugeklappt (wird beim Auf-/Zuklappen gespeichert)
offenSetup=1
offenBlatt=1
offenEtikett=1
offenSchrift=1
offenDrucken=1
offenEinstellungen=0

[Setup:Serienummern]
; Ränder in mm
oben=10
unten=10
links=10
rechts=10
; Etikettengröße und Abstände in mm
breite=15.24
hoehe=6.35
abstandHorizontal=0
abstandVertikal=0
; auto = aus den Maßen berechnen, manuell = spalten/zeilen verwenden
raster=auto
spalten=1
zeilen=1
schriftart=Arial
; pt
schriftgroesse=5
; Schriftstile: 0 = aus, 1 = an
fett=0
kursiv=0
unterstrichen=0
durchgestrichen=0
grossbuchstaben=0
; links | mitte | rechts  bzw.  oben | mitte | unten
ausrichtungHorizontal=mitte
ausrichtungVertikal=mitte
innenabstand=0.3
; Druckversatz in mm
versatzX=0
versatzY=0
drucker=Brother MFC-L3770CDW series
```

## Design

Das Programm folgt dem hellen/dunklen App-Design von Windows (auch live beim Umschalten).
Unter „Einstellungen → Design“ kann fest „Hell“ oder „Dunkel“ gewählt werden. Der Bogen in der
Vorschau ist immer weiß mit schwarzer Schrift.

## Aus dem Quellcode bauen

```
build.bat            Release-Build  -> build\LabelPrinter.exe
build.bat build      (dasselbe)
build.bat clean      build\ löschen
build.bat rebuild    clean + build
build.bat run        bei Bedarf bauen, dann starten
build.bat debug      Debug-Build    -> build\debug\LabelPrinter.exe
build.bat package    Release-Build + Selbsttest -> release\LabelPrinter-<Version>-win64.zip
```

- **Compiler:** Bevorzugt wird MSVC. `build.bat` sucht Visual Studio bzw. die Build Tools
  (Workload „Desktopentwicklung mit C++“) über `vswhere.exe`, lädt `vcvars64.bat` und kompiliert
  alles mit einem `cl`-Aufruf (`/O2 /MT /EHsc /std:c++17 /utf-8 /W4`, `/SUBSYSTEM:WINDOWS`).
- **Ohne MSVC** wird MSYS2 UCRT64 `g++` aus `C:\msys64\ucrt64\bin` verwendet (Paket
  `mingw-w64-ucrt-x86_64-gcc`), ebenfalls mit statischer Laufzeit (`-static`); fehlt es, der erste
  `g++` im `PATH`. Die Wahl lässt sich mit `set LABELPRINTER_COMPILER=msvc` bzw. `=gcc` erzwingen.
- Wird kein Compiler gefunden oder schlägt das Kompilieren fehl, bricht das Skript mit einer
  Meldung und einem Exit-Code ≠ 0 ab.
- Dear ImGui **v1.93.1** liegt unter `third_party\imgui\` (MIT-Lizenz, siehe `LICENSE.txt`).
- Selbsttest: `build\LabelPrinter.exe --selftest` führt die Unit-Tests aus, schreibt das Ergebnis
  in die Konsole und liefert Exit-Code 0, wenn alle Tests bestehen.

### Release erstellen

Die Versionsnummer steht nur in `src\version.h` (Fenstertitel und Dateiversion der EXE über
`src\app.rc`). Für ein Release Version anheben, in `CHANGELOG.md` einen Abschnitt
`## <Version> - <Datum>` ergänzen und `build.bat package` ausführen. `tools\package.ps1` prüft,
dass EXE, `version.h` und Changelog zusammenpassen, und erzeugt in `release\` das Zip, seine
SHA-256-Prüfsumme und `RELEASE_NOTES-<Version>.md` für die GitHub-Release-Seite.

### Logo

`logo.png` (256 px) und das Programmsymbol `src\app.ico` (16–256 px, über `src\app.rc` in die EXE
eingebunden) werden mit `python tools\make_logo.py` erzeugt (benötigt Pillow).
