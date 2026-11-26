#pragma once

#include <optional>
#include <string>
#include <vector>

constexpr double kPaperWidthMm = 210.0;
constexpr double kPaperHeightMm = 297.0;
constexpr double kMmPerInch = 25.4;
constexpr double kMmPerPoint = 25.4 / 72.0;

enum class AlignH { Left, Center, Right };
enum class AlignV { Top, Middle, Bottom };

// A named configuration ("Setup"); label contents are not part of it.
struct Setup
{
    double marginTop = 10.0;
    double marginBottom = 10.0;
    double marginLeft = 10.0;
    double marginRight = 10.0;
    double labelWidth = 15.24;
    double labelHeight = 6.35;
    double gapH = 0.0;
    double gapV = 0.0;
    bool autoGrid = true;
    int cols = 1;
    int rows = 1;
    std::string fontName = "Arial";
    double fontSizePt = 5.0;
    bool bold = false;
    bool italic = false;
    bool underline = false;
    bool strikeout = false;
    bool uppercase = false;
    AlignH alignH = AlignH::Center;
    AlignV alignV = AlignV::Middle;
    double paddingMm = 0.3;
    double offsetX = 0.0;
    double offsetY = 0.0;
    std::string printerName;

    bool operator==(const Setup& o) const;
    bool operator!=(const Setup& o) const { return !(*this == o); }
};

struct RectMm
{
    double x = 0, y = 0, w = 0, h = 0;
};

struct Grid
{
    int cols = 0;
    int rows = 0;
    double unusedRight = 0.0;
    double unusedBottom = 0.0;
    std::vector<std::string> errors;

    bool ok() const { return errors.empty() && cols > 0 && rows > 0; }
    int perSheet() const { return cols * rows; }
};

// Accepts "6,35" and "6.35" (surrounding whitespace allowed). Rejects everything else.
std::optional<double> parseMm(const std::string& text);
std::optional<int> parseInt(const std::string& text);

int autoCount(double available, double size, double gap);
Grid computeGrid(const Setup& s);

// Cell rectangle in mm relative to the paper's top-left edge (print offset not included).
// Index is in reading order (left to right, then top to bottom).
RectMm cellRect(const Setup& s, const Grid& g, int indexInSheet);
RectMm textRect(const Setup& s, const RectMm& cell);
RectMm gridArea(const Setup& s);
