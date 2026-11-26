#include "series.h"

#include "strings_de.h"
#include "util.h"

namespace
{
struct NumberSplit
{
    bool found = false;
    std::string prefix;
    std::string digits;
    std::string suffix;
};

NumberSplit splitLastNumber(const std::string& s)
{
    NumberSplit r;
    size_t end = s.size();
    while (end > 0 && !(s[end - 1] >= '0' && s[end - 1] <= '9'))
        --end;
    if (end == 0)
        return r;
    size_t begin = end;
    while (begin > 0 && s[begin - 1] >= '0' && s[begin - 1] <= '9')
        --begin;
    r.found = true;
    r.prefix = s.substr(0, begin);
    r.digits = s.substr(begin, end - begin);
    r.suffix = s.substr(end);
    return r;
}

bool allDigits(const std::string& s)
{
    if (s.empty())
        return false;
    for (char c : s)
        if (!(c >= '0' && c <= '9'))
            return false;
    return true;
}

constexpr size_t kMaxDigits = 18;

unsigned long long toNumber(const std::string& digits)
{
    unsigned long long v = 0;
    for (char c : digits)
        v = v * 10 + (unsigned long long)(c - '0');
    return v;
}

std::string formatCounter(unsigned long long v, size_t width, bool keepZeros)
{
    std::string s = std::to_string(v);
    if (keepZeros && s.size() < width)
        s.insert(0, width - s.size(), '0');
    return s;
}
} // namespace

bool isSeriesInput(const std::string& start, const std::string& end)
{
    return splitLastNumber(start).found && !trim(end).empty();
}

LabelResult generateLabels(const std::string& start, const std::string& end, bool keepZeros, int count,
                           bool fillSheet, int cellsToSheetEnd)
{
    if (trim(start).empty())
        return std::string(S::ErrStartEmpty);

    if (!isSeriesInput(start, end))
    {
        int n = fillSheet ? cellsToSheetEnd : count;
        if (fillSheet && n < 1)
            return std::string(S::ErrNoCells);
        if (n < 1)
            return std::string(S::ErrCount);
        if (n > kMaxLabels)
            return fmt(S::ErrTooManyFmt, kMaxLabels);
        return std::vector<std::string>((size_t)n, start);
    }

    NumberSplit s = splitLastNumber(start);
    if (s.digits.size() > kMaxDigits)
        return std::string(S::ErrNumberTooLong);

    std::string e = trim(end);
    std::string endDigits;
    if (allDigits(e))
        endDigits = e;
    else
    {
        NumberSplit es = splitLastNumber(e);
        if (!es.found)
            return std::string(S::ErrEndNotNumber);
        if (es.prefix != s.prefix || es.suffix != s.suffix)
            return std::string(S::ErrEndMismatch);
        endDigits = es.digits;
    }
    if (endDigits.size() > kMaxDigits)
        return std::string(S::ErrNumberTooLong);

    unsigned long long first = toNumber(s.digits);
    unsigned long long last = toNumber(endDigits);
    if (last < first)
        return std::string(S::ErrEndLess);
    if (last - first >= (unsigned long long)kMaxLabels)
        return fmt(S::ErrTooManyFmt, kMaxLabels);

    std::vector<std::string> out;
    out.reserve((size_t)(last - first + 1));
    for (unsigned long long v = first; v <= last; ++v)
        out.push_back(s.prefix + formatCounter(v, s.digits.size(), keepZeros) + s.suffix);
    return out;
}

std::vector<std::string> expandCopies(const std::vector<std::string>& labels, int copies)
{
    if (copies <= 1)
        return labels;
    std::vector<std::string> out;
    out.reserve(labels.size() * (size_t)copies);
    for (const auto& l : labels)
        for (int i = 0; i < copies; ++i)
            out.push_back(l);
    return out;
}
