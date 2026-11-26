#pragma once

#include <windows.h>

#include <cstdio>
#include <string>

inline std::wstring widen(const std::string& s)
{
    if (s.empty())
        return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w((size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}

inline std::string narrow(const std::wstring& w)
{
    if (w.empty())
        return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s((size_t)n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}

inline std::string trim(const std::string& s)
{
    const char* ws = " \t\r\n";
    size_t b = s.find_first_not_of(ws);
    if (b == std::string::npos)
        return {};
    size_t e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

// Locale-independent number formatting: at most 4 decimals, trailing zeros removed.
inline std::string formatNumber(double v, char decimalSep)
{
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.4f", v);
    std::string s = buf;
    for (char& c : s)
        if (c == ',')
            c = '.';
    if (s.find('.') != std::string::npos)
    {
        while (!s.empty() && s.back() == '0')
            s.pop_back();
        if (!s.empty() && s.back() == '.')
            s.pop_back();
    }
    if (s == "-0")
        s = "0";
    for (char& c : s)
        if (c == '.')
            c = decimalSep;
    return s;
}

// Decimal separator from the user's Windows regional settings (e.g. de-DE ',', de-CH '.').
// Only ',' and '.' are supported by the parser; anything else falls back to '.'.
inline char userDecimalSeparator()
{
    wchar_t buf[8] = {};
    if (GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_SDECIMAL, buf, 8) > 0 && buf[0] == L',' && buf[1] == L'\0')
        return ',';
    return '.';
}

template <typename... Args>
std::string fmt(const char* format, Args... args)
{
    int n = std::snprintf(nullptr, 0, format, args...);
    if (n <= 0)
        return {};
    std::string s((size_t)n + 1, '\0');
    std::snprintf(s.data(), s.size(), format, args...);
    s.resize((size_t)n);
    return s;
}
