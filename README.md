<div align="center">

<img src="logo.png" width="96" alt="LabelPrinter-Logo">

# LabelPrinter – Etikettendrucker für A4-Etikettenbögen

**Seriennummern, Inventar- und Lageretiketten schnell und millimetergenau auf A4-Etikettenbögen drucken.**

Ein kleines, natives Windows-Programm: Bogenmaße eingeben, Startetikett anklicken, Serie eingeben, drucken.
Auch angebrochene Bögen lassen sich weiterverwenden. Kostenlos und Open Source.

[![Neueste Version](https://img.shields.io/github/v/release/Efeuextrakt/LabelPrinter?label=download&sort=semver)](https://github.com/Efeuextrakt/LabelPrinter/releases/latest)
[![CI](https://github.com/Efeuextrakt/LabelPrinter/actions/workflows/ci.yml/badge.svg)](https://github.com/Efeuextrakt/LabelPrinter/actions/workflows/ci.yml)
![Plattform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011-0078D6)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C)
![Dear ImGui](https://img.shields.io/badge/UI-Dear%20ImGui-3b7bf6)
[![Lizenz: MIT](https://img.shields.io/badge/license-MIT-green)](LICENSE.md)

[Download](#download) · [Funktionen](#funktionen) · [Schnellstart](#schnellstart) · [Anleitung](docs/ANLEITUNG.md) · [Bauen](#aus-dem-quellcode-bauen)

<img src="docs/screenshots/vorschau.png" alt="LabelPrinter – Vorschau eines A4-Bogens mit 3 × 8 Etiketten, Serie Lager A-01 bis A-30 ab Etikett 4" width="100%">

</div>

## Warum LabelPrinter?

Word-Serienbriefe und Etiketten-Assistenten sind umständlich, wenn man nur schnell 120 fortlaufende
Seriennummern oder ein paar Lageretiketten braucht – und noch umständlicher, wenn der halbe Bogen schon
verbraucht ist. LabelPrinter macht genau das eine, aber richtig:

- **Serien in Sekunden.** `1234.5.1` bis `100` ergibt `1234.5.1 … 1234.5.100`, `A001` bis `120` ergibt
  `A001 … A120`. Gezählt wird die letzte Zahl, Präfix und Suffix bleiben erhalten.
- **Angebrochene Bögen weiterverwenden.** Ein Klick auf ein Etikett legt die Startposition fest; die Etiketten
  davor bleiben leer.
- **Was man sieht, wird gedruckt.** Maßstabsgetreue Vorschau mit echter Schriftgröße. Die Schrift wird nie
  heimlich verkleinert – passt ein Text nicht, wird das Etikett rot markiert.
- **Millimetergenau.** Ränder, Etikettengröße und Abstände in mm, Druckversatz per Kalibrierblatt korrigierbar.
- **Eine kleine EXE.** Keine Installation, keine DLLs, keine Laufzeitumgebung. Einstellungen stehen in einer
  lesbaren `LabelPrinter.ini` neben der EXE – ideal auch auf einem USB-Stick.

## Funktionen

| Bereich | Was es kann |
|---------|-------------|
| **Bogen & Raster** | A4 hochkant, Ränder, Etikettengröße, horizontale/vertikale Abstände; Raster automatisch aus den Maßen oder manuell (Spalten × Zeilen) mit Prüfung, ob alles passt |
| **Inhalt** | Serien (letzte Zahl wird hochgezählt, optional mit führenden Nullen), fester Text n-mal oder bis Blattende, Kopien pro Etikett, einzelne Etiketten bearbeiten oder leeren |
| **Schrift** | alle installierten Schriftarten, feste Größe in pt, fett, kursiv, unterstrichen, durchgestrichen, Großbuchstaben, Ausrichtung und Innenabstand |
| **Drucken** | ein Bogen pro Druckauftrag für die manuelle Zufuhr, gedruckte Bögen werden mit ✓ markiert, Rahmen für Testdrucke, Kalibrierblatt für den Druckversatz |
| **Setups** | beliebig viele benannte Setups (z. B. pro Etikettenbogen) inkl. Drucker; Speichern, Speichern unter, Umbenennen, Löschen |
| **Oberfläche** | Deutsch, hell/dunkel nach Windows-Design (oder fest), High-DPI, Dezimaltrennzeichen nach Regionseinstellungen (Komma und Punkt werden akzeptiert) |

Alle Details: [docs/ANLEITUNG.md](docs/ANLEITUNG.md).

## Download

1. `LabelPrinter-<Version>-win64.zip` vom [neuesten Release](https://github.com/Efeuextrakt/LabelPrinter/releases/latest) herunterladen.
2. Irgendwo entpacken und `LabelPrinter.exe` starten.

Voraussetzung: 64-Bit **Windows 10 oder 11**. Nichts zu installieren – die EXE nutzt nur Systembibliotheken
von Windows. Beim ersten Start wird `LabelPrinter.ini` mit einem Setup „Serienummern“ neben der EXE angelegt.

## Schnellstart

1. **Setup anlegen:** Ränder und Etikettengröße des Bogens eintragen (steht meist auf der Verpackung) und mit
   „Speichern unter…“ unter einem Namen speichern.
2. **Startetikett anklicken** – auf einem neuen Bogen Etikett 1, auf einem angebrochenen das erste freie.
3. **Inhalt eingeben:** Start `Lager A-01`, Ende `30`, „Führende Nullen beibehalten“ → `Lager A-01 … Lager A-30`.
   Reicht ein Bogen nicht, geht es auf weiteren Bögen weiter.
4. **Drucken:** einmalig „Drucker wählen…“, dann „Aktuelles Blatt drucken“. Nach jedem Bogen fordert das
   Programm zum Einlegen des nächsten auf.

Tipp: Vor dem ersten echten Bogen ein **Kalibrierblatt** auf Normalpapier drucken und den Druckversatz
einstellen ([so geht’s](docs/ANLEITUNG.md#druckversatz-kalibrieren)).

## Aus dem Quellcode bauen

```bat
build.bat            :: Release-Build -> build\LabelPrinter.exe   (MSVC oder MSYS2 UCRT64 g++)
build.bat run        :: bei Bedarf bauen, dann starten
build.bat debug      :: Debug-Build -> build\debug\LabelPrinter.exe
build.bat package    :: Release-Zip mit Selbsttest -> release\
build\LabelPrinter.exe --selftest   :: Unit-Tests, Exit-Code 0 = alles bestanden
```

C++17, Win32 + DirectX 11 + GDI-Druck, keine CMake-Abhängigkeit. [Dear ImGui](https://github.com/ocornut/imgui)
liegt unter `third_party/`. Mehr dazu: [docs/ANLEITUNG.md](docs/ANLEITUNG.md#aus-dem-quellcode-bauen).

## KI-Unterstützung

LabelPrinter wurde vollständig mit KI-Programmierassistenten programmiert: Code, Tests, Build-Skript und
Dokumentation stammen von der KI. Der Autor hat die Anforderungen vorgegeben, das Programm getestet und
die Ergebnisse geprüft. Fehlermeldungen sind willkommen.

## Lizenz

LabelPrinter steht unter der [MIT-Lizenz](LICENSE.md).
Dear ImGui (MIT, © Omar Cornut) behält seine eigene Lizenz, siehe [THIRD_PARTY_LICENSES.txt](THIRD_PARTY_LICENSES.txt).
