#pragma once

#include "layout.h"

#include <windows.h>

#include <string>
#include <vector>

// Shows PrintDlgExW. Returns true and sets `printerName` when the user picked a printer.
// Returns false on cancel (error empty) or failure (error set).
bool choosePrinter(HWND owner, std::string& printerName, std::string& error);

// Prints exactly one sheet (one GDI document with one page) on A4 at 100 %.
// `sheetTexts` holds grid.perSheet() entries in reading order; empty strings stay blank.
bool printSheet(const Setup& setup, const Grid& grid, const std::vector<std::string>& sheetTexts, bool borders,
                const std::wstring& jobName, std::string& error);

// Cell outlines plus corner marks only, to verify the print offset.
bool printCalibration(const Setup& setup, const Grid& grid, const std::wstring& jobName, std::string& error);
