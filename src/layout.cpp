#include "layout.h"

#include "strings_de.h"
#include "util.h"

#include <charconv>
#include <cmath>

namespace
{
constexpr double kEps = 1e-6;
}

bool Setup::operator==(const Setup& o) const
{
    return marginTop == o.marginTop && marginBottom == o.marginBottom && marginLeft == o.marginLeft &&
           marginRight == o.marginRight && labelWidth == o.labelWidth && labelHeight == o.labelHeight &&
           gapH == o.gapH && gapV == o.gapV && autoGrid == o.autoGrid && cols == o.cols && rows == o.rows &&
           fontName == o.fontName && fontSizePt == o.fontSizePt && bold == o.bold && italic == o.italic &&
           underline == o.underline && strikeout == o.strikeout && uppercase == o.uppercase && alignH == o.alignH &&
           alignV == o.alignV && paddingMm == o.paddingMm && offsetX == o.offsetX && offsetY == o.offsetY &&
           printerName == o.printerName;
}

std::optional<double> parseMm(const std::string& text)
{
    std::string t = trim(text);
    if (t.empty())
        return std::nullopt;
    int seps = 0;
    for (char& c : t)
    {
        if (c == ',' || c == '.')
        {
            c = '.';
            ++seps;
        }
        else if (!(c >= '0' && c <= '9') && c != '-' && c != '+')
            return std::nullopt;
    }
    if (seps > 1)
        return std::nullopt;
    const char* b = t.data();
    if (*b == '+')
        ++b;
    double v = 0.0;
    auto [ptr, ec] = std::from_chars(b, t.data() + t.size(), v, std::chars_format::fixed);
    if (ec != std::errc() || ptr != t.data() + t.size() || !std::isfinite(v))
        return std::nullopt;
    return v;
}

std::optional<int> parseInt(const std::string& text)
{
    std::string t = trim(text);
    if (t.empty())
        return std::nullopt;
    int v = 0;
    auto [ptr, ec] = std::from_chars(t.data(), t.data() + t.size(), v);
    if (ec != std::errc() || ptr != t.data() + t.size())
        return std::nullopt;
    return v;
}

int autoCount(double available, double size, double gap)
{
    if (size <= 0.0 || available < size - kEps)
        return 0;
    return (int)std::floor((available + gap) / (size + gap) + kEps);
}

static double usedLength(int n, double size, double gap)
{
    return n > 0 ? n * size + (n - 1) * gap : 0.0;
}

Grid computeGrid(const Setup& s)
{
    Grid g;
    if (s.marginTop < 0 || s.marginBottom < 0 || s.marginLeft < 0 || s.marginRight < 0)
        g.errors.push_back(S::ErrMarginNegative);
    if (s.gapH < 0 || s.gapV < 0)
        g.errors.push_back(S::ErrGapNegative);
    if (s.labelWidth <= 0 || s.labelHeight <= 0)
        g.errors.push_back(S::ErrLabelSize);
    if (s.fontSizePt <= 0)
        g.errors.push_back(S::ErrFontSize);
    if (std::fabs(s.offsetX) > 50.0 || std::fabs(s.offsetY) > 50.0)
        g.errors.push_back(S::ErrOffsetRange);
    if (!g.errors.empty())
        return g;

    double availW = kPaperWidthMm - s.marginLeft - s.marginRight;
    double availH = kPaperHeightMm - s.marginTop - s.marginBottom;
    if (availW <= 0 || availH <= 0)
    {
        g.errors.push_back(S::ErrMarginsTooBig);
        return g;
    }
    if (s.labelWidth > availW + kEps || s.labelHeight > availH + kEps)
    {
        g.errors.push_back(S::ErrLabelTooBig);
        return g;
    }
    if (s.paddingMm < 0 || 2 * s.paddingMm >= s.labelWidth || 2 * s.paddingMm >= s.labelHeight)
        g.errors.push_back(S::ErrPaddingTooBig);

    int maxCols = autoCount(availW, s.labelWidth, s.gapH);
    int maxRows = autoCount(availH, s.labelHeight, s.gapV);
    if (s.autoGrid)
    {
        g.cols = maxCols;
        g.rows = maxRows;
    }
    else
    {
        g.cols = s.cols;
        g.rows = s.rows;
        if (s.cols < 1 || s.rows < 1)
            g.errors.push_back(S::ErrManualCounts);
        else if (s.cols > maxCols || s.rows > maxRows)
            g.errors.push_back(fmt(S::ErrManualFitFmt, s.cols, s.rows, maxCols, maxRows));
    }
    g.unusedRight = availW - usedLength(g.cols, s.labelWidth, s.gapH);
    g.unusedBottom = availH - usedLength(g.rows, s.labelHeight, s.gapV);
    return g;
}

RectMm cellRect(const Setup& s, const Grid& g, int indexInSheet)
{
    int cols = g.cols > 0 ? g.cols : 1;
    int col = indexInSheet % cols;
    int row = indexInSheet / cols;
    RectMm r;
    r.x = s.marginLeft + col * (s.labelWidth + s.gapH);
    r.y = s.marginTop + row * (s.labelHeight + s.gapV);
    r.w = s.labelWidth;
    r.h = s.labelHeight;
    return r;
}

RectMm textRect(const Setup& s, const RectMm& cell)
{
    RectMm r = cell;
    r.x += s.paddingMm;
    r.y += s.paddingMm;
    r.w -= 2 * s.paddingMm;
    r.h -= 2 * s.paddingMm;
    if (r.w < 0)
        r.w = 0;
    if (r.h < 0)
        r.h = 0;
    return r;
}

RectMm gridArea(const Setup& s)
{
    RectMm r;
    r.x = s.marginLeft;
    r.y = s.marginTop;
    r.w = kPaperWidthMm - s.marginLeft - s.marginRight;
    r.h = kPaperHeightMm - s.marginTop - s.marginBottom;
    return r;
}
