#include "fonts.h"

#include "layout.h"
#include "util.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <set>

namespace
{
int CALLBACK enumFamilyProc(const LOGFONTW* lf, const TEXTMETRICW*, DWORD, LPARAM lParam)
{
    auto* names = reinterpret_cast<std::set<std::wstring>*>(lParam);
    if (lf->lfFaceName[0] != L'@')
        names->insert(lf->lfFaceName);
    return 1;
}

std::wstring windowsFontsDir()
{
    wchar_t buf[MAX_PATH];
    UINT n = GetWindowsDirectoryW(buf, MAX_PATH);
    std::wstring dir = (n > 0 && n < MAX_PATH) ? std::wstring(buf, n) : std::wstring(L"C:\\Windows");
    return dir + L"\\Fonts\\";
}

bool fileExists(const std::wstring& p)
{
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

std::wstring lower(std::wstring s)
{
    for (auto& c : s)
        c = (wchar_t)towlower(c);
    return s;
}

// Strips " (TrueType)" / " (OpenType)" and splits "A & B" collection names.
std::vector<std::wstring> faceNamesOf(const std::wstring& valueName)
{
    std::wstring n = valueName;
    size_t paren = n.rfind(L" (");
    if (paren != std::wstring::npos)
        n = n.substr(0, paren);
    std::vector<std::wstring> parts;
    size_t pos = 0;
    for (;;)
    {
        size_t amp = n.find(L" & ", pos);
        parts.push_back(n.substr(pos, amp == std::wstring::npos ? std::wstring::npos : amp - pos));
        if (amp == std::wstring::npos)
            break;
        pos = amp + 3;
    }
    return parts;
}

bool searchKey(HKEY root, const std::vector<std::wstring>& wanted, FontFile& out)
{
    HKEY key;
    if (RegOpenKeyExW(root, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Fonts", 0, KEY_READ, &key) !=
        ERROR_SUCCESS)
        return false;
    bool found = false;
    for (const auto& want : wanted)
    {
        for (DWORD i = 0; !found; ++i)
        {
            wchar_t name[512];
            DWORD nameLen = 512;
            wchar_t data[MAX_PATH * 2];
            DWORD dataLen = sizeof(data);
            DWORD type = 0;
            LSTATUS st = RegEnumValueW(key, i, name, &nameLen, nullptr, &type, reinterpret_cast<BYTE*>(data), &dataLen);
            if (st == ERROR_NO_MORE_ITEMS)
                break;
            if (st != ERROR_SUCCESS || type != REG_SZ)
                continue;
            auto faces = faceNamesOf(name);
            for (size_t f = 0; f < faces.size(); ++f)
            {
                if (lower(faces[f]) != want)
                    continue;
                std::wstring file(data, wcsnlen(data, dataLen / sizeof(wchar_t)));
                std::wstring full = (file.find(L'\\') != std::wstring::npos) ? file : windowsFontsDir() + file;
                std::wstring ext = lower(full.substr(full.size() > 4 ? full.size() - 4 : 0));
                if (ext != L".ttf" && ext != L".otf" && ext != L".ttc")
                    continue;
                if (!fileExists(full))
                    continue;
                out.path = full;
                out.index = (ext == L".ttc") ? (int)f : 0;
                found = true;
                break;
            }
        }
        if (found)
            break;
    }
    RegCloseKey(key);
    return found;
}

uint32_t be32(const unsigned char* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
uint16_t be16(const unsigned char* p) { return (uint16_t)(p[0] << 8 | p[1]); }
} // namespace

std::vector<std::string> enumerateFontFamilies()
{
    std::set<std::wstring> names;
    HDC dc = GetDC(nullptr);
    LOGFONTW lf{};
    lf.lfCharSet = DEFAULT_CHARSET;
    EnumFontFamiliesExW(dc, &lf, enumFamilyProc, reinterpret_cast<LPARAM>(&names), 0);
    ReleaseDC(nullptr, dc);
    std::vector<std::string> out;
    for (const auto& n : names)
        out.push_back(narrow(n));
    std::sort(out.begin(), out.end(), [](const std::string& a, const std::string& b) {
        return lower(widen(a)) < lower(widen(b));
    });
    return out;
}

FontFile findFontFile(const std::string& family, bool bold, bool italic)
{
    std::wstring fam = lower(widen(family));
    struct Candidate
    {
        std::wstring name;
        bool italicFace;
    };
    std::vector<Candidate> wanted;
    if (italic)
    {
        if (bold)
            wanted = {{fam + L" bold italic", true}, {fam + L" fett kursiv", true}, {fam + L" bold oblique", true}};
        else
            wanted = {{fam + L" italic", true}, {fam + L" kursiv", true}, {fam + L" oblique", true}};
    }
    // Upright faces (also the fallback for italic; the preview then slants it synthetically).
    if (bold)
        wanted.insert(wanted.end(), {{fam + L" bold", false}, {fam + L" fett", false}, {fam, false}});
    else
        wanted.insert(wanted.end(), {{fam, false}, {fam + L" regular", false}});
    FontFile ff;
    for (const auto& w : wanted)
    {
        std::vector<std::wstring> one{w.name};
        if (searchKey(HKEY_CURRENT_USER, one, ff) || searchKey(HKEY_LOCAL_MACHINE, one, ff))
        {
            ff.exactMatch = true;
            ff.italicFace = w.italicFace;
            return ff;
        }
    }
    const wchar_t* fallback = italic ? (bold ? L"segoeuiz.ttf" : L"segoeuii.ttf") : (bold ? L"segoeuib.ttf" : L"segoeui.ttf");
    ff.path = windowsFontsDir() + fallback;
    ff.italicFace = italic;
    if (!fileExists(ff.path))
    {
        ff.path = windowsFontsDir() + (bold ? L"segoeuib.ttf" : L"segoeui.ttf");
        ff.italicFace = false;
    }
    ff.index = 0;
    ff.exactMatch = false;
    if (!fileExists(ff.path))
        ff.path.clear();
    return ff;
}

double fontHeightPerEm(const std::wstring& path, int index)
{
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return 0.0;
    LARGE_INTEGER size{};
    std::vector<unsigned char> d;
    if (GetFileSizeEx(h, &size) && size.QuadPart > 12 && size.QuadPart < 64 * 1024 * 1024)
    {
        d.resize((size_t)size.QuadPart);
        DWORD read = 0;
        if (!ReadFile(h, d.data(), (DWORD)d.size(), &read, nullptr) || read != d.size())
            d.clear();
    }
    CloseHandle(h);
    if (d.size() < 12)
        return 0.0;

    size_t base = 0;
    if (std::memcmp(d.data(), "ttcf", 4) == 0)
    {
        uint32_t num = be32(&d[8]);
        if ((uint32_t)index >= num || 12 + 4 * (size_t)index + 4 > d.size())
            return 0.0;
        base = be32(&d[12 + 4 * (size_t)index]);
    }
    if (base + 12 > d.size())
        return 0.0;
    uint16_t numTables = be16(&d[base + 4]);
    int unitsPerEm = 0, ascent = 0, descent = 0;
    bool haveHead = false, haveHhea = false;
    for (uint16_t t = 0; t < numTables; ++t)
    {
        size_t rec = base + 12 + 16 * (size_t)t;
        if (rec + 16 > d.size())
            return 0.0;
        uint32_t off = be32(&d[rec + 8]);
        if (std::memcmp(&d[rec], "head", 4) == 0 && off + 20 <= d.size())
        {
            unitsPerEm = be16(&d[off + 18]);
            haveHead = true;
        }
        else if (std::memcmp(&d[rec], "hhea", 4) == 0 && off + 8 <= d.size())
        {
            ascent = (int16_t)be16(&d[off + 4]);
            descent = (int16_t)be16(&d[off + 6]);
            haveHhea = true;
        }
    }
    if (!haveHead || !haveHhea || unitsPerEm <= 0 || ascent - descent <= 0)
        return 0.0;
    return (double)(ascent - descent) / unitsPerEm;
}

HFONT createLabelFont(const Setup& s, int heightPx)
{
    LOGFONTW lf{};
    lf.lfHeight = -heightPx; // negative = em height (point size), not cell height
    lf.lfWeight = s.bold ? FW_BOLD : FW_NORMAL;
    lf.lfItalic = s.italic ? TRUE : FALSE;
    lf.lfUnderline = s.underline ? TRUE : FALSE;
    lf.lfStrikeOut = s.strikeout ? TRUE : FALSE;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfOutPrecision = OUT_TT_PRECIS;
    lf.lfClipPrecision = CLIP_DEFAULT_PRECIS;
    lf.lfQuality = ANTIALIASED_QUALITY;
    lf.lfPitchAndFamily = DEFAULT_PITCH | FF_DONTCARE;
    std::wstring w = widen(s.fontName);
    wcsncpy_s(lf.lfFaceName, LF_FACESIZE, w.c_str(), _TRUNCATE);
    return CreateFontIndirectW(&lf);
}

std::string labelText(const Setup& s, const std::string& raw)
{
    if (!s.uppercase || raw.empty())
        return raw;
    std::wstring w = widen(raw);
    CharUpperBuffW(w.data(), (DWORD)w.size());
    return narrow(w);
}

namespace
{
constexpr double kMeasureDpi = 7200.0;
}

TextMeasurer::TextMeasurer() { dc_ = CreateCompatibleDC(nullptr); }

TextMeasurer::~TextMeasurer()
{
    if (dc_ && oldFont_)
        SelectObject(dc_, oldFont_);
    if (font_)
        DeleteObject(font_);
    if (dc_)
        DeleteDC(dc_);
}

void TextMeasurer::setFont(const Setup& s)
{
    std::string key = s.fontName + "|" + formatNumber(s.fontSizePt, '.') + "|" + (s.bold ? "b" : "r") + (s.italic ? "i" : "u");
    if (key == key_ && font_)
        return;
    key_ = key;
    cache_.clear();
    if (dc_ && oldFont_)
        SelectObject(dc_, oldFont_);
    oldFont_ = nullptr;
    if (font_)
        DeleteObject(font_);
    int px = (int)std::lround(s.fontSizePt * kMeasureDpi / 72.0);
    font_ = createLabelFont(s, std::max(px, 1));
    if (dc_ && font_)
        oldFont_ = SelectObject(dc_, font_);
}

SizeMm TextMeasurer::measure(const std::string& text)
{
    auto it = cache_.find(text);
    if (it != cache_.end())
        return it->second;
    SizeMm r;
    if (dc_ && font_ && !text.empty())
    {
        std::wstring w = widen(text);
        RECT rc{0, 0, 0, 0};
        DrawTextW(dc_, w.c_str(), (int)w.size(), &rc, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX);
        r.w = (rc.right - rc.left) / kMeasureDpi * kMmPerInch;
        r.h = (rc.bottom - rc.top) / kMeasureDpi * kMmPerInch;
    }
    cache_[text] = r;
    return r;
}
