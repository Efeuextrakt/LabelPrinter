#include "print.h"

#include "fonts.h"
#include "strings_de.h"
#include "util.h"

#include <commdlg.h>
#include <winspool.h>

#include <cmath>

namespace
{
// mm on paper -> device units, relative to the printable area origin.
struct DeviceMap
{
    double dpiX = 600, dpiY = 600;
    double physOffX = 0, physOffY = 0;
    double userOffX = 0, userOffY = 0;

    int x(double mm) const { return (int)std::lround((mm + userOffX) / kMmPerInch * dpiX - physOffX); }
    int y(double mm) const { return (int)std::lround((mm + userOffY) / kMmPerInch * dpiY - physOffY); }
    RECT rect(const RectMm& r) const { return RECT{x(r.x), y(r.y), x(r.x + r.w), y(r.y + r.h)}; }
};

HDC createA4PrinterDC(const std::string& printer, std::string& error)
{
    std::wstring name = widen(printer);
    HANDLE hp = nullptr;
    if (printer.empty() || !OpenPrinterW(name.data(), &hp, nullptr))
    {
        error = fmt(S::ErrPrinterNotFoundFmt, printer.c_str());
        return nullptr;
    }
    HDC dc = nullptr;
    LONG size = DocumentPropertiesW(nullptr, hp, name.data(), nullptr, nullptr, 0);
    if (size > 0)
    {
        std::vector<BYTE> buf((size_t)size);
        auto* dm = reinterpret_cast<DEVMODEW*>(buf.data());
        if (DocumentPropertiesW(nullptr, hp, name.data(), dm, nullptr, DM_OUT_BUFFER) == IDOK)
        {
            dm->dmFields |= DM_PAPERSIZE | DM_ORIENTATION | DM_SCALE;
            dm->dmFields &= ~(DWORD)(DM_PAPERLENGTH | DM_PAPERWIDTH);
            dm->dmPaperSize = DMPAPER_A4;
            dm->dmOrientation = DMORIENT_PORTRAIT;
            dm->dmScale = 100;
            DocumentPropertiesW(nullptr, hp, name.data(), dm, dm, DM_IN_BUFFER | DM_OUT_BUFFER);
            dc = CreateDCW(L"WINSPOOL", name.c_str(), nullptr, dm);
        }
    }
    ClosePrinter(hp);
    if (!dc)
        error = S::ErrPrinterDc;
    return dc;
}

DeviceMap makeMap(HDC dc, const Setup& s)
{
    DeviceMap m;
    m.dpiX = GetDeviceCaps(dc, LOGPIXELSX);
    m.dpiY = GetDeviceCaps(dc, LOGPIXELSY);
    m.physOffX = GetDeviceCaps(dc, PHYSICALOFFSETX);
    m.physOffY = GetDeviceCaps(dc, PHYSICALOFFSETY);
    m.userOffX = s.offsetX;
    m.userOffY = s.offsetY;
    return m;
}

HPEN hairlinePen(const DeviceMap& m)
{
    int w = std::max(1, (int)std::lround(0.1 / kMmPerInch * m.dpiX));
    return CreatePen(PS_SOLID, w, RGB(0, 0, 0));
}

void outline(HDC dc, const RECT& r)
{
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
    Rectangle(dc, r.left, r.top, r.right, r.bottom);
    SelectObject(dc, oldBrush);
}

void line(HDC dc, int x0, int y0, int x1, int y1)
{
    MoveToEx(dc, x0, y0, nullptr);
    LineTo(dc, x1, y1);
}

UINT drawFlags(const Setup& s)
{
    UINT f = DT_SINGLELINE | DT_NOPREFIX | DT_NOCLIP;
    f |= s.alignH == AlignH::Left ? DT_LEFT : s.alignH == AlignH::Right ? DT_RIGHT : DT_CENTER;
    f |= s.alignV == AlignV::Top ? DT_TOP : s.alignV == AlignV::Bottom ? DT_BOTTOM : DT_VCENTER;
    return f;
}

template <typename DrawFn>
bool runJob(const Setup& s, const std::wstring& jobName, std::string& error, DrawFn draw)
{
    HDC dc = createA4PrinterDC(s.printerName, error);
    if (!dc)
        return false;
    DOCINFOW di{};
    di.cbSize = sizeof(di);
    di.lpszDocName = jobName.c_str();
    bool ok = false;
    if (StartDocW(dc, &di) <= 0)
        error = S::ErrStartDoc;
    else if (StartPage(dc) <= 0)
    {
        error = S::ErrPage;
        AbortDoc(dc);
    }
    else
    {
        draw(dc, makeMap(dc, s));
        if (EndPage(dc) <= 0)
        {
            error = S::ErrPage;
            AbortDoc(dc);
        }
        else
            ok = EndDoc(dc) > 0;
        if (!ok && error.empty())
            error = S::ErrPage;
    }
    DeleteDC(dc);
    return ok;
}
} // namespace

bool choosePrinter(HWND owner, std::string& printerName, std::string& error)
{
    error.clear();
    PRINTDLGEXW pd{};
    pd.lStructSize = sizeof(pd);
    pd.hwndOwner = owner;
    pd.Flags = PD_NOPAGENUMS | PD_NOSELECTION | PD_NOCURRENTPAGE | PD_USEDEVMODECOPIESANDCOLLATE;
    pd.nCopies = 1;
    pd.nStartPage = START_PAGE_GENERAL;

    if (!printerName.empty())
    {
        // Preselect the remembered printer.
        std::wstring w = widen(printerName);
        size_t bytes = sizeof(DEVNAMES) + (w.size() + 4) * sizeof(wchar_t);
        pd.hDevNames = GlobalAlloc(GHND, bytes);
        if (auto* dn = static_cast<DEVNAMES*>(GlobalLock(pd.hDevNames)))
        {
            auto* chars = reinterpret_cast<wchar_t*>(dn);
            WORD off = (WORD)((sizeof(DEVNAMES) + sizeof(wchar_t) - 1) / sizeof(wchar_t));
            dn->wDriverOffset = off;
            chars[off] = L'\0';
            dn->wDeviceOffset = (WORD)(off + 1);
            wcscpy_s(chars + off + 1, w.size() + 1, w.c_str());
            dn->wOutputOffset = (WORD)(off + 1 + w.size() + 1);
            chars[dn->wOutputOffset] = L'\0';
            GlobalUnlock(pd.hDevNames);
        }
    }

    HRESULT hr = PrintDlgExW(&pd);
    bool picked = false;
    if (FAILED(hr))
        error = fmt(S::ErrPrintDlgFmt, (unsigned)hr);
    else if (pd.dwResultAction != PD_RESULT_CANCEL && pd.hDevNames)
    {
        if (auto* dn = static_cast<DEVNAMES*>(GlobalLock(pd.hDevNames)))
        {
            printerName = narrow(reinterpret_cast<wchar_t*>(dn) + dn->wDeviceOffset);
            picked = !printerName.empty();
            GlobalUnlock(pd.hDevNames);
        }
    }
    if (pd.hDevMode)
        GlobalFree(pd.hDevMode);
    if (pd.hDevNames)
        GlobalFree(pd.hDevNames);
    return picked;
}

bool printSheet(const Setup& s, const Grid& g, const std::vector<std::string>& sheetTexts, bool borders,
                const std::wstring& jobName, std::string& error)
{
    error.clear();
    return runJob(s, jobName, error, [&](HDC dc, const DeviceMap& m) {
        int fontPx = std::max(1, (int)std::lround(s.fontSizePt * m.dpiY / 72.0));
        HFONT font = createLabelFont(s, fontPx);
        HGDIOBJ oldFont = SelectObject(dc, font);
        HPEN pen = hairlinePen(m);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(0, 0, 0));
        UINT flags = drawFlags(s);

        int n = std::min<int>(g.perSheet(), (int)sheetTexts.size());
        for (int i = 0; i < g.perSheet(); ++i)
        {
            RectMm cell = cellRect(s, g, i);
            RECT rc = m.rect(cell);
            if (borders)
                outline(dc, rc);
            if (i >= n || sheetTexts[(size_t)i].empty())
                continue;
            RECT tr = m.rect(textRect(s, cell));
            std::wstring w = widen(labelText(s, sheetTexts[(size_t)i]));
            int saved = SaveDC(dc);
            IntersectClipRect(dc, rc.left, rc.top, rc.right, rc.bottom); // clip to the label
            DrawTextW(dc, w.c_str(), (int)w.size(), &tr, flags);
            RestoreDC(dc, saved);
        }
        SelectObject(dc, oldPen);
        SelectObject(dc, oldFont);
        DeleteObject(pen);
        DeleteObject(font);
    });
}

bool printCalibration(const Setup& s, const Grid& g, const std::wstring& jobName, std::string& error)
{
    error.clear();
    return runJob(s, jobName, error, [&](HDC dc, const DeviceMap& m) {
        HPEN pen = hairlinePen(m);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        for (int i = 0; i < g.perSheet(); ++i)
            outline(dc, m.rect(cellRect(s, g, i)));

        // Crosses 10 mm from each paper edge (measure these to determine the offset).
        const double d = 10.0, arm = 5.0;
        const double cx[2] = {d, kPaperWidthMm - d};
        const double cy[2] = {d, kPaperHeightMm - d};
        for (double x : cx)
            for (double y : cy)
            {
                line(dc, m.x(x - arm), m.y(y), m.x(x + arm), m.y(y));
                line(dc, m.x(x), m.y(y - arm), m.x(x), m.y(y + arm));
            }

        // L-shaped corner marks just outside the label grid area.
        if (g.cols > 0 && g.rows > 0)
        {
            RectMm first = cellRect(s, g, 0);
            RectMm last = cellRect(s, g, g.perSheet() - 1);
            double l = first.x, t = first.y, r = last.x + last.w, b = last.y + last.h;
            const double gap = 1.0, len = 4.0;
            auto corner = [&](double x, double y, double sx, double sy) {
                line(dc, m.x(x + sx * gap), m.y(y), m.x(x + sx * (gap + len)), m.y(y));
                line(dc, m.x(x), m.y(y + sy * gap), m.x(x), m.y(y + sy * (gap + len)));
            };
            corner(l, t, -1, -1);
            corner(r, t, 1, -1);
            corner(l, b, -1, 1);
            corner(r, b, 1, 1);
        }
        SelectObject(dc, oldPen);
        DeleteObject(pen);
    });
}
