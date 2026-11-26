#include "config.h"
#include "fonts.h"
#include "layout.h"
#include "print.h"
#include "series.h"
#include "strings_de.h"
#include "theme.h"
#include "util.h"
#include "version.h"

#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include "imgui_internal.h" // RenderTextEllipsis

#include <windows.h>
#include <d3d11.h>

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <cstring>
#include <cwchar>
#include <map>
#include <set>
#include <unordered_map>

int runSelfTests();
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// ---------------------------------------------------------------------------------------------
// Direct3D 11
// ---------------------------------------------------------------------------------------------
static ID3D11Device* g_device = nullptr;
static ID3D11DeviceContext* g_context = nullptr;
static IDXGISwapChain* g_swapChain = nullptr;
static ID3D11RenderTargetView* g_rtv = nullptr;
static bool g_swapChainOccluded = false;
static UINT g_resizeWidth = 0, g_resizeHeight = 0;

static void createRenderTarget()
{
    ID3D11Texture2D* backBuffer = nullptr;
    if (SUCCEEDED(g_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer))) && backBuffer)
    {
        g_device->CreateRenderTargetView(backBuffer, nullptr, &g_rtv);
        backBuffer->Release();
    }
}

static void cleanupRenderTarget()
{
    if (g_rtv)
    {
        g_rtv->Release();
        g_rtv = nullptr;
    }
}

static void cleanupDeviceD3D()
{
    cleanupRenderTarget();
    if (g_swapChain) { g_swapChain->Release(); g_swapChain = nullptr; }
    if (g_context) { g_context->Release(); g_context = nullptr; }
    if (g_device) { g_device->Release(); g_device = nullptr; }
}

static bool createDeviceD3D(HWND hwnd)
{
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    const D3D_FEATURE_LEVEL levels[2] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    D3D_FEATURE_LEVEL level;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 2,
                                               D3D11_SDK_VERSION, &sd, &g_swapChain, &g_device, &level, &g_context);
    if (hr == DXGI_ERROR_UNSUPPORTED)
        hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, levels, 2, D3D11_SDK_VERSION,
                                           &sd, &g_swapChain, &g_device, &level, &g_context);
    if (FAILED(hr))
        return false;
    createRenderTarget();
    return true;
}

// ---------------------------------------------------------------------------------------------
// Application state
// ---------------------------------------------------------------------------------------------
struct FieldState
{
    char buf[64] = {};
    int gen = -1;
    bool invalid = false;
    bool editing = false;
    std::string error;
    std::string label;
};

struct PreviewFont
{
    ImFont* font = nullptr;
    double heightPerEm = 1.0;
    bool exact = false;
    bool synthItalic = false; // italic requested but the family has no italic face: slant in the preview
};

struct App
{
    HWND hwnd = nullptr;
    float dpi = 1.0f;
    float pendingDpi = 0.0f;
    bool themeChanged = false;
    char decSep = '.'; // from the regional settings, used for all numbers shown in the UI

    std::wstring cfgPath;
    AppConfig cfg;
    int setupIdx = 0;
    Setup cur;
    int fieldGen = 0;
    std::unordered_map<std::string, FieldState> fields;

    // Label contents: flat list over all sheets, index = sheet * perSheet + cell.
    std::vector<std::string> cells;
    int contentVersion = 0;
    int sheet = 0;
    int startCell = 0;
    int lastPerSheet = -1;
    std::set<int> printed;
    bool printBorders = false;

    std::string status;
    bool statusError = false;
    std::string statusField; // id of the input field whose error is shown as status, if any
    std::string printHint;
    std::string configWarning;

    std::vector<std::string> fontFamilies;
    char fontFilter[64] = {};

    TextMeasurer measurer;
    std::vector<unsigned char> overflow;
    int overflowCount = 0;
    int overflowVersion = -1;
    Setup overflowSetup;
    bool overflowValid = false;

    ImFont* uiFont = nullptr;
    std::map<std::string, PreviewFont> previewFonts;
    std::map<std::wstring, ImFont*> loadedFontFiles;
    std::string pendingFontKey;

    // Content dialog
    bool openContent = false;
    bool focusStart = false;
    char inStart[256] = {};
    char inEnd[256] = {};
    bool keepZeros = false;
    char inCount[16] = "1";
    bool fillSheet = false;
    char inCopies[16] = "1";
    std::string contentKey;
    std::vector<std::string> contentLabels;
    std::string contentError;

    // Single label edit
    bool openEdit = false;
    size_t editIndex = 0;
    char editBuf[256] = {};
    int ctxCell = -1;

    // Setup dialogs
    bool openSaveAs = false, openRename = false, openDelete = false, openDiscard = false;
    bool focusName = false;
    char nameBuf[128] = {};
    int pendingSwitch = -1;
};

static App* g_app = nullptr;

static const ImU32 kRed = IM_COL32(220, 50, 50, 255);
static ImVec4 redText() { return ImVec4(0.90f, 0.25f, 0.25f, 1.0f); }
static ImVec4 greenText() { return ImVec4(0.20f, 0.70f, 0.30f, 1.0f); }
static ImVec4 hintText() { return ImVec4(0.95f, 0.65f, 0.10f, 1.0f); }

static float px(const App& a, float v) { return v * a.dpi; }

static ImVec4 disabledText() { return ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled); }

// One line of text in a reserved slot of constant size, so messages that appear, disappear or
// change length never move other UI elements. Too long text ends in "…" and shows fully as tooltip.
static void fixedLine(const std::string& text, const ImVec4* color, float width = 0.0f, bool frameAligned = false)
{
    float w = std::max(width > 0.0f ? width : ImGui::GetContentRegionAvail().x, 1.0f);
    float h = frameAligned ? ImGui::GetFrameHeight() : ImGui::GetTextLineHeight();
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, h));
    if (text.empty())
        return;
    float dy = frameAligned ? ImGui::GetStyle().FramePadding.y : 0.0f;
    ImVec2 ts = ImGui::CalcTextSize(text.c_str());
    if (color)
        ImGui::PushStyleColor(ImGuiCol_Text, *color);
    ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), ImVec2(p.x, p.y + dy), ImVec2(p.x + w, p.y + h), p.x + w,
                              text.c_str(), nullptr, &ts);
    if (color)
        ImGui::PopStyleColor();
    if (ts.x > w && ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
        ImGui::SetTooltip("%s", text.c_str());
}

static float buttonWidth(const char* label)
{
    return ImGui::CalcTextSize(label, nullptr, true).x + ImGui::GetStyle().FramePadding.x * 2.0f;
}

static void setStatus(App& a, const std::string& msg, bool error)
{
    a.status = msg;
    a.statusError = error;
    a.statusField.clear();
}

// A field error shown as status disappears once that field is valid again; another field that is
// still invalid takes its place.
static void refreshFieldStatus(App& a)
{
    if (a.statusField.empty())
        return;
    auto it = a.fields.find(a.statusField);
    if (it != a.fields.end() && it->second.invalid)
        return;
    setStatus(a, std::string(), false);
    for (const auto& [id, f] : a.fields)
    {
        if (!f.invalid)
            continue;
        setStatus(a, f.label + ": " + f.error, true);
        a.statusField = id;
        break;
    }
}

static bool isDirty(const App& a) { return a.cur != a.cfg.setups[(size_t)a.setupIdx].setup; }

static void persistConfig(App& a)
{
    std::string err;
    if (!saveConfig(a.cfgPath, a.cfg, err))
        setStatus(a, fmt(S::WarnSaveFailedFmt, err.c_str()), true);
}

static void loadSetup(App& a, int idx)
{
    a.setupIdx = std::clamp(idx, 0, (int)a.cfg.setups.size() - 1);
    a.cur = a.cfg.setups[(size_t)a.setupIdx].setup;
    a.cfg.lastSetup = a.cfg.setups[(size_t)a.setupIdx].name;
    ++a.fieldGen;
    persistConfig(a);
}

static int usedSheets(const App& a, int per)
{
    if (per <= 0)
        return 0;
    for (size_t i = a.cells.size(); i > 0; --i)
        if (!a.cells[i - 1].empty())
            return (int)((i - 1) / (size_t)per) + 1;
    return 0;
}

static int totalSheets(const App& a, int per) { return std::max({1, usedSheets(a, per), a.sheet + 1}); }

static void markContentChanged(App& a) { ++a.contentVersion; }

// ---------------------------------------------------------------------------------------------
// Text fields (mm / integers): validated on focus loss or Enter, red when invalid
// ---------------------------------------------------------------------------------------------
enum class NumKind { NonNegative, Positive, Any };

static void rowLabel(const App& a, const char* text)
{
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(text);
    ImGui::SameLine(px(a, 150.0f));
}

// The field keeps its row: an error marks it red and shows "⚠ message" on the same line (full text
// as tooltip and in the status line). step > 0 adds -/+ buttons that change the value by step.
template <typename T, typename ParseFn, typename FormatFn, typename CheckFn>
static bool textField(App& a, const char* label, const char* id, T& value, ParseFn parse, FormatFn format,
                      CheckFn check, T step = T{})
{
    FieldState& f = a.fields[id];
    if (f.gen != a.fieldGen && !f.editing)
    {
        std::snprintf(f.buf, sizeof(f.buf), "%s", format(value).c_str());
        f.gen = a.fieldGen;
        f.invalid = false;
        f.error.clear();
    }
    if (f.invalid)
    {
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.85f, 0.20f, 0.20f, 0.55f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.90f, 0.10f, 0.10f, 1.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
    }
    ImGui::SetNextItemWidth(px(a, 110.0f));
    bool enter = ImGui::InputText(id, f.buf, sizeof(f.buf), ImGuiInputTextFlags_EnterReturnsTrue);
    f.editing = ImGui::IsItemActive();
    bool commit = enter || ImGui::IsItemDeactivated();
    if (f.invalid)
    {
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(2);
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip))
            ImGui::SetTooltip("%s", f.error.c_str());
    }

    bool changed = false;
    if (commit)
    {
        auto parsed = parse(std::string(f.buf));
        const char* err = parsed ? check(*parsed) : S::ErrInvalidNumber;
        if (err)
        {
            f.invalid = true;
            f.error = fmt(S::KeptValueFmt, err, format(value).c_str());
            f.label = label;
            setStatus(a, std::string(label) + ": " + f.error, true);
            a.statusField = id;
        }
        else
        {
            f.invalid = false;
            f.error.clear();
            changed = !(*parsed == value);
            value = *parsed;
            std::snprintf(f.buf, sizeof(f.buf), "%s", format(value).c_str());
        }
    }

    if (step > T{})
    {
        float bw = ImGui::GetFrameHeight();
        ImGui::PushID(id);
        ImGui::PushItemFlag(ImGuiItemFlags_ButtonRepeat, true);
        ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
        ImGui::BeginDisabled(check(value - step) != nullptr);
        bool minus = ImGui::Button("-", ImVec2(bw, 0));
        ImGui::EndDisabled();
        ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
        bool plus = ImGui::Button("+", ImVec2(bw, 0));
        ImGui::PopItemFlag();
        ImGui::PopID();
        if ((minus || plus) && !f.editing)
        {
            value = minus ? value - step : value + step;
            std::snprintf(f.buf, sizeof(f.buf), "%s", format(value).c_str());
            f.invalid = false;
            f.error.clear();
            changed = true;
        }
    }

    if (f.invalid)
    {
        ImGui::SameLine();
        ImVec4 red = redText();
        fixedLine(std::string("⚠ ") + f.error, &red, 0.0f, true);
    }
    return changed;
}

static bool mmField(App& a, const char* label, const char* id, double& value, NumKind kind, double step = 0.0)
{
    rowLabel(a, label);
    return textField(
        a, label, id, value, parseMm, [sep = a.decSep](double v) { return formatNumber(v, sep); },
        [kind](double v) -> const char* {
            if (kind == NumKind::NonNegative && v < 0)
                return S::ErrNegative;
            if (kind == NumKind::Positive && v <= 0)
                return S::ErrPositive;
            return nullptr;
        },
        step);
}

static bool intField(App& a, const char* label, const char* id, int& value)
{
    rowLabel(a, label);
    return textField(
        a, label, id, value, parseInt, [](int v) { return std::to_string(v); },
        [](int v) -> const char* { return v < 1 ? S::ErrInteger : nullptr; });
}

// ---------------------------------------------------------------------------------------------
// Fonts for the preview (true face, loaded on demand outside the frame)
// ---------------------------------------------------------------------------------------------
static std::string fontKey(const Setup& s)
{
    return s.fontName + "\x01" + (s.bold ? "b" : "r") + (s.italic ? "i" : "u");
}

static const PreviewFont* previewFont(App& a)
{
    std::string key = fontKey(a.cur);
    auto it = a.previewFonts.find(key);
    if (it != a.previewFonts.end())
        return &it->second;
    a.pendingFontKey = key;
    return nullptr;
}

static void loadPendingFont(App& a)
{
    if (a.pendingFontKey.empty())
        return;
    std::string key = a.pendingFontKey;
    a.pendingFontKey.clear();
    size_t sep = key.rfind('\x01');
    std::string family = key.substr(0, sep);
    std::string style = key.substr(sep + 1);
    bool bold = style.size() > 0 && style[0] == 'b';
    bool italic = style.size() > 1 && style[1] == 'i';

    PreviewFont pf;
    FontFile ff = findFontFile(family, bold, italic);
    pf.exact = ff.exactMatch;
    pf.synthItalic = italic && !ff.italicFace;
    if (!ff.path.empty())
    {
        auto it = a.loadedFontFiles.find(ff.path + L"#" + std::to_wstring(ff.index));
        if (it != a.loadedFontFiles.end())
            pf.font = it->second;
        else
        {
            ImFontConfig cfg;
            cfg.FontNo = (ImU32)ff.index;
            pf.font = ImGui::GetIO().Fonts->AddFontFromFileTTF(narrow(ff.path).c_str(), 16.0f, &cfg);
            a.loadedFontFiles[ff.path + L"#" + std::to_wstring(ff.index)] = pf.font;
        }
        double hpe = fontHeightPerEm(ff.path, ff.index);
        if (hpe > 0)
            pf.heightPerEm = hpe;
    }
    if (!pf.font)
    {
        pf.font = a.uiFont;
        pf.exact = false;
        pf.synthItalic = italic;
    }
    a.previewFonts[key] = pf;
}

// ---------------------------------------------------------------------------------------------
// Overflow detection (GDI measurement at the configured physical size)
// ---------------------------------------------------------------------------------------------
static void updateOverflow(App& a)
{
    if (a.overflowValid && a.overflowVersion == a.contentVersion && a.overflowSetup == a.cur)
        return;
    a.overflowValid = true;
    a.overflowVersion = a.contentVersion;
    a.overflowSetup = a.cur;
    a.overflow.assign(a.cells.size(), 0);
    a.overflowCount = 0;
    if (a.cur.fontSizePt <= 0)
        return;
    a.measurer.setFont(a.cur);
    RectMm tr = textRect(a.cur, RectMm{0, 0, a.cur.labelWidth, a.cur.labelHeight});
    for (size_t i = 0; i < a.cells.size(); ++i)
    {
        if (a.cells[i].empty())
            continue;
        SizeMm m = a.measurer.measure(labelText(a.cur, a.cells[i]));
        if (m.w > tr.w + 1e-6 || m.h > tr.h + 1e-6)
        {
            a.overflow[i] = 1;
            ++a.overflowCount;
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Printing actions
// ---------------------------------------------------------------------------------------------
static bool pickPrinter(App& a)
{
    std::string name = a.cur.printerName;
    std::string err;
    if (choosePrinter(a.hwnd, name, err))
    {
        // The printer belongs to the setup and is remembered immediately.
        a.cur.printerName = name;
        a.cfg.setups[(size_t)a.setupIdx].setup.printerName = name;
        persistConfig(a);
        return true;
    }
    if (!err.empty())
        setStatus(a, err, true);
    return false;
}

static void printCurrentSheet(App& a, const Grid& g)
{
    if (!g.ok())
    {
        setStatus(a, S::PrintBlocked, true);
        return;
    }
    if (a.cur.printerName.empty() && !pickPrinter(a))
        return;
    int per = g.perSheet();
    int total = totalSheets(a, per);
    std::vector<std::string> texts((size_t)per);
    for (int i = 0; i < per; ++i)
    {
        size_t idx = (size_t)a.sheet * (size_t)per + (size_t)i;
        if (idx < a.cells.size())
            texts[(size_t)i] = a.cells[idx];
    }
    wchar_t job[128];
    std::swprintf(job, 128, S::JobNameFmt, a.sheet + 1, total);
    std::string err;
    if (!printSheet(a.cur, g, texts, a.printBorders, job, err))
    {
        setStatus(a, fmt(S::PrintErrorFmt, err.c_str()), true);
        return;
    }
    int printedSheet = a.sheet;
    a.printed.insert(printedSheet);
    setStatus(a, fmt(S::PrintedOkFmt, printedSheet + 1, total), false);

    int used = std::max(usedSheets(a, per), 1);
    for (int k = 1; k <= used; ++k)
    {
        int s = (printedSheet + k) % used;
        if (!a.printed.count(s))
        {
            a.sheet = s;
            a.printHint = fmt(S::NextSheetFmt, s + 1, totalSheets(a, per));
            return;
        }
    }
    a.printHint = S::AllPrinted;
}

static void printCalibrationSheet(App& a, const Grid& g)
{
    if (!g.ok())
    {
        setStatus(a, S::PrintBlocked, true);
        return;
    }
    if (a.cur.printerName.empty() && !pickPrinter(a))
        return;
    std::string err;
    if (printCalibration(a.cur, g, S::CalibJobName, err))
        setStatus(a, S::CalibPrinted, false);
    else
        setStatus(a, fmt(S::PrintErrorFmt, err.c_str()), true);
}

// ---------------------------------------------------------------------------------------------
// Content placement
// ---------------------------------------------------------------------------------------------
static void openContentDialog(App& a)
{
    a.openContent = true;
    a.focusStart = true;
    a.contentKey.clear();
}

static void placeLabels(App& a, const std::vector<std::string>& labels, int per)
{
    if (labels.empty() || per <= 0)
        return;
    size_t base = (size_t)a.sheet * (size_t)per + (size_t)a.startCell;
    if (a.cells.size() < base + labels.size())
        a.cells.resize(base + labels.size());
    std::copy(labels.begin(), labels.end(), a.cells.begin() + (std::ptrdiff_t)base);
    int firstSheet = (int)(base / (size_t)per);
    int lastSheet = (int)((base + labels.size() - 1) / (size_t)per);
    for (int s = firstSheet; s <= lastSheet; ++s)
        a.printed.erase(s);
    a.printHint.clear();
    markContentChanged(a);
}

static void computeContent(App& a, const Grid& g)
{
    int per = g.perSheet();
    std::string key = std::string(a.inStart) + '\x01' + a.inEnd + '\x01' + a.inCount + '\x01' + a.inCopies + '\x01' +
                      (a.keepZeros ? "1" : "0") + (a.fillSheet ? "1" : "0") + '\x01' + std::to_string(per) + '\x01' +
                      std::to_string(a.startCell);
    if (key == a.contentKey)
        return;
    a.contentKey = key;
    a.contentLabels.clear();
    a.contentError.clear();

    bool series = isSeriesInput(a.inStart, a.inEnd);
    bool fill = a.fillSheet && !series;
    auto count = parseInt(a.inCount);
    auto copies = parseInt(a.inCopies);
    if (!series && !fill && (!count || *count < 1))
    {
        a.contentError = S::ErrCount;
        return;
    }
    if (!copies || *copies < 1 || *copies > kMaxLabels)
    {
        a.contentError = S::ErrCopies;
        return;
    }
    int cellsToEnd = std::max(per - a.startCell, 0);
    int fillCount = (cellsToEnd + *copies - 1) / *copies;
    LabelResult r = generateLabels(a.inStart, a.inEnd, a.keepZeros, count.value_or(1), fill, fillCount);
    if (auto* err = std::get_if<std::string>(&r))
    {
        a.contentError = *err;
        return;
    }
    const auto& base = std::get<std::vector<std::string>>(r);
    if ((long long)base.size() * *copies > kMaxLabels)
    {
        a.contentError = fmt(S::ErrTooManyFmt, kMaxLabels);
        return;
    }
    a.contentLabels = expandCopies(base, *copies);
    if (fill && a.contentLabels.size() > (size_t)cellsToEnd)
        a.contentLabels.resize((size_t)cellsToEnd);
}

// ---------------------------------------------------------------------------------------------
// Left panel
// ---------------------------------------------------------------------------------------------
static void drawSetupSection(App& a)
{
    bool dirty = isDirty(a);
    std::string preview = a.cfg.setups[(size_t)a.setupIdx].name + (dirty ? " *" : "");
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::BeginCombo(S::SetupCombo, preview.c_str()))
    {
        for (int i = 0; i < (int)a.cfg.setups.size(); ++i)
        {
            bool sel = i == a.setupIdx;
            ImGui::PushID(i);
            if (ImGui::Selectable(a.cfg.setups[(size_t)i].name.c_str(), sel) && !sel)
            {
                if (dirty)
                {
                    a.pendingSwitch = i;
                    a.openDiscard = true;
                }
                else
                    loadSetup(a, i);
            }
            if (sel)
                ImGui::SetItemDefaultFocus();
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }

    ImGui::BeginDisabled(!dirty);
    if (ImGui::Button(S::Save))
    {
        a.cfg.setups[(size_t)a.setupIdx].setup = a.cur;
        persistConfig(a);
        if (!a.statusError || a.status.empty() || !a.statusField.empty())
            setStatus(a, fmt(S::SavedFmt, a.cfg.setups[(size_t)a.setupIdx].name.c_str()), false);
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button(S::SaveAs))
    {
        a.openSaveAs = true;
        a.focusName = true;
        std::snprintf(a.nameBuf, sizeof(a.nameBuf), "%s", a.cfg.setups[(size_t)a.setupIdx].name.c_str());
    }
    ImGui::SameLine();
    if (ImGui::Button(S::Rename))
    {
        a.openRename = true;
        a.focusName = true;
        std::snprintf(a.nameBuf, sizeof(a.nameBuf), "%s", a.cfg.setups[(size_t)a.setupIdx].name.c_str());
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(a.cfg.setups.size() <= 1);
    if (ImGui::Button(S::Delete))
        a.openDelete = true;
    ImGui::EndDisabled();
    ImVec4 dis = disabledText();
    fixedLine(dirty ? S::UnsavedHint : "", &dis);
}

static void drawFontCombo(App& a)
{
    rowLabel(a, S::FontName);
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::BeginCombo("##font", a.cur.fontName.c_str(), ImGuiComboFlags_HeightLarge))
    {
        if (ImGui::IsWindowAppearing())
        {
            a.fontFilter[0] = '\0';
            ImGui::SetKeyboardFocusHere();
        }
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputTextWithHint("##fontfilter", S::FontFilter, a.fontFilter, sizeof(a.fontFilter));
        std::string filter = a.fontFilter;
        std::transform(filter.begin(), filter.end(), filter.begin(), [](char c) { return (char)std::tolower((unsigned char)c); });
        for (const auto& name : a.fontFamilies)
        {
            if (!filter.empty())
            {
                std::string low = name;
                std::transform(low.begin(), low.end(), low.begin(), [](char c) { return (char)std::tolower((unsigned char)c); });
                if (low.find(filter) == std::string::npos)
                    continue;
            }
            bool sel = name == a.cur.fontName;
            if (ImGui::Selectable(name.c_str(), sel))
                a.cur.fontName = name;
            if (sel && ImGui::IsWindowAppearing())
                ImGui::SetScrollHereY();
        }
        ImGui::EndCombo();
    }
}

static void drawSettingsPanel(App& a, const Grid& g)
{
    // Collapsing header whose open state is restored at start and saved whenever it is toggled.
    auto section = [&a](Section id, const char* label) {
        ImGui::SetNextItemOpen(a.cfg.sectionOpen[id], ImGuiCond_Once);
        bool open = ImGui::CollapsingHeader(label);
        if (open != a.cfg.sectionOpen[id])
        {
            a.cfg.sectionOpen[id] = open;
            persistConfig(a);
        }
        return open;
    };

    if (!a.configWarning.empty())
    {
        ImGui::PushStyleColor(ImGuiCol_Text, redText());
        ImGui::TextWrapped("%s", a.configWarning.c_str());
        ImGui::PopStyleColor();
    }

    if (section(SecSetup, S::HdrSetup))
        drawSetupSection(a);

    if (section(SecSheet, S::HdrSheet))
    {
        ImGui::TextUnformatted(S::PaperInfo);
        ImGui::SeparatorText(S::Margins);
        mmField(a, S::Top, "##mtop", a.cur.marginTop, NumKind::NonNegative);
        mmField(a, S::Bottom, "##mbottom", a.cur.marginBottom, NumKind::NonNegative);
        mmField(a, S::Left, "##mleft", a.cur.marginLeft, NumKind::NonNegative);
        mmField(a, S::Right, "##mright", a.cur.marginRight, NumKind::NonNegative);
    }

    if (section(SecLabel, S::HdrLabel))
    {
        ImGui::SeparatorText(S::LabelSize);
        mmField(a, S::Width, "##lw", a.cur.labelWidth, NumKind::Positive);
        mmField(a, S::Height, "##lh", a.cur.labelHeight, NumKind::Positive);
        ImGui::SeparatorText(S::Gap);
        mmField(a, S::GapH, "##gh", a.cur.gapH, NumKind::NonNegative);
        mmField(a, S::GapV, "##gv", a.cur.gapV, NumKind::NonNegative);
        ImGui::SeparatorText(S::Grid);
        if (ImGui::RadioButton(S::GridAuto, a.cur.autoGrid))
            a.cur.autoGrid = true;
        ImGui::SameLine();
        if (ImGui::RadioButton(S::GridManual, !a.cur.autoGrid))
        {
            if (a.cur.autoGrid && g.cols > 0 && g.rows > 0)
            {
                a.cur.cols = g.cols;
                a.cur.rows = g.rows;
                ++a.fieldGen;
            }
            a.cur.autoGrid = false;
        }
        if (!a.cur.autoGrid)
        {
            intField(a, S::Cols, "##cols", a.cur.cols);
            intField(a, S::Rows, "##rows", a.cur.rows);
        }
        else
        {
            // Same rows as in manual mode (read-only, computed values) so nothing below moves.
            ImGui::BeginDisabled();
            const struct
            {
                const char* label;
                const char* id;
                int value;
            } rows[] = {{S::Cols, "##colsauto", g.cols}, {S::Rows, "##rowsauto", g.rows}};
            for (const auto& r : rows)
            {
                rowLabel(a, r.label);
                char buf[16];
                std::snprintf(buf, sizeof(buf), "%d", std::max(r.value, 0));
                ImGui::SetNextItemWidth(px(a, 110.0f));
                ImGui::InputText(r.id, buf, sizeof(buf), ImGuiInputTextFlags_ReadOnly);
            }
            ImGui::EndDisabled();
        }
        ImVec4 dis = disabledText(), red = redText();
        fixedLine(g.cols > 0 && g.rows > 0 ? fmt(S::CounterFmt, g.cols, g.rows, g.perSheet()) : std::string(), nullptr);
        if (!g.errors.empty())
        {
            std::string all;
            for (const auto& e : g.errors)
                all += (all.empty() ? "" : " · ") + e;
            fixedLine(all, &red);
        }
        else
            fixedLine(fmt(S::UnusedFmt, formatNumber(std::max(0.0, g.unusedRight), a.decSep).c_str(),
                          formatNumber(std::max(0.0, g.unusedBottom), a.decSep).c_str()),
                      &dis);
    }

    if (section(SecFont, S::HdrFont))
    {
        drawFontCombo(a);
        mmField(a, S::FontSize, "##fsize", a.cur.fontSizePt, NumKind::Positive, 1.0);

        // Text styles in two columns aligned with the input fields.
        ImGui::Checkbox(S::Bold, &a.cur.bold);
        ImGui::SameLine(px(a, 150.0f));
        ImGui::Checkbox(S::Italic, &a.cur.italic);
        ImGui::Checkbox(S::Underline, &a.cur.underline);
        ImGui::SameLine(px(a, 150.0f));
        ImGui::Checkbox(S::Strikeout, &a.cur.strikeout);
        ImGui::Checkbox(S::Uppercase, &a.cur.uppercase);
        ImGui::SetItemTooltip("%s", S::UppercaseTip);

        // Alignment radios in a fixed column grid so both rows line up.
        {
            const char* hLabels[] = {S::AlignLeft, S::AlignCenter, S::AlignRight};
            const AlignH hValues[] = {AlignH::Left, AlignH::Center, AlignH::Right};
            const char* vLabels[] = {S::AlignTop, S::AlignMiddle, S::AlignBottom};
            const AlignV vValues[] = {AlignV::Top, AlignV::Middle, AlignV::Bottom};
            const ImGuiStyle& st = ImGui::GetStyle();
            float textW = 0.0f;
            for (int i = 0; i < 3; ++i)
                textW = std::max({textW, ImGui::CalcTextSize(hLabels[i]).x, ImGui::CalcTextSize(vLabels[i]).x});
            float colW = ImGui::GetFrameHeight() + st.ItemInnerSpacing.x + textW + st.ItemSpacing.x * 2.0f;
            float x0 = px(a, 150.0f);

            rowLabel(a, S::AlignH);
            ImGui::PushID("alignH");
            for (int i = 0; i < 3; ++i)
            {
                if (i > 0)
                    ImGui::SameLine(x0 + colW * (float)i);
                if (ImGui::RadioButton(hLabels[i], a.cur.alignH == hValues[i]))
                    a.cur.alignH = hValues[i];
            }
            ImGui::PopID();

            rowLabel(a, S::AlignV);
            ImGui::PushID("alignV");
            for (int i = 0; i < 3; ++i)
            {
                if (i > 0)
                    ImGui::SameLine(x0 + colW * (float)i);
                if (ImGui::RadioButton(vLabels[i], a.cur.alignV == vValues[i]))
                    a.cur.alignV = vValues[i];
            }
            ImGui::PopID();
        }

        mmField(a, S::Padding, "##pad", a.cur.paddingMm, NumKind::NonNegative);

        auto it = a.previewFonts.find(fontKey(a.cur));
        bool missing = it != a.previewFonts.end() && !it->second.exact;
        ImVec4 dis = disabledText();
        fixedLine(missing ? fmt(S::PreviewFontMissingFmt, a.cur.fontName.c_str()) : std::string(), &dis);
    }

    if (section(SecPrint, S::HdrPrint))
    {
        ImVec4 dis = disabledText();
        if (a.cur.printerName.empty())
            fixedLine(S::NoPrinter, &dis);
        else
            fixedLine(fmt(S::PrinterFmt, a.cur.printerName.c_str()), nullptr);
        if (ImGui::Button(S::ChoosePrinter))
            pickPrinter(a);
        ImGui::SeparatorText(S::Offset);
        mmField(a, S::OffsetX, "##offx", a.cur.offsetX, NumKind::Any);
        mmField(a, S::OffsetY, "##offy", a.cur.offsetY, NumKind::Any);
        ImGui::Separator();
        ImGui::Checkbox(S::PrintBorders, &a.printBorders);
        ImGui::BeginDisabled(!g.ok());
        ImGui::PushID("left");
        if (ImGui::Button(S::PrintSheet))
            printCurrentSheet(a, g);
        ImGui::PopID();
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(a.printed.empty());
        if (ImGui::Button(S::ResetPrinted))
        {
            a.printed.clear();
            a.printHint.clear();
        }
        ImGui::EndDisabled();
        ImGui::BeginDisabled(!g.ok());
        if (ImGui::Button(S::PrintCalib))
            printCalibrationSheet(a, g);
        ImGui::EndDisabled();
    }

    if (section(SecSettings, S::HdrSettings))
    {
        ImGui::TextUnformatted(S::Design);
        const struct
        {
            const char* label;
            ThemeMode mode;
        } modes[] = {{S::ThemeAuto, ThemeMode::Auto}, {S::ThemeLight, ThemeMode::Light}, {S::ThemeDark, ThemeMode::Dark}};
        for (const auto& m : modes)
        {
            if (ImGui::RadioButton(m.label, a.cfg.theme == m.mode) && a.cfg.theme != m.mode)
            {
                a.cfg.theme = m.mode;
                a.themeChanged = true;
                persistConfig(a);
            }
        }
        ImGui::Spacing();
        ImGui::TextWrapped(S::ConfigPathFmt, narrow(a.cfgPath).c_str());
    }
}

// ---------------------------------------------------------------------------------------------
// Preview
// ---------------------------------------------------------------------------------------------
static void drawSheet(App& a, const Grid& g)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p0 = ImGui::GetCursorScreenPos();
    ImVec2 avail = ImGui::GetContentRegionAvail();
    float pad = px(a, 12.0f);
    float sc = std::min((avail.x - 2 * pad) / (float)kPaperWidthMm, (avail.y - 2 * pad) / (float)kPaperHeightMm);
    if (sc <= 0.0f)
        return;
    ImVec2 size((float)kPaperWidthMm * sc, (float)kPaperHeightMm * sc);
    ImVec2 org(std::floor(p0.x + (avail.x - size.x) * 0.5f), std::floor(p0.y + (avail.y - size.y) * 0.5f));
    auto P = [&](double xmm, double ymm) { return ImVec2(org.x + (float)xmm * sc, org.y + (float)ymm * sc); };

    float sh = px(a, 3.0f);
    dl->AddRectFilled(ImVec2(org.x + sh, org.y + sh), ImVec2(org.x + size.x + sh, org.y + size.y + sh), IM_COL32(0, 0, 0, 70));
    dl->AddRectFilled(org, ImVec2(org.x + size.x, org.y + size.y), IM_COL32(255, 255, 255, 255));

    // Shaded margins
    RectMm ga = gridArea(a.cur);
    double gx0 = std::clamp(ga.x, 0.0, kPaperWidthMm), gy0 = std::clamp(ga.y, 0.0, kPaperHeightMm);
    double gx1 = std::clamp(ga.x + ga.w, gx0, kPaperWidthMm), gy1 = std::clamp(ga.y + ga.h, gy0, kPaperHeightMm);
    const ImU32 shade = IM_COL32(0, 0, 0, 22);
    dl->AddRectFilled(P(0, 0), P(kPaperWidthMm, gy0), shade);
    dl->AddRectFilled(P(0, gy1), P(kPaperWidthMm, kPaperHeightMm), shade);
    dl->AddRectFilled(P(0, gy0), P(gx0, gy1), shade);
    dl->AddRectFilled(P(gx1, gy0), P(kPaperWidthMm, gy1), shade);

    ImGui::SetCursorScreenPos(org);
    ImGui::InvisibleButton("##sheet", size, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
    bool hovered = ImGui::IsItemHovered();
    bool clickedL = ImGui::IsItemClicked(ImGuiMouseButton_Left);
    bool clickedR = ImGui::IsItemClicked(ImGuiMouseButton_Right);

    if (!g.ok())
    {
        ImVec2 ts = ImGui::CalcTextSize(S::NoGrid);
        dl->AddText(ImVec2(org.x + (size.x - ts.x) * 0.5f, org.y + size.y * 0.5f), kRed, S::NoGrid);
        return;
    }

    int per = g.perSheet();
    int hoverCell = -1;
    if (hovered)
    {
        ImVec2 m = ImGui::GetIO().MousePos;
        double mx = (m.x - org.x) / sc, my = (m.y - org.y) / sc;
        double fx = (mx - a.cur.marginLeft) / (a.cur.labelWidth + a.cur.gapH);
        double fy = (my - a.cur.marginTop) / (a.cur.labelHeight + a.cur.gapV);
        if (fx >= 0 && fy >= 0)
        {
            int col = (int)fx, row = (int)fy;
            if (col < g.cols && row < g.rows)
            {
                RectMm c = cellRect(a.cur, g, row * g.cols + col);
                if (mx <= c.x + c.w && my <= c.y + c.h)
                    hoverCell = row * g.cols + col;
            }
        }
    }

    const PreviewFont* pf = previewFont(a);
    ImFont* font = pf && pf->font ? pf->font : a.uiFont;
    double hpe = pf ? pf->heightPerEm : 1.0;
    float textSize = (float)(a.cur.fontSizePt * kMmPerPoint * sc * hpe);
    float idxSize = std::min((float)std::min(a.cur.labelWidth, a.cur.labelHeight) * sc * 0.30f, px(a, 11.0f));

    const ImU32 black = IM_COL32(0, 0, 0, 255);
    const ImU32 outline = IM_COL32(165, 165, 165, 255);
    float thin = std::max(1.0f, px(a, 1.0f) * 0.75f);

    dl->PushClipRect(org, ImVec2(org.x + size.x, org.y + size.y), true);
    for (int i = 0; i < per; ++i)
    {
        RectMm c = cellRect(a.cur, g, i);
        ImVec2 c0 = P(c.x, c.y), c1 = P(c.x + c.w, c.y + c.h);
        size_t gi = (size_t)a.sheet * (size_t)per + (size_t)i;
        const std::string* text = gi < a.cells.size() && !a.cells[gi].empty() ? &a.cells[gi] : nullptr;
        bool over = gi < a.overflow.size() && a.overflow[gi];

        if (i < a.startCell)
            dl->AddRectFilled(c0, c1, IM_COL32(0, 0, 0, 12));
        if (over)
            dl->AddRectFilled(c0, c1, IM_COL32(255, 0, 0, 80));
        if (i == hoverCell)
            dl->AddRectFilled(c0, c1, IM_COL32(0, 120, 215, 50));
        dl->AddRect(c0, c1, outline, 0.0f, 0, thin);

        if (idxSize >= 6.0f)
        {
            char idx[16];
            std::snprintf(idx, sizeof(idx), "%d", i + 1);
            ImVec4 clip(c0.x, c0.y, c1.x, c1.y);
            dl->AddText(a.uiFont, idxSize, ImVec2(c0.x + 2.0f, c0.y + 1.0f), IM_COL32(0, 0, 0, 70), idx, nullptr, 0.0f, &clip);
        }

        if (text && textSize > 0.5f)
        {
            std::string shown = labelText(a.cur, *text);
            RectMm tr = textRect(a.cur, c);
            ImVec2 t0 = P(tr.x, tr.y);
            float tw = (float)tr.w * sc, th = (float)tr.h * sc;
            ImVec2 ts = font->CalcTextSizeA(textSize, FLT_MAX, 0.0f, shown.c_str());
            float x = a.cur.alignH == AlignH::Left ? t0.x : a.cur.alignH == AlignH::Right ? t0.x + tw - ts.x : t0.x + (tw - ts.x) * 0.5f;
            float y = a.cur.alignV == AlignV::Top ? t0.y : a.cur.alignV == AlignV::Bottom ? t0.y + th - ts.y : t0.y + (th - ts.y) * 0.5f;
            float baseline = y + font->GetFontBaked(textSize)->Ascent;
            float em = textSize / (float)hpe;
            bool slant = pf && pf->synthItalic;
            ImVec4 clip(c0.x, c0.y, c1.x, c1.y); // clipped to the label, like the printout
            if (slant)
                dl->PushClipRect(c0, c1, true);
            int vtx0 = dl->VtxBuffer.Size;
            dl->AddText(font, textSize, ImVec2(x, y), black, shown.c_str(), nullptr, 0.0f, slant ? nullptr : &clip);
            if (slant)
            {
                // Same synthetic slant as GDI uses for fonts without an italic face (~12°).
                for (int v = vtx0; v < dl->VtxBuffer.Size; ++v)
                    dl->VtxBuffer.Data[v].pos.x += (baseline - dl->VtxBuffer.Data[v].pos.y) * 0.21f;
                dl->PopClipRect();
            }
            // Approximate typical TrueType metrics: underline 0.1 em below, strikeout 0.26 em above the baseline.
            float thick = std::max(em * 0.065f, 1.0f);
            auto hline = [&](float ly) {
                float lx0 = std::max(x, c0.x), lx1 = std::min(x + ts.x, c1.x);
                float ly0 = std::max(ly - thick * 0.5f, c0.y), ly1 = std::min(ly + thick * 0.5f, c1.y);
                if (lx1 > lx0 && ly1 > ly0)
                    dl->AddRectFilled(ImVec2(lx0, ly0), ImVec2(lx1, ly1), black);
            };
            if (a.cur.underline)
                hline(baseline + em * 0.10f);
            if (a.cur.strikeout)
                hline(baseline - em * 0.26f);
        }
    }
    if (a.startCell < per)
    {
        RectMm c = cellRect(a.cur, g, a.startCell);
        dl->AddRect(P(c.x, c.y), P(c.x + c.w, c.y + c.h), IM_COL32(0, 102, 204, 255), 0.0f, 0, px(a, 2.0f));
    }
    dl->PopClipRect();

    if (hoverCell >= 0)
    {
        size_t gi = (size_t)a.sheet * (size_t)per + (size_t)hoverCell;
        ImGui::BeginTooltip();
        ImGui::Text(S::TooltipFmt, hoverCell + 1);
        if (gi < a.cells.size() && !a.cells[gi].empty())
            ImGui::TextUnformatted(a.cells[gi].c_str());
        else
            ImGui::TextDisabled("%s", S::EmptyCell);
        if (gi < a.overflow.size() && a.overflow[gi])
            ImGui::TextColored(redText(), "%s", S::TooltipOverflow);
        ImGui::EndTooltip();
    }
    if (clickedL && hoverCell >= 0)
    {
        a.startCell = hoverCell;
        openContentDialog(a);
    }
    if (clickedR && hoverCell >= 0)
    {
        a.ctxCell = hoverCell;
        ImGui::OpenPopup("##cellctx");
    }
    if (ImGui::BeginPopup("##cellctx"))
    {
        size_t gi = (size_t)a.sheet * (size_t)per + (size_t)a.ctxCell;
        ImGui::TextDisabled(S::TooltipFmt, a.ctxCell + 1);
        ImGui::Separator();
        if (ImGui::MenuItem(S::Edit))
        {
            a.editIndex = gi;
            std::snprintf(a.editBuf, sizeof(a.editBuf), "%s", gi < a.cells.size() ? a.cells[gi].c_str() : "");
            a.openEdit = true;
        }
        if (ImGui::MenuItem(S::Clear, nullptr, false, gi < a.cells.size() && !a.cells[gi].empty()))
        {
            a.cells[gi].clear();
            a.printed.erase(a.sheet);
            markContentChanged(a);
        }
        ImGui::EndPopup();
    }
}

static void drawRightPanel(App& a, const Grid& g)
{
    int per = g.ok() ? g.perSheet() : 0;
    int used = usedSheets(a, per);
    int total = totalSheets(a, per);
    const ImGuiStyle& st = ImGui::GetStyle();
    float frameH = ImGui::GetFrameHeight();

    // Fixed widths from worst-case texts, so changing numbers or marks never shift anything.
    float markW = ImGui::CalcTextSize(S::PrintedMark).x + st.ItemSpacing.x;
    float sheetW = ImGui::CalcTextSize(fmt(S::SheetFmt, 999, 999).c_str()).x;
    float navW = frameH * 2.0f + st.ItemSpacing.x * 2.0f + sheetW + markW;
    float colA = std::max(navW, ImGui::CalcTextSize(fmt(S::StartPosFmt, 999, 999).c_str()).x);
    float printW = buttonWidth(S::PrintSheet);
    float insertW = buttonWidth(S::InsertContent), clearW = buttonWidth(S::ClearAll);
    float colC = std::max(printW, insertW + st.ItemSpacing.x + clearW);

    if (ImGui::BeginTable("##header", 3, ImGuiTableFlags_None))
    {
        ImGui::TableSetupColumn("nav", ImGuiTableColumnFlags_WidthFixed, colA);
        ImGui::TableSetupColumn("info", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("actions", ImGuiTableColumnFlags_WidthFixed, colC);

        // Row 1: < sheet > printed mark | print hint or printed sheets | print button
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::BeginDisabled(a.sheet <= 0);
        if (ImGui::ArrowButton("##prev", ImGuiDir_Left))
            --a.sheet;
        ImGui::EndDisabled();
        ImGui::SameLine();
        {
            // Fixed slot (worst case "999 / 999"), text centred so the arrows stay put.
            ImVec2 p = ImGui::GetCursorScreenPos();
            ImGui::Dummy(ImVec2(sheetW, frameH));
            std::string sheetText = fmt(S::SheetFmt, a.sheet + 1, total);
            float tx = p.x + (sheetW - ImGui::CalcTextSize(sheetText.c_str()).x) * 0.5f;
            ImGui::GetWindowDrawList()->AddText(ImVec2(std::floor(tx), p.y + st.FramePadding.y),
                                                ImGui::GetColorU32(ImGuiCol_Text), sheetText.c_str());
        }
        ImGui::SameLine();
        ImGui::BeginDisabled(a.sheet >= used);
        if (ImGui::ArrowButton("##next", ImGuiDir_Right))
            ++a.sheet;
        ImGui::EndDisabled();
        ImGui::SameLine();
        {
            ImVec4 green = greenText();
            fixedLine(a.printed.count(a.sheet) ? std::string(S::PrintedMark) : std::string(), &green,
                      markW - st.ItemSpacing.x, true);
        }

        ImGui::TableSetColumnIndex(1);
        std::string printedList;
        for (int s : a.printed)
            printedList += (printedList.empty() ? "" : ", ") + std::to_string(s + 1) + " ✓";
        if (!a.printHint.empty())
        {
            ImVec4 c = hintText();
            fixedLine(a.printHint, &c, 0.0f, true);
        }
        else
        {
            ImVec4 c = disabledText();
            fixedLine(printedList.empty() ? std::string() : fmt(S::PrintedListFmt, printedList.c_str()), &c, 0.0f, true);
        }

        ImGui::TableSetColumnIndex(2);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - printW);
        ImGui::BeginDisabled(!g.ok());
        if (ImGui::Button(S::PrintSheet))
            printCurrentSheet(a, g);
        ImGui::EndDisabled();

        // Row 2: start position | status | content buttons
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        fixedLine(fmt(S::StartPosFmt, a.startCell + 1, a.sheet + 1), nullptr, 0.0f, true);

        ImGui::TableSetColumnIndex(1);
        refreshFieldStatus(a);
        ImVec4 sc = a.statusError ? redText() : greenText();
        fixedLine(a.status, &sc, 0.0f, true);

        ImGui::TableSetColumnIndex(2);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - (insertW + st.ItemSpacing.x + clearW));
        ImGui::BeginDisabled(!g.ok());
        if (ImGui::Button(S::InsertContent))
            openContentDialog(a);
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(a.cells.empty());
        if (ImGui::Button(S::ClearAll))
        {
            a.cells.clear();
            a.printed.clear();
            a.printHint.clear();
            a.sheet = 0;
            a.startCell = 0;
            markContentChanged(a);
        }
        ImGui::EndDisabled();
        ImGui::EndTable();
    }

    // One reserved line for warnings, one for the usage tip.
    std::string warn;
    if (a.overflowCount > 0)
        warn = fmt(S::TextOverflowFmt, a.overflowCount);
    for (const auto& e : g.errors)
        warn += (warn.empty() ? "" : " · ") + e;
    ImVec4 red = redText(), dis = disabledText();
    fixedLine(warn, &red);
    fixedLine(S::ClickHint, &dis);

    ImGui::BeginChild("##preview", ImVec2(0, 0), ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    drawSheet(a, g);
    ImGui::EndChild();
}

// ---------------------------------------------------------------------------------------------
// Modals
// ---------------------------------------------------------------------------------------------
static bool enterPressed() { return ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false); }
static bool escPressed() { return ImGui::IsKeyPressed(ImGuiKey_Escape, false); }

static void centerNextWindow()
{
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
}

static void drawContentModal(App& a, const Grid& g)
{
    if (a.openContent)
    {
        ImGui::OpenPopup(S::ContentTitle);
        a.openContent = false;
    }
    centerNextWindow();
    if (!ImGui::BeginPopupModal(S::ContentTitle, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        return;

    int per = g.perSheet();
    ImGui::TextDisabled(S::StartPosFmt, a.startCell + 1, a.sheet + 1);
    float w = px(a, 280.0f);
    rowLabel(a, S::Start);
    if (a.focusStart)
    {
        ImGui::SetKeyboardFocusHere();
        a.focusStart = false;
    }
    ImGui::SetNextItemWidth(w);
    ImGui::InputTextWithHint("##start", S::StartHint, a.inStart, sizeof(a.inStart));
    rowLabel(a, S::End);
    ImGui::SetNextItemWidth(w);
    ImGui::InputTextWithHint("##end", S::EndHint, a.inEnd, sizeof(a.inEnd));

    bool series = isSeriesInput(a.inStart, a.inEnd);
    ImGui::TextDisabled("%s", series ? S::ModeSeries : S::ModePlain);
    ImGui::BeginDisabled(!series);
    ImGui::Checkbox(S::KeepZeros, &a.keepZeros);
    ImGui::EndDisabled();

    ImGui::BeginDisabled(series || a.fillSheet);
    rowLabel(a, S::Count);
    ImGui::SetNextItemWidth(px(a, 110.0f));
    ImGui::InputText("##count", a.inCount, sizeof(a.inCount), ImGuiInputTextFlags_CharsDecimal);
    ImGui::EndDisabled();
    ImGui::BeginDisabled(series);
    ImGui::Checkbox(S::FillSheet, &a.fillSheet);
    ImGui::EndDisabled();
    rowLabel(a, S::Copies);
    ImGui::SetNextItemWidth(px(a, 110.0f));
    ImGui::InputText("##copies", a.inCopies, sizeof(a.inCopies), ImGuiInputTextFlags_CharsDecimal);

    computeContent(a, g);
    ImGui::Separator();
    float lineW = px(a, 150.0f) + w; // label column + input width: the dialog never grows
    if (!a.contentError.empty())
    {
        ImVec4 red = redText();
        fixedLine(a.contentError, &red, lineW);
    }
    else if (!a.contentLabels.empty() && per > 0)
    {
        int n = (int)a.contentLabels.size();
        int sheets = (a.startCell + n + per - 1) / per;
        const char* word = sheets == 1 ? S::SheetSingular : S::SheetPlural;
        if (n == 1)
            fixedLine(fmt(S::PreviewLineOneFmt, a.contentLabels.front().c_str(), sheets, word), nullptr, lineW);
        else
            fixedLine(fmt(S::PreviewLineFmt, n, a.contentLabels.front().c_str(), a.contentLabels.back().c_str(), sheets, word),
                      nullptr, lineW);
    }
    else
        fixedLine("", nullptr, lineW);
    ImGui::Separator();

    bool canOk = a.contentError.empty() && !a.contentLabels.empty() && g.ok();
    ImGui::BeginDisabled(!canOk);
    bool ok = ImGui::Button(S::Ok, ImVec2(px(a, 110.0f), 0));
    ImGui::EndDisabled();
    ImGui::SameLine();
    bool cancel = ImGui::Button(S::Cancel, ImVec2(px(a, 110.0f), 0));
    if (canOk && enterPressed())
        ok = true;
    if (escPressed())
        cancel = true;
    if (ok && canOk)
    {
        placeLabels(a, a.contentLabels, per);
        ImGui::CloseCurrentPopup();
    }
    else if (cancel)
        ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

static void drawEditModal(App& a, const Grid& g)
{
    if (a.openEdit)
    {
        ImGui::OpenPopup(S::EditTitle);
        a.openEdit = false;
        a.focusName = true;
    }
    centerNextWindow();
    if (!ImGui::BeginPopupModal(S::EditTitle, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        return;
    int per = std::max(g.perSheet(), 1);
    ImGui::Text(S::EditLabelFmt, (int)(a.editIndex % (size_t)per) + 1, (int)(a.editIndex / (size_t)per) + 1);
    if (a.focusName)
    {
        ImGui::SetKeyboardFocusHere();
        a.focusName = false;
    }
    ImGui::SetNextItemWidth(px(a, 300.0f));
    ImGui::InputText("##edittext", a.editBuf, sizeof(a.editBuf));
    bool ok = ImGui::Button(S::Ok, ImVec2(px(a, 110.0f), 0)) || enterPressed();
    ImGui::SameLine();
    bool cancel = ImGui::Button(S::Cancel, ImVec2(px(a, 110.0f), 0)) || escPressed();
    if (ok)
    {
        if (a.cells.size() <= a.editIndex)
            a.cells.resize(a.editIndex + 1);
        a.cells[a.editIndex] = a.editBuf;
        a.printed.erase((int)(a.editIndex / (size_t)per));
        markContentChanged(a);
        ImGui::CloseCurrentPopup();
    }
    else if (cancel)
        ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

static const char* validateName(const App& a, const std::string& name, int ignoreIdx)
{
    if (name.empty())
        return S::ErrNameEmpty;
    if (name.find_first_of("[]") != std::string::npos)
        return S::ErrNameChars;
    int existing = findSetup(a.cfg, name);
    if (existing >= 0 && existing != ignoreIdx)
        return S::ErrNameExists;
    return nullptr;
}

static void drawNameModal(App& a, bool& openFlag, const char* title, bool rename)
{
    if (openFlag)
    {
        ImGui::OpenPopup(title);
        openFlag = false;
    }
    centerNextWindow();
    if (!ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        return;
    rowLabel(a, S::NameLabel);
    if (a.focusName)
    {
        ImGui::SetKeyboardFocusHere();
        a.focusName = false;
    }
    ImGui::SetNextItemWidth(px(a, 260.0f));
    ImGui::InputText("##name", a.nameBuf, sizeof(a.nameBuf));
    std::string name = trim(a.nameBuf);
    const char* err = validateName(a, name, rename ? a.setupIdx : -1);
    ImVec4 red = redText();
    fixedLine(err ? err : "", &red, px(a, 150.0f + 260.0f));
    ImGui::BeginDisabled(err != nullptr);
    bool ok = ImGui::Button(S::Ok, ImVec2(px(a, 110.0f), 0));
    ImGui::EndDisabled();
    ImGui::SameLine();
    bool cancel = ImGui::Button(S::Cancel, ImVec2(px(a, 110.0f), 0)) || escPressed();
    if (!err && enterPressed())
        ok = true;
    if (ok && !err)
    {
        if (rename)
            a.cfg.setups[(size_t)a.setupIdx].name = name;
        else
        {
            a.cfg.setups.push_back({name, a.cur});
            a.setupIdx = (int)a.cfg.setups.size() - 1;
        }
        a.cfg.lastSetup = name;
        persistConfig(a);
        if (!rename)
            setStatus(a, fmt(S::SavedFmt, name.c_str()), false);
        ImGui::CloseCurrentPopup();
    }
    else if (cancel)
        ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

static bool confirmModal(bool& openFlag, const char* title, const std::string& message, const char* yes, const char* no)
{
    if (openFlag)
    {
        ImGui::OpenPopup(title);
        openFlag = false;
    }
    centerNextWindow();
    bool result = false;
    if (ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextUnformatted(message.c_str());
        ImGui::Spacing();
        if (ImGui::Button(yes, ImVec2(ImGui::GetFontSize() * 7.0f, 0)) || enterPressed())
        {
            result = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(no, ImVec2(ImGui::GetFontSize() * 7.0f, 0)) || escPressed())
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    return result;
}

static void drawSetupModals(App& a)
{
    drawNameModal(a, a.openSaveAs, S::SaveAsTitle, false);
    drawNameModal(a, a.openRename, S::RenameTitle, true);

    const std::string& curName = a.cfg.setups[(size_t)a.setupIdx].name;
    if (confirmModal(a.openDelete, S::DeleteTitle, fmt(S::DeleteConfirmFmt, curName.c_str()), S::Delete, S::Cancel) &&
        a.cfg.setups.size() > 1)
    {
        int idx = a.setupIdx;
        a.cfg.setups.erase(a.cfg.setups.begin() + idx);
        loadSetup(a, std::min(idx, (int)a.cfg.setups.size() - 1));
    }
    if (confirmModal(a.openDiscard, S::DiscardTitle, fmt(S::DiscardFmt, curName.c_str()), S::Discard, S::Cancel) &&
        a.pendingSwitch >= 0)
    {
        loadSetup(a, a.pendingSwitch);
        a.pendingSwitch = -1;
    }
}

// ---------------------------------------------------------------------------------------------
// Frame
// ---------------------------------------------------------------------------------------------
static void drawFrame(App& a)
{
    Grid g = computeGrid(a.cur);
    int per = g.ok() ? g.perSheet() : 0;
    if (per != a.lastPerSheet)
    {
        // Contents re-flow on a new grid; old printed marks no longer apply.
        if (a.lastPerSheet > 0)
        {
            a.printed.clear();
            a.printHint.clear();
        }
        a.lastPerSheet = per;
    }
    if (per > 0)
    {
        a.startCell = std::clamp(a.startCell, 0, per - 1);
        a.sheet = std::clamp(a.sheet, 0, usedSheets(a, per));
    }
    updateOverflow(a);

    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    ImGui::Begin("##main", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoBringToFrontOnFocus);

    ImGui::SetNextWindowSizeConstraints(ImVec2(px(a, 340.0f), 0), ImVec2(vp->WorkSize.x * 0.6f, FLT_MAX));
    ImGui::BeginChild("##left", ImVec2(px(a, 430.0f), 0), ImGuiChildFlags_Borders | ImGuiChildFlags_ResizeX);
    drawSettingsPanel(a, g);
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("##right", ImVec2(0, 0));
    drawRightPanel(a, g);
    ImGui::EndChild();

    drawContentModal(a, g);
    drawEditModal(a, g);
    drawSetupModals(a);
    ImGui::End();
}

// ---------------------------------------------------------------------------------------------
// Win32
// ---------------------------------------------------------------------------------------------
static void saveWindowPlacement(App& a)
{
    WINDOWPLACEMENT wp{};
    wp.length = sizeof(wp);
    if (!a.hwnd || !GetWindowPlacement(a.hwnd, &wp))
        return;
    a.cfg.hasWindowRect = true;
    a.cfg.winX = wp.rcNormalPosition.left;
    a.cfg.winY = wp.rcNormalPosition.top;
    a.cfg.winW = wp.rcNormalPosition.right - wp.rcNormalPosition.left;
    a.cfg.winH = wp.rcNormalPosition.bottom - wp.rcNormalPosition.top;
    a.cfg.winMaximized = wp.showCmd == SW_SHOWMAXIMIZED || IsZoomed(a.hwnd);
}

static LRESULT WINAPI wndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;
    switch (msg)
    {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_resizeWidth = (UINT)LOWORD(lParam);
        g_resizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;
    case WM_GETMINMAXINFO:
    {
        float s = g_app ? g_app->dpi : 1.0f;
        auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        mmi->ptMinTrackSize.x = (LONG)(900 * s);
        mmi->ptMinTrackSize.y = (LONG)(600 * s);
        return 0;
    }
    case WM_DPICHANGED:
    {
        if (g_app)
            g_app->pendingDpi = (float)HIWORD(wParam) / 96.0f;
        const RECT* r = reinterpret_cast<const RECT*>(lParam);
        SetWindowPos(hWnd, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_SETTINGCHANGE:
        if (lParam && g_app && lstrcmpiW(reinterpret_cast<LPCWSTR>(lParam), L"ImmersiveColorScheme") == 0)
            g_app->themeChanged = true;
        if (lParam && g_app && lstrcmpiW(reinterpret_cast<LPCWSTR>(lParam), L"intl") == 0)
        {
            char sep = userDecimalSeparator();
            if (sep != g_app->decSep)
            {
                g_app->decSep = sep;
                ++g_app->fieldGen; // re-format all fields with the new separator
            }
        }
        break;
    case WM_CLOSE:
        if (g_app)
        {
            saveWindowPlacement(*g_app);
            persistConfig(*g_app);
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

static std::wstring fontsDir()
{
    wchar_t buf[MAX_PATH];
    UINT n = GetWindowsDirectoryW(buf, MAX_PATH);
    return (n > 0 && n < MAX_PATH ? std::wstring(buf, n) : std::wstring(L"C:\\Windows")) + L"\\Fonts\\";
}

static bool fileExists(const std::wstring& p)
{
    DWORD attr = GetFileAttributesW(p.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY);
}

static void loadUiFonts(App& a)
{
    ImGuiIO& io = ImGui::GetIO();
    std::wstring segoe = fontsDir() + L"segoeui.ttf";
    if (fileExists(segoe))
    {
        a.uiFont = io.Fonts->AddFontFromFileTTF(narrow(segoe).c_str(), 16.0f, nullptr, io.Fonts->GetGlyphRangesDefault());
        std::wstring symbols = fontsDir() + L"seguisym.ttf";
        if (a.uiFont && fileExists(symbols))
        {
            ImFontConfig merge;
            merge.MergeMode = true; // fallback for symbols such as ✓
            io.Fonts->AddFontFromFileTTF(narrow(symbols).c_str(), 16.0f, &merge);
        }
    }
    if (!a.uiFont)
        a.uiFont = io.Fonts->AddFontDefault();
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR cmdLine, int)
{
    if (cmdLine && std::wcsstr(cmdLine, L"--selftest"))
        return runSelfTests();

    ImGui_ImplWin32_EnableDpiAwareness();

    App app;
    g_app = &app;
    app.decSep = userDecimalSeparator();
    app.cfgPath = configPath();
    std::string detail;
    LoadStatus st = loadConfig(app.cfgPath, app.cfg, detail);
    if (st == LoadStatus::Corrupt)
        app.configWarning = fmt(S::WarnCorruptFmt, detail.c_str());
    else if (!detail.empty())
        app.configWarning = fmt(S::WarnSaveFailedFmt, detail.c_str());
    app.setupIdx = std::max(0, findSetup(app.cfg, app.cfg.lastSetup));
    app.cur = app.cfg.setups[(size_t)app.setupIdx].setup;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_CLASSDC;
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hInstance;
    wc.hIcon = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXICON),
                                 GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
    wc.hIconSm = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                                   GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    if (!wc.hIcon)
        wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"LabelPrinterWnd";
    RegisterClassExW(&wc);

    float scale = ImGui_ImplWin32_GetDpiScaleForMonitor(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY));
    std::wstring title = widen(std::string(S::AppTitle) + " " LABELPRINTER_VERSION_STR);
    app.hwnd = CreateWindowExW(0, wc.lpszClassName, title.c_str(), WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                               (int)(1400 * scale), (int)(900 * scale), nullptr, nullptr, hInstance, nullptr);
    if (!app.hwnd || !createDeviceD3D(app.hwnd))
    {
        cleanupDeviceD3D();
        MessageBoxW(nullptr, S::ErrD3D, title.c_str(), MB_ICONERROR);
        return 1;
    }

    int showCmd = SW_SHOWDEFAULT;
    if (app.cfg.hasWindowRect && app.cfg.winW > 200 && app.cfg.winH > 200)
    {
        RECT r{app.cfg.winX, app.cfg.winY, app.cfg.winX + app.cfg.winW, app.cfg.winY + app.cfg.winH};
        if (MonitorFromRect(&r, MONITOR_DEFAULTTONULL))
        {
            WINDOWPLACEMENT wp{};
            wp.length = sizeof(wp);
            wp.rcNormalPosition = r;
            wp.showCmd = app.cfg.winMaximized ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL;
            SetWindowPlacement(app.hwnd, &wp);
            showCmd = (int)wp.showCmd;
        }
    }
    ShowWindow(app.hwnd, showCmd);
    UpdateWindow(app.hwnd);
    app.dpi = ImGui_ImplWin32_GetDpiScaleForHwnd(app.hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; // all settings live in LabelPrinter.ini
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    rebuildStyle(app.hwnd, app.cfg.theme, app.dpi);
    ImGui_ImplWin32_Init(app.hwnd);
    ImGui_ImplDX11_Init(g_device, g_context);
    loadUiFonts(app);
    app.fontFamilies = enumerateFontFamilies();

    bool done = false;
    while (!done)
    {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        if (g_swapChainOccluded && g_swapChain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED)
        {
            Sleep(10);
            continue;
        }
        g_swapChainOccluded = false;

        if (g_resizeWidth != 0 && g_resizeHeight != 0)
        {
            cleanupRenderTarget();
            g_swapChain->ResizeBuffers(0, g_resizeWidth, g_resizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_resizeWidth = g_resizeHeight = 0;
            createRenderTarget();
        }

        if (app.pendingDpi > 0.0f)
        {
            app.dpi = app.pendingDpi;
            app.pendingDpi = 0.0f;
            rebuildStyle(app.hwnd, app.cfg.theme, app.dpi);
        }
        if (app.themeChanged)
        {
            app.themeChanged = false;
            applyTheme(app.hwnd, app.cfg.theme);
        }
        loadPendingFont(app);

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        drawFrame(app);
        ImGui::Render();

        const ImVec4 bg = ImGui::GetStyle().Colors[ImGuiCol_WindowBg];
        const float clear[4] = {bg.x, bg.y, bg.z, 1.0f};
        g_context->OMSetRenderTargets(1, &g_rtv, nullptr);
        g_context->ClearRenderTargetView(g_rtv, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        HRESULT hr = g_swapChain->Present(1, 0);
        g_swapChainOccluded = hr == DXGI_STATUS_OCCLUDED;
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    cleanupDeviceD3D();
    DestroyWindow(app.hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    g_app = nullptr;
    return 0;
}
