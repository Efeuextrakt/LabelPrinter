#pragma once

#include "layout.h"
#include "theme.h"

#include <string>
#include <vector>

struct NamedSetup
{
    std::string name;
    Setup setup;
};

// Collapsible sections of the settings panel; their open state is remembered in [Allgemein].
enum Section { SecSetup, SecSheet, SecLabel, SecFont, SecPrint, SecSettings, SectionCount };

struct AppConfig
{
    std::vector<NamedSetup> setups;
    std::string lastSetup;
    ThemeMode theme = ThemeMode::Auto;
    bool hasWindowRect = false;
    int winX = 0, winY = 0, winW = 0, winH = 0;
    bool winMaximized = false;
    bool sectionOpen[SectionCount] = {true, true, true, true, true, false};
};

enum class LoadStatus { Ok, Created, Corrupt };

// LabelPrinter.ini next to the executable (GetModuleFileNameW, never the working directory).
std::wstring configPath();

Setup defaultSetup();
AppConfig defaultConfig();

// Text level (pure, used by the self-tests). Numbers are always written with a dot.
bool parseConfigText(const std::string& text, AppConfig& out, std::string& error);
std::string serializeConfig(const AppConfig& cfg);

// Missing file: creates the default. Corrupt file: kept as .bak, default written and loaded.
LoadStatus loadConfig(const std::wstring& path, AppConfig& out, std::string& detail);
// Atomic: writes <path>.tmp, then MoveFileExW(MOVEFILE_REPLACE_EXISTING).
bool saveConfig(const std::wstring& path, const AppConfig& cfg, std::string& error);

int findSetup(const AppConfig& cfg, const std::string& name);
