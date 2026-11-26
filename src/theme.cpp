#include "theme.h"

#include "imgui.h"

#include <dwmapi.h>

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

bool windowsUsesLightTheme()
{
    DWORD value = 1;
    DWORD size = sizeof(value);
    LSTATUS st = RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                              L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &value, &size);
    if (st != ERROR_SUCCESS)
        return true;
    return value != 0;
}

bool themeIsDark(ThemeMode mode)
{
    switch (mode)
    {
    case ThemeMode::Light:
        return false;
    case ThemeMode::Dark:
        return true;
    default:
        return !windowsUsesLightTheme();
    }
}

bool applyTheme(HWND hwnd, ThemeMode mode)
{
    bool dark = themeIsDark(mode);
    if (dark)
        ImGui::StyleColorsDark();
    else
        ImGui::StyleColorsLight();

    if (hwnd)
    {
        BOOL useDark = dark ? TRUE : FALSE;
        if (FAILED(DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &useDark, sizeof(useDark))))
            DwmSetWindowAttribute(hwnd, 19, &useDark, sizeof(useDark)); // Windows 10 before 20H1
    }
    return dark;
}

void rebuildStyle(HWND hwnd, ThemeMode mode, float dpiScale)
{
    ImGuiStyle& style = ImGui::GetStyle();
    style = ImGuiStyle();
    style.FontSizeBase = 16.0f;
    style.WindowRounding = 0.0f;
    style.FrameRounding = 3.0f;
    style.GrabRounding = 3.0f;
    style.ChildRounding = 3.0f;
    style.PopupRounding = 3.0f;
    style.ItemSpacing = ImVec2(8.0f, 5.0f);
    applyTheme(hwnd, mode);
    style.ScaleAllSizes(dpiScale);
    style.FontScaleDpi = dpiScale;
}
