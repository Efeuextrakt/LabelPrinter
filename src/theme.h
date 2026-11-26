#pragma once

#include <windows.h>

enum class ThemeMode { Auto, Light, Dark };

// Reads HKCU\...\Themes\Personalize\AppsUseLightTheme (missing value = light).
bool windowsUsesLightTheme();
bool themeIsDark(ThemeMode mode);

// Applies ImGui colors and the matching DWM title bar. Returns true if dark.
bool applyTheme(HWND hwnd, ThemeMode mode);

// Resets the style (sizes, rounding) for the given DPI scale and re-applies the colors.
void rebuildStyle(HWND hwnd, ThemeMode mode, float dpiScale);
