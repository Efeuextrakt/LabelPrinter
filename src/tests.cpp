#include "config.h"
#include "layout.h"
#include "series.h"
#include "util.h"

#include <windows.h>

#include <cmath>
#include <string>

namespace
{
HANDLE g_out = nullptr;
bool g_console = false;
bool g_allocated = false;

void initOutput()
{
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD type = (h && h != INVALID_HANDLE_VALUE) ? GetFileType(h) : FILE_TYPE_UNKNOWN;
    if (type == FILE_TYPE_DISK || type == FILE_TYPE_PIPE)
    {
        g_out = h;
        return;
    }
    if (!AttachConsole(ATTACH_PARENT_PROCESS))
        g_allocated = AllocConsole() != FALSE;
    g_out = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                        OPEN_EXISTING, 0, nullptr);
    g_console = g_out != INVALID_HANDLE_VALUE;
}

void out(const std::string& s)
{
    if (!g_out || g_out == INVALID_HANDLE_VALUE)
        return;
    DWORD n = 0;
    if (g_console)
    {
        std::wstring w = widen(s);
        WriteConsoleW(g_out, w.c_str(), (DWORD)w.size(), &n, nullptr);
    }
    else
        WriteFile(g_out, s.data(), (DWORD)s.size(), &n, nullptr);
}

int g_pass = 0, g_fail = 0;

void check(bool cond, const std::string& name)
{
    (cond ? g_pass : g_fail)++;
    out(std::string(cond ? "  [OK]     " : "  [FEHLER] ") + name + "\r\n");
}

const std::vector<std::string>* items(const LabelResult& r)
{
    return std::get_if<std::vector<std::string>>(&r);
}

bool isError(const LabelResult& r) { return std::holds_alternative<std::string>(r); }
} // namespace

int runSelfTests()
{
    initOutput();
    out("\r\nLabelPrinter Selbsttest\r\n=======================\r\n");

    {
        auto r = generateLabels("1234.5.1", "100", false, 1, false);
        auto* v = items(r);
        check(v && v->size() == 100 && v->front() == "1234.5.1" && v->back() == "1234.5.100",
              "1234.5.1 + 100 -> 100 Etiketten, letztes 1234.5.100");
    }
    {
        auto r = generateLabels("Etikett1", "100", false, 1, false);
        auto* v = items(r);
        check(v && v->size() == 100 && v->front() == "Etikett1" && v->back() == "Etikett100",
              "Etikett1 + 100 -> Etikett1 ... Etikett100");
    }
    {
        auto r = generateLabels("A001", "10", true, 1, false);
        auto* v = items(r);
        check(v && v->size() == 10 && v->front() == "A001" && (*v)[1] == "A002" && v->back() == "A010",
              "A001 + 10 mit führenden Nullen -> A001 ... A010");
    }
    {
        auto r = generateLabels("A001", "120", true, 1, false);
        auto* v = items(r);
        check(v && v->size() == 120 && v->back() == "A120", "A001 + 120 mit führenden Nullen -> ... A120");
    }
    {
        auto r = generateLabels("1234.5.1", "1234.5.50", false, 1, false);
        auto* v = items(r);
        check(v && v->size() == 50 && v->back() == "1234.5.50", "1234.5.1 + 1234.5.50 -> 50 Etiketten");
    }
    check(isError(generateLabels("1234.5.1", "9999.5.50", false, 1, false)), "Ende mit anderem Präfix -> Fehler");
    check(isError(generateLabels("X5", "3", false, 1, false)), "X5 + 3 -> Fehler (Ende < Start)");
    check(isError(generateLabels("", "3", false, 1, false)), "leerer Start -> Fehler");
    check(isError(generateLabels("A1", "abc", false, 1, false)), "Ende keine Zahl -> Fehler");
    {
        auto r = generateLabels("Lager A", "", false, 5, false);
        auto* v = items(r);
        bool ok = v && v->size() == 5;
        if (ok)
            for (const auto& s : *v)
                ok = ok && s == "Lager A";
        check(ok, "Lager A, Ende leer, Anzahl 5 -> 5 x Lager A");
    }
    {
        auto r = generateLabels("Lager A", "", false, 1, true, 17);
        auto* v = items(r);
        check(v && v->size() == 17, "Bis Blattende füllen -> 17 Etiketten");
    }
    {
        auto c = expandCopies({"A", "B"}, 3);
        check(c.size() == 6 && c[2] == "A" && c[3] == "B", "Kopien pro Etikett: A,B x3 -> A,A,A,B,B,B");
    }

    {
        auto v = parseMm("6,35");
        check(v && *v == 6.35, "parseMm(\"6,35\") == 6.35");
        auto d = parseMm("6.35");
        check(d && *d == 6.35, "parseMm(\"6.35\") == 6.35");
        check(!parseMm("6,3,5") && !parseMm("abc") && !parseMm(""), "parseMm lehnt ungültige Eingaben ab");
    }

    {
        Setup s;
        s.marginTop = s.marginBottom = s.marginLeft = s.marginRight = 0;
        s.gapH = s.gapV = 0;
        s.labelWidth = 70;
        s.labelHeight = 37;
        s.autoGrid = true;
        Grid g = computeGrid(s);
        check(g.ok() && g.cols == 3 && g.rows == 8 && g.perSheet() == 24, "Raster 70 x 37 mm ohne Ränder -> 3 x 8 = 24");

        s.autoGrid = false;
        s.cols = 4;
        s.rows = 8;
        check(!computeGrid(s).ok(), "Manuelles Raster 4 x 8 mit 70 mm passt nicht -> Fehler");

        RectMm r = cellRect(s, g, 4);
        check(std::fabs(r.x - 70) < 1e-9 && std::fabs(r.y - 37) < 1e-9, "Zelle 5 liegt in Spalte 2, Zeile 2");
    }

    {
        AppConfig c = defaultConfig();
        c.setups.push_back({"Test Ä", Setup{}});
        c.setups[1].setup.autoGrid = false;
        c.setups[1].setup.printerName = "Mein Drucker";
        c.setups[1].setup.italic = true;
        c.setups[1].setup.underline = true;
        c.setups[1].setup.strikeout = true;
        c.setups[1].setup.uppercase = true;
        c.theme = ThemeMode::Dark;
        c.sectionOpen[SecSheet] = false;
        c.sectionOpen[SecSettings] = true;
        std::string text = serializeConfig(c);
        AppConfig back;
        std::string err;
        bool ok = parseConfigText(text, back, err) && back.setups.size() == 2 &&
                  back.setups[0].name == "Serienummern" && back.setups[0].setup == c.setups[0].setup &&
                  back.setups[1].setup == c.setups[1].setup && back.theme == ThemeMode::Dark &&
                  !back.sectionOpen[SecSheet] && back.sectionOpen[SecSettings] && back.sectionOpen[SecFont];
        check(ok, "Konfiguration: Schreiben und Lesen ergibt dieselben Setups");
        check(text.find("breite=15.24") != std::string::npos && text.find("hoehe=6.35") != std::string::npos,
              "Konfiguration: Zahlen mit Punkt, Standard 15.24 x 6.35 mm");
        AppConfig bad;
        check(!parseConfigText("[Setup:X]\nbreite=abc\n", bad, err), "Konfiguration: ungültiger Wert -> beschädigt");
        check(!parseConfigText("[Allgemein]\ntheme=auto\n", bad, err), "Konfiguration: ohne Setup -> beschädigt");
    }

    out(fmt("\r\n%d bestanden, %d fehlgeschlagen\r\n", g_pass, g_fail));
    if (g_allocated)
    {
        out("Taste drücken zum Beenden…\r\n");
        HANDLE in = CreateFileW(L"CONIN$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (in != INVALID_HANDLE_VALUE)
        {
            FlushConsoleInputBuffer(in);
            WaitForSingleObject(in, INFINITE);
            CloseHandle(in);
        }
    }
    return g_fail == 0 ? 0 : 1;
}
