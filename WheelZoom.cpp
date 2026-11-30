// WheelZoom - Notepad++ plugin
// - Strg+Mausrad zoomt nicht mehr, sondern scrollt normal (abschaltbar)
// - Alt+Mausrad zoomt stattdessen (abschaltbar)
#include <windows.h>
#include <commctrl.h>
#include <shlwapi.h>
#include <string>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "user32.lib")

// ---- minimale Notepad++ / Scintilla Schnittstelle ----
struct NppData { HWND _nppHandle; HWND _scintillaMainHandle; HWND _scintillaSecondHandle; };
struct ShortcutKey { bool _isCtrl; bool _isAlt; bool _isShift; UCHAR _key; };
typedef void(__cdecl* PFUNCPLUGINCMD)();
struct FuncItem { wchar_t _itemName[64]; PFUNCPLUGINCMD _pFunc; int _cmdID; bool _init2Check; ShortcutKey* _pShKey; };
struct SCNotification { NMHDR nmhdr; /* Rest wird nicht benötigt */ };

#define NPPMSG                    (WM_USER + 1000)
#define NPPM_SETMENUITEMCHECK     (NPPMSG + 40)
#define NPPM_GETPLUGINSCONFIGDIR  (NPPMSG + 46)
#define NPPN_FIRST                1000
#define NPPN_READY                (NPPN_FIRST + 1)
#define NPPN_SHUTDOWN             (NPPN_FIRST + 9)
#define SCI_LINESCROLL            2168
#define SCI_ZOOMIN                2333
#define SCI_ZOOMOUT               2334

static const wchar_t PLUGIN_NAME[] = L"WheelZoom";
static NppData g_npp;
static bool g_blockCtrl = true;   // Strg+Rad scrollt statt zu zoomen
static bool g_altZoom = true;     // Alt+Rad zoomt
static bool g_swallowAltUp = false;
static int  g_wheelAccum = 0;
static std::wstring g_iniPath;

static void cmdToggleCtrl();
static void cmdToggleAlt();
static void cmdAbout();

static FuncItem g_funcs[] = {
    { L"Ctrl+Mouse wheel: scroll instead of zoom", cmdToggleCtrl, 0, true,  nullptr },
    { L"Alt+Mouse wheel: zoom",                    cmdToggleAlt,  0, true,  nullptr },
    { L"---",                                      nullptr,       0, false, nullptr },
    { L"About...",                                 cmdAbout,      0, false, nullptr },
};
static const int FUNC_COUNT = sizeof(g_funcs) / sizeof(g_funcs[0]);

// ---- Sprache (Deutsch, wenn Notepad++ auf Deutsch läuft, sonst Englisch) ----
static bool g_german = false;
struct Texts { const wchar_t* ctrl; const wchar_t* alt; const wchar_t* about; const wchar_t* aboutText; };
static const Texts TXT_EN = {
    L"Ctrl+Mouse wheel: scroll instead of zoom",
    L"Alt+Mouse wheel: zoom",
    L"About...",
    L"WheelZoom 1.0.5\n\n"
    L"Ctrl+Mouse wheel scrolls normally instead of changing the font size.\n"
    L"Alt+Mouse wheel zooms.\n\n"
    L"Restore default zoom: Ctrl+Num/ (View > Zoom).\n\n"
    L"MIT License - Mindworker" };
static const Texts TXT_DE = {
    L"Strg+Mausrad: scrollen statt zoomen",
    L"Alt+Mausrad: zoomen",
    L"Info...",
    L"WheelZoom 1.0.5\n\n"
    L"Strg+Mausrad scrollt normal, statt die Schriftgröße zu ändern.\n"
    L"Alt+Mausrad zoomt.\n\n"
    L"Zoom zurücksetzen: Strg+Num/ (Ansicht > Zoom).\n\n"
    L"MIT-Lizenz - Mindworker" };
static const Texts& T() { return g_german ? TXT_DE : TXT_EN; }

#define NPPM_GETMENUHANDLE          (NPPMSG + 25)
#define NPPPLUGINMENU               0
#define NPPM_GETNATIVELANGFILENAME  (NPPMSG + 116)
#define NPPN_NATIVELANGCHANGED      (NPPN_FIRST + 31)

static void detectLanguage() {
    char file[MAX_PATH] = {};
    SendMessageW(g_npp._nppHandle, NPPM_GETNATIVELANGFILENAME, MAX_PATH, (LPARAM)file);
    if (file[0]) g_german = _strnicmp(file, "german", 6) == 0;
    else         g_german = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_GERMAN;
}
static void applyMenuTexts() {
    HMENU menu = (HMENU)SendMessageW(g_npp._nppHandle, NPPM_GETMENUHANDLE, NPPPLUGINMENU, 0);
    if (!menu) return;
    const wchar_t* names[] = { T().ctrl, T().alt, nullptr, T().about };
    for (int i = 0; i < FUNC_COUNT; ++i) {
        if (!names[i]) continue;
        MENUITEMINFOW mii = { sizeof(mii) };
        mii.fMask = MIIM_STRING;
        mii.dwTypeData = const_cast<wchar_t*>(names[i]);
        SetMenuItemInfoW(menu, g_funcs[i]._cmdID, FALSE, &mii);
    }
}

// ---- Einstellungen ----
static void loadSettings() {
    wchar_t dir[MAX_PATH] = {};
    SendMessageW(g_npp._nppHandle, NPPM_GETPLUGINSCONFIGDIR, MAX_PATH, (LPARAM)dir);
    g_iniPath = std::wstring(dir) + L"\\WheelZoom.ini";
    g_blockCtrl = GetPrivateProfileIntW(L"Settings", L"BlockCtrlWheel", 1, g_iniPath.c_str()) != 0;
    g_altZoom   = GetPrivateProfileIntW(L"Settings", L"AltWheelZoom",   1, g_iniPath.c_str()) != 0;
}
static void saveSettings() {
    if (g_iniPath.empty()) return;
    WritePrivateProfileStringW(L"Settings", L"BlockCtrlWheel", g_blockCtrl ? L"1" : L"0", g_iniPath.c_str());
    WritePrivateProfileStringW(L"Settings", L"AltWheelZoom",   g_altZoom   ? L"1" : L"0", g_iniPath.c_str());
}
static void updateChecks() {
    SendMessageW(g_npp._nppHandle, NPPM_SETMENUITEMCHECK, g_funcs[0]._cmdID, g_blockCtrl);
    SendMessageW(g_npp._nppHandle, NPPM_SETMENUITEMCHECK, g_funcs[1]._cmdID, g_altZoom);
}
static void cmdToggleCtrl() { g_blockCtrl = !g_blockCtrl; updateChecks(); saveSettings(); }
static void cmdToggleAlt()  { g_altZoom = !g_altZoom;     updateChecks(); saveSettings(); }
static void cmdAbout() {
    MessageBoxW(g_npp._nppHandle, T().aboutText, PLUGIN_NAME, MB_OK | MB_ICONINFORMATION);
}

// ---- Subclassing der Scintilla-Fenster ----
static LRESULT CALLBACK SciProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) {
    switch (msg) {
    case WM_MOUSEWHEEL: {
        const bool ctrl = (GET_KEYSTATE_WPARAM(wParam) & MK_CONTROL) != 0;
        const bool alt  = GetKeyState(VK_MENU) < 0;
        const int delta = GET_WHEEL_DELTA_WPARAM(wParam);

        if (alt && !ctrl && g_altZoom) {
            g_wheelAccum += delta;
            while (g_wheelAccum >= WHEEL_DELTA)  { SendMessageW(hwnd, SCI_ZOOMIN, 0, 0);  g_wheelAccum -= WHEEL_DELTA; }
            while (g_wheelAccum <= -WHEEL_DELTA) { SendMessageW(hwnd, SCI_ZOOMOUT, 0, 0); g_wheelAccum += WHEEL_DELTA; }
            g_swallowAltUp = true;   // verhindert, dass beim Loslassen von Alt das Menü aufgeht
            return 0;
        }
        if (ctrl && g_blockCtrl) {
            UINT lines = 3;
            SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0, &lines, 0);
            if (lines == WHEEL_PAGESCROLL) lines = 20;
            g_wheelAccum += delta;
            int notches = g_wheelAccum / WHEEL_DELTA;
            if (notches != 0) {
                g_wheelAccum -= notches * WHEEL_DELTA;
                SendMessageW(hwnd, SCI_LINESCROLL, 0, -notches * (int)lines);
            }
            return 0;
        }
        g_wheelAccum = 0;
        break;
    }
    case WM_SYSKEYUP:
    case WM_KEYUP:
        if (wParam == VK_MENU && g_swallowAltUp) { g_swallowAltUp = false; return 0; }
        break;
    case WM_SYSKEYDOWN:
        if (wParam == VK_MENU && !(lParam & (1 << 30))) g_swallowAltUp = false; // neuer Alt-Druck
        break;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static void hook()   { SetWindowSubclass(g_npp._scintillaMainHandle, SciProc, 1, 0); SetWindowSubclass(g_npp._scintillaSecondHandle, SciProc, 1, 0); }
static void unhook() { RemoveWindowSubclass(g_npp._scintillaMainHandle, SciProc, 1); RemoveWindowSubclass(g_npp._scintillaSecondHandle, SciProc, 1); }

// ---- Plugin-Exporte ----
extern "C" __declspec(dllexport) void setInfo(NppData data) { g_npp = data; loadSettings(); hook(); }
extern "C" __declspec(dllexport) const wchar_t* getName() { return PLUGIN_NAME; }
extern "C" __declspec(dllexport) FuncItem* getFuncsArray(int* n) {
    g_funcs[0]._init2Check = g_blockCtrl;
    g_funcs[1]._init2Check = g_altZoom;
    *n = FUNC_COUNT;
    return g_funcs;
}
extern "C" __declspec(dllexport) void beNotified(SCNotification* n) {
    if (n->nmhdr.hwndFrom != g_npp._nppHandle) return;
    if (n->nmhdr.code == NPPN_READY || n->nmhdr.code == NPPN_NATIVELANGCHANGED) {
        detectLanguage();
        applyMenuTexts();
        updateChecks();
    }
    else if (n->nmhdr.code == NPPN_SHUTDOWN) unhook();
}
extern "C" __declspec(dllexport) LRESULT messageProc(UINT, WPARAM, LPARAM) { return TRUE; }
extern "C" __declspec(dllexport) BOOL isUnicode() { return TRUE; }

BOOL APIENTRY DllMain(HMODULE, DWORD, LPVOID) { return TRUE; }
