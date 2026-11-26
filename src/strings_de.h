#pragma once

// All user-visible strings (UTF-8). Compile with /utf-8 (MSVC) or UTF-8 input charset (GCC).
namespace S
{
// Window / sections
constexpr const char* AppTitle = "Etikettendrucker";
constexpr const char* HdrSetup = "Setup";
constexpr const char* HdrSheet = "Blatt & Ränder";
constexpr const char* HdrLabel = "Etikett";
constexpr const char* HdrFont = "Schrift";
constexpr const char* HdrPrint = "Drucken";
constexpr const char* HdrSettings = "Einstellungen";

// Sheet & margins
constexpr const char* PaperInfo = "Papier: A4 Hochformat (210 × 297 mm)";
constexpr const char* Margins = "Ränder (mm)";
constexpr const char* Top = "oben";
constexpr const char* Bottom = "unten";
constexpr const char* Left = "links";
constexpr const char* Right = "rechts";

// Label
constexpr const char* LabelSize = "Etikettengröße (mm)";
constexpr const char* Width = "Breite";
constexpr const char* Height = "Höhe";
constexpr const char* Gap = "Abstand (mm)";
constexpr const char* GapH = "horizontal";
constexpr const char* GapV = "vertikal";
constexpr const char* Grid = "Raster";
constexpr const char* GridAuto = "Automatisch";
constexpr const char* GridManual = "Manuell";
constexpr const char* Cols = "Spalten";
constexpr const char* Rows = "Zeilen";
constexpr const char* CounterFmt = "%d Spalten × %d Zeilen = %d Etiketten pro Blatt";
constexpr const char* UnusedFmt = "Ungenutzt: rechts %s mm, unten %s mm";

// Font
constexpr const char* FontName = "Schriftart";
constexpr const char* FontFilter = "Filter";
constexpr const char* FontSize = "Schriftgröße (pt)";
constexpr const char* Bold = "Fett";
constexpr const char* Italic = "Kursiv";
constexpr const char* Underline = "Unterstrichen";
constexpr const char* Strikeout = "Durchgestrichen";
constexpr const char* Uppercase = "Großbuchstaben";
constexpr const char* UppercaseTip = "Text wird in Großbuchstaben gedruckt (die Eingabe bleibt unverändert).";
constexpr const char* AlignH = "Ausrichtung horiz.";
constexpr const char* AlignV = "Ausrichtung vert.";
constexpr const char* AlignLeft = "Links";
constexpr const char* AlignCenter = "Mitte";
constexpr const char* AlignRight = "Rechts";
constexpr const char* AlignTop = "Oben";
constexpr const char* AlignMiddle = "Mitte";
constexpr const char* AlignBottom = "Unten";
constexpr const char* Padding = "Innenabstand (mm)";
constexpr const char* PreviewFontMissingFmt = "Hinweis: Schriftdatei für „%s“ nicht gefunden, Vorschau nutzt Segoe UI.";

// Print
constexpr const char* Offset = "Druckversatz (mm)";
constexpr const char* OffsetX = "X";
constexpr const char* OffsetY = "Y";
constexpr const char* ChoosePrinter = "Drucker wählen…";
constexpr const char* PrinterFmt = "Drucker: %s";
constexpr const char* NoPrinter = "Drucker: (keiner gewählt)";
constexpr const char* PrintBorders = "Rahmen drucken";
constexpr const char* PrintSheet = "Aktuelles Blatt drucken";
constexpr const char* ResetPrinted = "Druck zurücksetzen";
constexpr const char* PrintCalib = "Kalibrierblatt drucken";
constexpr const char* NextSheetFmt = "Bitte nächsten Etikettenbogen einlegen – Blatt %d / %d";
constexpr const char* AllPrinted = "Alle Blätter wurden gedruckt.";
constexpr const char* PrintedOkFmt = "Blatt %d / %d wurde gedruckt.";
constexpr const char* CalibPrinted = "Kalibrierblatt wurde gedruckt.";
constexpr const char* PrintErrorFmt = "Druckfehler: %s";
constexpr const char* PrintBlocked = "Drucken nicht möglich: Einstellungen fehlerhaft.";
constexpr const wchar_t* JobNameFmt = L"Etiketten – Blatt %d/%d";
constexpr const wchar_t* CalibJobName = L"Etiketten – Kalibrierblatt";
constexpr const char* ErrPrinterNotFoundFmt = "Drucker „%s“ nicht gefunden.";
constexpr const char* ErrPrinterDc = "Druckerkontext konnte nicht erstellt werden.";
constexpr const char* ErrStartDoc = "Druckauftrag konnte nicht gestartet werden.";
constexpr const char* ErrPage = "Seite konnte nicht gedruckt werden.";
constexpr const char* ErrPrintDlgFmt = "Druckerauswahl fehlgeschlagen (Code 0x%08X).";

// Preview
constexpr const char* SheetFmt = "Blatt %d / %d";
constexpr const char* PrintedMark = "✓ gedruckt";
constexpr const char* PrintedListFmt = "Gedruckt: %s";
constexpr const char* TooltipFmt = "Etikett %d";
constexpr const char* EmptyCell = "(leer)";
constexpr const char* Edit = "Bearbeiten";
constexpr const char* Clear = "Leeren";
constexpr const char* ClearAll = "Alles leeren";
constexpr const char* InsertContent = "Inhalt einfügen…";
constexpr const char* StartPosFmt = "Startposition: Etikett %d auf Blatt %d";
constexpr const char* TextOverflowFmt = "Text passt nicht in das Etikett (%d Etiketten betroffen)";
constexpr const char* TooltipOverflow = "Text passt nicht in das Etikett";
constexpr const char* NoGrid = "Kein gültiges Raster – bitte Eingaben prüfen.";
constexpr const char* ClickHint = "Klick auf ein Etikett: Startposition wählen und Inhalt einfügen. Rechtsklick: Bearbeiten / Leeren.";

// Content dialog
constexpr const char* ContentTitle = "Etiketten einfügen";
constexpr const char* Start = "Start";
constexpr const char* End = "Ende";
constexpr const char* StartHint = "z. B. 1234.5.1, Etikett1 oder Lager A";
constexpr const char* EndHint = "z. B. 100 (leer = fester Text)";
constexpr const char* KeepZeros = "Führende Nullen beibehalten";
constexpr const char* Count = "Anzahl";
constexpr const char* FillSheet = "Bis Blattende füllen";
constexpr const char* Copies = "Kopien pro Etikett";
constexpr const char* Ok = "OK";
constexpr const char* Cancel = "Abbrechen";
constexpr const char* ModeSeries = "Modus: Serie (letzte Zahl in Start wird hochgezählt)";
constexpr const char* ModePlain = "Modus: fester Text";
constexpr const char* PreviewLineFmt = "%d Etiketten: %s … %s → %d %s";
constexpr const char* PreviewLineOneFmt = "1 Etikett: %s → %d %s";
constexpr const char* SheetSingular = "Blatt";
constexpr const char* SheetPlural = "Blätter";
constexpr const char* ErrStartEmpty = "Start darf nicht leer sein";
constexpr const char* ErrEndNotNumber = "Ende ist keine Zahl";
constexpr const char* ErrEndLess = "Ende muss größer oder gleich dem Startwert sein";
constexpr const char* ErrEndMismatch = "Ende passt nicht zu Start (Präfix/Suffix unterschiedlich)";
constexpr const char* ErrNumberTooLong = "Zahl ist zu lang (max. 18 Stellen)";
constexpr const char* ErrTooManyFmt = "Zu viele Etiketten (max. %d)";
constexpr const char* ErrCount = "Anzahl muss eine ganze Zahl ≥ 1 sein";
constexpr const char* ErrCopies = "Kopien pro Etikett muss eine ganze Zahl ≥ 1 sein";
constexpr const char* ErrNoCells = "Kein Platz mehr auf dem Blatt";

// Single label edit
constexpr const char* EditTitle = "Etikett bearbeiten";
constexpr const char* EditLabelFmt = "Text für Etikett %d (Blatt %d):";

// Field validation
constexpr const char* ErrInvalidNumber = "Ungültige Zahl (z. B. 6,35 oder 6.35)";
constexpr const char* ErrNegative = "Wert darf nicht negativ sein";
constexpr const char* ErrPositive = "Wert muss größer als 0 sein";
constexpr const char* ErrInteger = "Ganze Zahl ≥ 1 erwartet";
constexpr const char* KeptValueFmt = "%s – gültiger Wert bleibt %s";

// Grid validation
constexpr const char* ErrMarginNegative = "Ränder dürfen nicht negativ sein";
constexpr const char* ErrGapNegative = "Abstände dürfen nicht negativ sein";
constexpr const char* ErrLabelSize = "Etikettenbreite und -höhe müssen größer als 0 sein";
constexpr const char* ErrMarginsTooBig = "Die Ränder sind größer als das Blatt";
constexpr const char* ErrLabelTooBig = "Das Etikett passt nicht in den Bereich innerhalb der Ränder";
constexpr const char* ErrManualCounts = "Spalten und Zeilen müssen mindestens 1 sein";
constexpr const char* ErrManualFitFmt = "%d × %d Etiketten passen nicht auf das Blatt (maximal %d × %d)";
constexpr const char* ErrFontSize = "Schriftgröße muss größer als 0 sein";
constexpr const char* ErrPaddingTooBig = "Innenabstand ist zu groß für das Etikett";
constexpr const char* ErrOffsetRange = "Druckversatz ist unplausibel groß (max. ±50 mm)";

// Setup management
constexpr const char* SetupCombo = "##setup";
constexpr const char* Save = "Speichern";
constexpr const char* SaveAs = "Speichern unter…";
constexpr const char* Rename = "Umbenennen";
constexpr const char* Delete = "Löschen";
constexpr const char* SaveAsTitle = "Setup speichern unter";
constexpr const char* RenameTitle = "Setup umbenennen";
constexpr const char* DeleteTitle = "Setup löschen";
constexpr const char* NameLabel = "Name";
constexpr const char* DeleteConfirmFmt = "Setup „%s“ wirklich löschen?";
constexpr const char* Yes = "Ja";
constexpr const char* No = "Nein";
constexpr const char* ErrNameEmpty = "Name darf nicht leer sein";
constexpr const char* ErrNameExists = "Ein Setup mit diesem Namen existiert bereits";
constexpr const char* ErrNameChars = "Name darf keine eckigen Klammern enthalten";
constexpr const char* DiscardTitle = "Ungespeicherte Änderungen";
constexpr const char* DiscardFmt = "Änderungen an „%s“ verwerfen?";
constexpr const char* Discard = "Verwerfen";
constexpr const char* SavedFmt = "Setup „%s“ gespeichert.";
constexpr const char* UnsavedHint = "* = ungespeicherte Änderungen";
constexpr const char* DefaultSetupName = "Serienummern";

// Settings
constexpr const char* Design = "Design";
constexpr const char* ThemeAuto = "Automatisch (Windows)";
constexpr const char* ThemeLight = "Hell";
constexpr const char* ThemeDark = "Dunkel";
constexpr const char* ConfigPathFmt = "Konfiguration: %s";

// Config
constexpr const char* WarnCorruptFmt = "Die Konfigurationsdatei war beschädigt (%s). Das Standard-Setup „Serienummern“ wurde geladen, die alte Datei liegt als LabelPrinter.ini.bak daneben.";
constexpr const char* WarnSaveFailedFmt = "Konfiguration konnte nicht gespeichert werden: %s";
constexpr const char* CfgErrLineFmt = "Zeile %d: %s";
constexpr const char* CfgErrSyntax = "ungültige Zeile";
constexpr const char* CfgErrNoSection = "Eintrag außerhalb eines Abschnitts";
constexpr const char* CfgErrValueFmt = "ungültiger Wert für „%s“";
constexpr const char* CfgErrSetupName = "leerer oder doppelter Setup-Name";
constexpr const char* CfgErrNoSetups = "keine Setups vorhanden";
constexpr const char* CfgErrRead = "Datei konnte nicht gelesen werden";
constexpr const char* CfgErrWrite = "Datei konnte nicht geschrieben werden";
constexpr const char* CfgErrReplace = "Datei konnte nicht ersetzt werden";

// Fatal
constexpr const wchar_t* ErrD3D = L"Direct3D 11 konnte nicht initialisiert werden.";
} // namespace S
