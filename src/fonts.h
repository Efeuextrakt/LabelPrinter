#pragma once

#include "layout.h"

#include <windows.h>

#include <string>
#include <unordered_map>
#include <vector>

// Installed font families (EnumFontFamiliesExW), sorted, without vertical "@" variants.
std::vector<std::string> enumerateFontFamilies();

struct FontFile
{
    std::wstring path;
    int index = 0; // face index inside a .ttc collection
    bool exactMatch = false;
    bool italicFace = false; // false if italic was requested but only an upright face exists
};

// Looks up the font file for a family/style via the Windows font registry (HKLM + HKCU).
// Falls back to Segoe UI (exactMatch = false) if nothing matches.
FontFile findFontFile(const std::string& family, bool bold, bool italic);

// ImGui sizes fonts by (hhea ascent - descent); GDI and points use the em square.
// Returns (ascent - descent) / unitsPerEm from the file, or 0 on failure.
double fontHeightPerEm(const std::wstring& path, int index);

struct SizeMm
{
    double w = 0, h = 0;
};

// Measures single-line text with GDI (DT_CALCRECT) at a high virtual resolution,
// so results are in physical mm and match what DrawTextW prints.
class TextMeasurer
{
public:
    TextMeasurer();
    ~TextMeasurer();
    TextMeasurer(const TextMeasurer&) = delete;
    TextMeasurer& operator=(const TextMeasurer&) = delete;

    void setFont(const Setup& s);
    SizeMm measure(const std::string& text);

private:
    HDC dc_ = nullptr;
    HFONT font_ = nullptr;
    HGDIOBJ oldFont_ = nullptr;
    std::string key_;
    std::unordered_map<std::string, SizeMm> cache_;
};

// LOGFONT-compatible font creation shared by measuring and printing (family, bold, italic,
// underline, strikeout from the setup; heightPx is the em height).
HFONT createLabelFont(const Setup& s, int heightPx);

// The text as it is printed (e.g. converted to upper case if the setup asks for it).
std::string labelText(const Setup& s, const std::string& raw);
