#pragma once

#include <string>
#include <variant>
#include <vector>

constexpr int kMaxLabels = 100000;

using LabelResult = std::variant<std::vector<std::string>, std::string /*error*/>;

// Series mode: Start contains a number and End is not blank.
bool isSeriesInput(const std::string& start, const std::string& end);

// Pure function. Series: the last number in `start` counts up to `end` (plain number or full form
// with identical prefix/suffix). Plain text: `start` repeated `count` times, or `cellsToSheetEnd`
// times when `fillSheet` is set.
LabelResult generateLabels(const std::string& start, const std::string& end, bool keepZeros, int count,
                           bool fillSheet, int cellsToSheetEnd = 0);

// Repeats every label `copies` times in place (A,B -> A,A,B,B).
std::vector<std::string> expandCopies(const std::vector<std::string>& labels, int copies);
