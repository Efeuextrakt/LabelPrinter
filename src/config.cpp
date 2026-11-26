#include "config.h"

#include "strings_de.h"
#include "util.h"

#include <windows.h>

#include <sstream>

namespace
{
const char* kSectionGeneral = "Allgemein";
const char* kSetupPrefix = "Setup:";

const char* alignHToStr(AlignH a)
{
    switch (a)
    {
    case AlignH::Left:
        return "links";
    case AlignH::Right:
        return "rechts";
    default:
        return "mitte";
    }
}

const char* alignVToStr(AlignV a)
{
    switch (a)
    {
    case AlignV::Top:
        return "oben";
    case AlignV::Bottom:
        return "unten";
    default:
        return "mitte";
    }
}

const char* themeToStr(ThemeMode t)
{
    switch (t)
    {
    case ThemeMode::Light:
        return "hell";
    case ThemeMode::Dark:
        return "dunkel";
    default:
        return "auto";
    }
}

std::string num(double v) { return formatNumber(v, '.'); }

// Returns false if the value is invalid for a known key. Unknown keys are ignored.
bool applySetupKey(Setup& s, const std::string& key, const std::string& value)
{
    auto setD = [&](double& dst) {
        auto v = parseMm(value);
        if (!v)
            return false;
        dst = *v;
        return true;
    };
    auto setI = [&](int& dst) {
        auto v = parseInt(value);
        if (!v)
            return false;
        dst = *v;
        return true;
    };
    auto setB = [&](bool& dst) {
        if (value == "1")
            dst = true;
        else if (value == "0")
            dst = false;
        else
            return false;
        return true;
    };

    if (key == "oben") return setD(s.marginTop);
    if (key == "unten") return setD(s.marginBottom);
    if (key == "links") return setD(s.marginLeft);
    if (key == "rechts") return setD(s.marginRight);
    if (key == "breite") return setD(s.labelWidth);
    if (key == "hoehe") return setD(s.labelHeight);
    if (key == "abstandHorizontal") return setD(s.gapH);
    if (key == "abstandVertikal") return setD(s.gapV);
    if (key == "spalten") return setI(s.cols);
    if (key == "zeilen") return setI(s.rows);
    if (key == "schriftgroesse") return setD(s.fontSizePt);
    if (key == "fett") return setB(s.bold);
    if (key == "kursiv") return setB(s.italic);
    if (key == "unterstrichen") return setB(s.underline);
    if (key == "durchgestrichen") return setB(s.strikeout);
    if (key == "grossbuchstaben") return setB(s.uppercase);
    if (key == "innenabstand") return setD(s.paddingMm);
    if (key == "versatzX") return setD(s.offsetX);
    if (key == "versatzY") return setD(s.offsetY);
    if (key == "schriftart")
    {
        s.fontName = value;
        return !value.empty();
    }
    if (key == "drucker")
    {
        s.printerName = value;
        return true;
    }
    if (key == "raster")
    {
        if (value == "auto")
            s.autoGrid = true;
        else if (value == "manuell")
            s.autoGrid = false;
        else
            return false;
        return true;
    }
    if (key == "ausrichtungHorizontal")
    {
        if (value == "links") s.alignH = AlignH::Left;
        else if (value == "mitte") s.alignH = AlignH::Center;
        else if (value == "rechts") s.alignH = AlignH::Right;
        else return false;
        return true;
    }
    if (key == "ausrichtungVertikal")
    {
        if (value == "oben") s.alignV = AlignV::Top;
        else if (value == "mitte") s.alignV = AlignV::Middle;
        else if (value == "unten") s.alignV = AlignV::Bottom;
        else return false;
        return true;
    }
    return true;
}

const char* const kSectionKeys[SectionCount] = {"offenSetup",   "offenBlatt",   "offenEtikett",
                                                "offenSchrift", "offenDrucken", "offenEinstellungen"};

bool applyGeneralKey(AppConfig& c, const std::string& key, const std::string& value)
{
    auto setI = [&](int& dst) {
        auto v = parseInt(value);
        if (!v)
            return false;
        dst = *v;
        return true;
    };
    if (key == "letztesSetup")
    {
        c.lastSetup = value;
        return true;
    }
    if (key == "theme")
    {
        if (value == "auto") c.theme = ThemeMode::Auto;
        else if (value == "hell") c.theme = ThemeMode::Light;
        else if (value == "dunkel") c.theme = ThemeMode::Dark;
        else return false;
        return true;
    }
    if (key == "fensterX") { c.hasWindowRect = true; return setI(c.winX); }
    if (key == "fensterY") { c.hasWindowRect = true; return setI(c.winY); }
    if (key == "fensterBreite") { c.hasWindowRect = true; return setI(c.winW); }
    if (key == "fensterHoehe") { c.hasWindowRect = true; return setI(c.winH); }
    if (key == "fensterMaximiert")
    {
        if (value == "1") c.winMaximized = true;
        else if (value == "0") c.winMaximized = false;
        else return false;
        return true;
    }
    for (int i = 0; i < SectionCount; ++i)
    {
        if (key != kSectionKeys[i])
            continue;
        if (value == "1") c.sectionOpen[i] = true;
        else if (value == "0") c.sectionOpen[i] = false;
        else return false;
        return true;
    }
    return true;
}

bool readFile(const std::wstring& path, std::string& out)
{
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    LARGE_INTEGER size{};
    bool ok = GetFileSizeEx(h, &size) && size.QuadPart < 16 * 1024 * 1024;
    if (ok)
    {
        out.resize((size_t)size.QuadPart);
        DWORD read = 0;
        ok = out.empty() || (ReadFile(h, out.data(), (DWORD)out.size(), &read, nullptr) && read == out.size());
    }
    CloseHandle(h);
    return ok;
}
} // namespace

std::wstring configPath()
{
    std::wstring buf(MAX_PATH, L'\0');
    for (;;)
    {
        DWORD n = GetModuleFileNameW(nullptr, buf.data(), (DWORD)buf.size());
        if (n == 0)
            return L"LabelPrinter.ini";
        if (n < buf.size())
        {
            buf.resize(n);
            break;
        }
        buf.resize(buf.size() * 2);
    }
    size_t slash = buf.find_last_of(L"\\/");
    std::wstring dir = slash == std::wstring::npos ? std::wstring() : buf.substr(0, slash + 1);
    return dir + L"LabelPrinter.ini";
}

Setup defaultSetup()
{
    return Setup{}; // 15.24 × 6.35 mm, 10 mm margins, no gaps, auto grid, Arial 5 pt.
}

AppConfig defaultConfig()
{
    AppConfig c;
    c.setups.push_back({S::DefaultSetupName, defaultSetup()});
    c.lastSetup = S::DefaultSetupName;
    return c;
}

int findSetup(const AppConfig& cfg, const std::string& name)
{
    for (size_t i = 0; i < cfg.setups.size(); ++i)
        if (cfg.setups[i].name == name)
            return (int)i;
    return -1;
}

bool parseConfigText(const std::string& textIn, AppConfig& out, std::string& error)
{
    AppConfig c;
    std::string text = textIn;
    if (text.size() >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB &&
        (unsigned char)text[2] == 0xBF)
        text.erase(0, 3);

    enum class Sec { None, General, Setup, Unknown } sec = Sec::None;
    Setup* cur = nullptr;
    std::istringstream in(text);
    std::string raw;
    int lineNo = 0;
    while (std::getline(in, raw))
    {
        ++lineNo;
        std::string line = trim(raw);
        if (line.empty() || line[0] == ';' || line[0] == '#')
            continue;
        if (line.front() == '[')
        {
            if (line.back() != ']')
            {
                error = fmt(S::CfgErrLineFmt, lineNo, S::CfgErrSyntax);
                return false;
            }
            std::string name = line.substr(1, line.size() - 2);
            if (name == kSectionGeneral)
                sec = Sec::General;
            else if (name.rfind(kSetupPrefix, 0) == 0)
            {
                std::string setupName = trim(name.substr(std::char_traits<char>::length(kSetupPrefix)));
                if (setupName.empty() || findSetup(c, setupName) >= 0)
                {
                    error = fmt(S::CfgErrLineFmt, lineNo, S::CfgErrSetupName);
                    return false;
                }
                c.setups.push_back({setupName, Setup{}});
                cur = &c.setups.back().setup;
                sec = Sec::Setup;
            }
            else
                sec = Sec::Unknown;
            continue;
        }
        size_t eq = line.find('=');
        if (eq == std::string::npos || eq == 0)
        {
            error = fmt(S::CfgErrLineFmt, lineNo, S::CfgErrSyntax);
            return false;
        }
        std::string key = trim(line.substr(0, eq));
        std::string value = trim(line.substr(eq + 1));
        bool ok = true;
        switch (sec)
        {
        case Sec::None:
            error = fmt(S::CfgErrLineFmt, lineNo, S::CfgErrNoSection);
            return false;
        case Sec::General:
            ok = applyGeneralKey(c, key, value);
            break;
        case Sec::Setup:
            ok = applySetupKey(*cur, key, value);
            break;
        case Sec::Unknown:
            break;
        }
        if (!ok)
        {
            error = fmt(S::CfgErrLineFmt, lineNo, fmt(S::CfgErrValueFmt, key.c_str()).c_str());
            return false;
        }
    }
    if (c.setups.empty())
    {
        error = S::CfgErrNoSetups;
        return false;
    }
    out = std::move(c);
    return true;
}

std::string serializeConfig(const AppConfig& cfg)
{
    std::string o;
    auto kv = [&](const char* k, const std::string& v) {
        o += k;
        o += '=';
        o += v;
        o += "\r\n";
    };
    o += "; LabelPrinter-Konfiguration. Zahlen immer mit Punkt, Maße in mm, Schriftgröße in pt.\r\n";
    o += "[Allgemein]\r\n";
    kv("letztesSetup", cfg.lastSetup);
    kv("theme", themeToStr(cfg.theme));
    if (cfg.hasWindowRect)
    {
        kv("fensterX", std::to_string(cfg.winX));
        kv("fensterY", std::to_string(cfg.winY));
        kv("fensterBreite", std::to_string(cfg.winW));
        kv("fensterHoehe", std::to_string(cfg.winH));
        kv("fensterMaximiert", cfg.winMaximized ? "1" : "0");
    }
    o += "; Bereiche links: 1 = aufgeklappt, 0 = zugeklappt\r\n";
    for (int i = 0; i < SectionCount; ++i)
        kv(kSectionKeys[i], cfg.sectionOpen[i] ? "1" : "0");
    for (const auto& ns : cfg.setups)
    {
        const Setup& s = ns.setup;
        o += "\r\n[Setup:" + ns.name + "]\r\n";
        kv("oben", num(s.marginTop));
        kv("unten", num(s.marginBottom));
        kv("links", num(s.marginLeft));
        kv("rechts", num(s.marginRight));
        kv("breite", num(s.labelWidth));
        kv("hoehe", num(s.labelHeight));
        kv("abstandHorizontal", num(s.gapH));
        kv("abstandVertikal", num(s.gapV));
        kv("raster", s.autoGrid ? "auto" : "manuell");
        kv("spalten", std::to_string(s.cols));
        kv("zeilen", std::to_string(s.rows));
        kv("schriftart", s.fontName);
        kv("schriftgroesse", num(s.fontSizePt));
        kv("fett", s.bold ? "1" : "0");
        kv("kursiv", s.italic ? "1" : "0");
        kv("unterstrichen", s.underline ? "1" : "0");
        kv("durchgestrichen", s.strikeout ? "1" : "0");
        kv("grossbuchstaben", s.uppercase ? "1" : "0");
        kv("ausrichtungHorizontal", alignHToStr(s.alignH));
        kv("ausrichtungVertikal", alignVToStr(s.alignV));
        kv("innenabstand", num(s.paddingMm));
        kv("versatzX", num(s.offsetX));
        kv("versatzY", num(s.offsetY));
        kv("drucker", s.printerName);
    }
    return o;
}

bool saveConfig(const std::wstring& path, const AppConfig& cfg, std::string& error)
{
    std::string data = serializeConfig(cfg);
    std::wstring tmp = path + L".tmp";
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
    {
        error = S::CfgErrWrite;
        return false;
    }
    DWORD written = 0;
    bool ok = WriteFile(h, data.data(), (DWORD)data.size(), &written, nullptr) && written == data.size();
    ok = FlushFileBuffers(h) && ok;
    CloseHandle(h);
    if (!ok)
    {
        DeleteFileW(tmp.c_str());
        error = S::CfgErrWrite;
        return false;
    }
    if (!MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    {
        DeleteFileW(tmp.c_str());
        error = S::CfgErrReplace;
        return false;
    }
    return true;
}

LoadStatus loadConfig(const std::wstring& path, AppConfig& out, std::string& detail)
{
    detail.clear();
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
    {
        out = defaultConfig();
        std::string err;
        if (!saveConfig(path, out, err))
            detail = err;
        return LoadStatus::Created;
    }
    std::string text;
    std::string err;
    if (!readFile(path, text))
        err = S::CfgErrRead;
    else if (parseConfigText(text, out, err))
        return LoadStatus::Ok;

    detail = err;
    CopyFileW(path.c_str(), (path + L".bak").c_str(), FALSE);
    out = defaultConfig();
    std::string saveErr;
    saveConfig(path, out, saveErr);
    return LoadStatus::Corrupt;
}
