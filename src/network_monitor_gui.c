#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <dwmapi.h>
#include <stdio.h>

#ifdef _MSC_VER
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#endif

// Modern v2.0 Palette
#define COLOR_DARK_BG    RGB(10, 10, 12)
#define COLOR_DARK_CARD  RGB(28, 28, 30)
#define COLOR_LIGHT_BG   RGB(242, 242, 247)
#define COLOR_LIGHT_CARD RGB(255, 255, 255)

#define COLOR_TEXT_DARK      RGB(255, 255, 255)
#define COLOR_TEXT_LIGHT     RGB(0, 0, 0)
#define COLOR_SUBTEXT_DARK   RGB(170, 170, 170)
#define COLOR_SUBTEXT_LIGHT  RGB(100, 100, 100)

#define COLOR_SUN   RGB(255, 200, 0)
#define COLOR_MOON  RGB(100, 149, 237)

#define ID_TIMER_UPDATE 1
#define ID_THEME_BTN    100
#define IDI_APP_ICON    101
#define NUM_CARDS       6
#define APP_VERSION     "2.1.1"

#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0
#endif

typedef struct {
    HWND title_hwnd;
    HWND value_hwnd;
} StatCard;

StatCard cards[NUM_CARDS];
ULONGLONG initial_recv = 0, initial_sent = 0;
ULONGLONG last_recv = 0, last_sent = 0;
ULONGLONG start_tick = 0, last_tick = 0;
HFONT hFontTitle, hFontValue, hFontHeader, hFontIcon;
HBRUSH hBackBrush, hCardBrush;
BOOL isDarkMode = TRUE;
HWND hThemeBtn, hHeader;
int g_dpi = 96;

int ScaleDPI(int val) {
    return MulDiv(val, g_dpi, 96);
}

void enable_dpi_awareness(void) {
    typedef BOOL (WINAPI *PFN_SetProcessDpiAwarenessContext)(HANDLE);
    typedef HRESULT (WINAPI *PFN_SetProcessDpiAwareness)(int);
    typedef BOOL (WINAPI *PFN_SetProcessDPIAware)(void);

    HMODULE hUser32 = GetModuleHandleA("user32.dll");
    if (hUser32) {
        PFN_SetProcessDpiAwarenessContext pSetCtx =
            (PFN_SetProcessDpiAwarenessContext)GetProcAddress(hUser32, "SetProcessDpiAwarenessContext");
        if (pSetCtx && pSetCtx((HANDLE)(INT_PTR)-4)) return; // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
    }
    HMODULE hShcore = LoadLibraryA("shcore.dll");
    if (hShcore) {
        PFN_SetProcessDpiAwareness pSetAware =
            (PFN_SetProcessDpiAwareness)GetProcAddress(hShcore, "SetProcessDpiAwareness");
        if (pSetAware && SUCCEEDED(pSetAware(2))) return; // PROCESS_PER_MONITOR_DPI_AWARE
    }
    if (hUser32) {
        PFN_SetProcessDPIAware pSetLegacy =
            (PFN_SetProcessDPIAware)GetProcAddress(hUser32, "SetProcessDPIAware");
        if (pSetLegacy) pSetLegacy();
    }
}

int query_dpi(HWND hwnd) {
    typedef UINT (WINAPI *PFN_GetDpiForWindow)(HWND);
    HMODULE hUser32 = GetModuleHandleA("user32.dll");
    if (hwnd && hUser32) {
        PFN_GetDpiForWindow pGetDpi =
            (PFN_GetDpiForWindow)GetProcAddress(hUser32, "GetDpiForWindow");
        if (pGetDpi) {
            UINT dpi = pGetDpi(hwnd);
            if (dpi > 0) return (int)dpi;
        }
    }
    HDC hdc = GetDC(hwnd);
    int dpi = hdc ? GetDeviceCaps(hdc, LOGPIXELSX) : 96;
    if (hdc) ReleaseDC(hwnd, hdc);
    return dpi > 0 ? dpi : 96;
}

COLORREF GetAppBGColor()      { return isDarkMode ? COLOR_DARK_BG   : COLOR_LIGHT_BG; }
COLORREF GetAppCardColor()    { return isDarkMode ? COLOR_DARK_CARD : COLOR_LIGHT_CARD; }
COLORREF GetAppTextColor()    { return isDarkMode ? COLOR_TEXT_DARK : COLOR_TEXT_LIGHT; }
COLORREF GetAppSubTextColor() { return isDarkMode ? COLOR_SUBTEXT_DARK : COLOR_SUBTEXT_LIGHT; }

void get_network_stats(ULONGLONG *bytes_recv, ULONGLONG *bytes_sent) {
    PMIB_IF_TABLE2 pIfTable = NULL;
    if (GetIfTable2(&pIfTable) == NO_ERROR) {
        *bytes_recv = 0; *bytes_sent = 0;
        for (ULONG i = 0; i < pIfTable->NumEntries; i++) {
            // Filter: Strictly Hardware interfaces that are UP
            if (pIfTable->Table[i].OperStatus == IfOperStatusUp && 
                pIfTable->Table[i].InterfaceAndOperStatusFlags.HardwareInterface) {
                *bytes_recv += pIfTable->Table[i].InOctets;
                *bytes_sent += pIfTable->Table[i].OutOctets;
            }
        }
        FreeMibTable(pIfTable);
    }
}

void format_bytes(double size, char* buffer, size_t buf_size) {
    const char* powers[] = {"", "K", "M", "G", "T"};
    int n = 0; while (size >= 1024.0 && n < 4) { size /= 1024.0; n++; }
    snprintf(buffer, buf_size, "%.2f %sB", size, powers[n]);
}

void format_speed(double size, char* buffer, size_t buf_size) {
    const char* powers[] = {"", "K", "M", "G", "T"};
    int n = 0; while (size >= 1024.0 && n < 4) { size /= 1024.0; n++; }
    snprintf(buffer, buf_size, "%.2f %sB/s", size, powers[n]);
}

void format_duration(ULONGLONG total_seconds, char* buffer, size_t buf_size) {
    unsigned long hrs = (unsigned long)(total_seconds / 3600);
    unsigned long mins = (unsigned long)((total_seconds % 3600) / 60);
    unsigned long secs = (unsigned long)(total_seconds % 60);
    snprintf(buffer, buf_size, "%02lu:%02lu:%02lu", hrs, mins, secs);
}

void apply_dpi_layout(HWND hwnd) {
    if (hFontHeader) DeleteObject(hFontHeader);
    if (hFontTitle)  DeleteObject(hFontTitle);
    if (hFontValue)  DeleteObject(hFontValue);
    if (hFontIcon)   DeleteObject(hFontIcon);

    hFontHeader = CreateFontA(ScaleDPI(26), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, "Segoe UI");
    hFontTitle  = CreateFontA(ScaleDPI(15), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, "Segoe UI");
    hFontValue  = CreateFontA(ScaleDPI(24), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, "Segoe UI");
    hFontIcon   = CreateFontW(ScaleDPI(32), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI Symbol");

    MoveWindow(hHeader, ScaleDPI(25), ScaleDPI(25), ScaleDPI(300), ScaleDPI(40), TRUE);
    SendMessage(hHeader, WM_SETFONT, (WPARAM)hFontHeader, TRUE);

    MoveWindow(hThemeBtn, ScaleDPI(350), ScaleDPI(20), ScaleDPI(40), ScaleDPI(45), TRUE);
    SendMessage(hThemeBtn, WM_SETFONT, (WPARAM)hFontIcon, TRUE);

    for (int i = 0; i < NUM_CARDS; i++) {
        int y = ScaleDPI(80 + (i * 95));
        MoveWindow(cards[i].title_hwnd, ScaleDPI(38), y + ScaleDPI(16), ScaleDPI(300), ScaleDPI(22), TRUE);
        MoveWindow(cards[i].value_hwnd, ScaleDPI(38), y + ScaleDPI(42), ScaleDPI(300), ScaleDPI(34), TRUE);
        SendMessage(cards[i].title_hwnd, WM_SETFONT, (WPARAM)hFontTitle, TRUE);
        SendMessage(cards[i].value_hwnd, WM_SETFONT, (WPARAM)hFontValue, TRUE);
    }
}

void apply_theme(HWND hwnd) {
    DwmSetWindowAttribute(hwnd, 20, &isDarkMode, sizeof(isDarkMode));
    if (hBackBrush) DeleteObject(hBackBrush);
    if (hCardBrush) DeleteObject(hCardBrush);
    hBackBrush = CreateSolidBrush(GetAppBGColor());
    hCardBrush = CreateSolidBrush(GetAppCardColor());
    SetWindowTextW(hThemeBtn, isDarkMode ? L"\u2600" : L"\u263D");
    RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE: {
            g_dpi = query_dpi(hwnd);

            hHeader = CreateWindowA("STATIC", "ZEAPULSE", WS_VISIBLE | WS_CHILD | SS_LEFT, 0, 0, 0, 0, hwnd, NULL, NULL, NULL);
            hThemeBtn = CreateWindowW(L"STATIC", L"\u2600", WS_VISIBLE | WS_CHILD | SS_CENTER | SS_NOTIFY, 0, 0, 0, 0, hwnd, (HMENU)ID_THEME_BTN, NULL, NULL);

            const char* titles[NUM_CARDS] = {
                "Download Speed", "Upload Speed",
                "Session Download", "Session Upload",
                "Total Session Usage", "Session Time"
            };
            const char* init_vals[NUM_CARDS] = {
                "0.00 B/s", "0.00 B/s",
                "0.00 B", "0.00 B",
                "0.00 B", "00:00:00"
            };
            for (int i = 0; i < NUM_CARDS; i++) {
                cards[i].title_hwnd = CreateWindowA("STATIC", titles[i], WS_VISIBLE | WS_CHILD, 0, 0, 0, 0, hwnd, NULL, NULL, NULL);
                cards[i].value_hwnd = CreateWindowA("STATIC", init_vals[i], WS_VISIBLE | WS_CHILD, 0, 0, 0, 0, hwnd, NULL, NULL, NULL);
            }

            apply_dpi_layout(hwnd);
            apply_theme(hwnd);
            get_network_stats(&initial_recv, &initial_sent);
            last_recv = initial_recv; last_sent = initial_sent;
            start_tick = GetTickCount64();
            last_tick = start_tick;
            SetTimer(hwnd, ID_TIMER_UPDATE, 1000, NULL);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == ID_THEME_BTN && HIWORD(wParam) == STN_CLICKED) {
                isDarkMode = !isDarkMode; apply_theme(hwnd);
            }
            return 0;
        case WM_TIMER: {
            ULONGLONG cur_r, cur_s, cur_tick = GetTickCount64();
            get_network_stats(&cur_r, &cur_s);
            double delta_t = (double)(cur_tick - last_tick) / 1000.0;
            if (delta_t <= 0) delta_t = 1.0;
            
            char buf[64];
            format_speed((double)(cur_r - last_recv) / delta_t, buf, 64); SetWindowTextA(cards[0].value_hwnd, buf);
            format_speed((double)(cur_s - last_sent) / delta_t, buf, 64); SetWindowTextA(cards[1].value_hwnd, buf);
            format_bytes((double)(cur_r - initial_recv), buf, 64); SetWindowTextA(cards[2].value_hwnd, buf);
            format_bytes((double)(cur_s - initial_sent), buf, 64); SetWindowTextA(cards[3].value_hwnd, buf);
            format_bytes((double)(cur_r - initial_recv + cur_s - initial_sent), buf, 64); SetWindowTextA(cards[4].value_hwnd, buf);
            format_duration((cur_tick - start_tick) / 1000, buf, 64); SetWindowTextA(cards[5].value_hwnd, buf);
            
            last_recv = cur_r; last_sent = cur_s; last_tick = cur_tick;
            return 0;
        }
        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wParam; HWND hctrl = (HWND)lParam;
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, GetAppTextColor());
            if (hctrl == hThemeBtn) { SetTextColor(hdc, isDarkMode ? COLOR_SUN : COLOR_MOON); return (LRESULT)hBackBrush; }
            if (hctrl == hHeader) return (LRESULT)hBackBrush;
            for(int i=0; i<NUM_CARDS; i++) {
                if (hctrl == cards[i].title_hwnd || hctrl == cards[i].value_hwnd) {
                    if (hctrl == cards[i].title_hwnd) SetTextColor(hdc, GetAppSubTextColor());
                    return (LRESULT)hCardBrush;
                }
            }
            return (LRESULT)hBackBrush;
        }
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc; GetClientRect(hwnd, &rc);
            FillRect(hdc, &rc, hBackBrush);
            HPEN hOldPen = (HPEN)SelectObject(hdc, GetStockObject(NULL_PEN));
            HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hCardBrush);
            for (int i = 0; i < NUM_CARDS; i++) {
                int y = ScaleDPI(80 + (i * 95));
                RoundRect(hdc, ScaleDPI(18), y, ScaleDPI(18 + 364), y + ScaleDPI(86), ScaleDPI(18), ScaleDPI(18));
            }
            SelectObject(hdc, hOldBrush);
            SelectObject(hdc, hOldPen);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DPICHANGED: {
            g_dpi = HIWORD(wParam);
            RECT* prc = (RECT*)lParam;
            SetWindowPos(hwnd, NULL, prc->left, prc->top, prc->right - prc->left, prc->bottom - prc->top, SWP_NOZORDER | SWP_NOACTIVATE);
            apply_dpi_layout(hwnd);
            InvalidateRect(hwnd, NULL, TRUE);
            return 0;
        }
        case WM_DESTROY:
            KillTimer(hwnd, ID_TIMER_UPDATE);
            if (hFontHeader) DeleteObject(hFontHeader);
            if (hFontTitle)  DeleteObject(hFontTitle);
            if (hFontValue)  DeleteObject(hFontValue);
            if (hFontIcon)   DeleteObject(hFontIcon);
            if (hBackBrush)  DeleteObject(hBackBrush);
            if (hCardBrush)  DeleteObject(hCardBrush);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow) {
    enable_dpi_awareness();
    g_dpi = query_dpi(NULL);

    const char* NAME = "ZeaPulse";
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInst;
    wc.lpszClassName = NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(hInst, MAKEINTRESOURCE(IDI_APP_ICON));
    RegisterClass(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT rc = {0, 0, ScaleDPI(400), ScaleDPI(680)};
    AdjustWindowRectEx(&rc, style, FALSE, 0);

    HWND hwnd = CreateWindowEx(0, NAME, "ZeaPulse v" APP_VERSION,
        style,
        CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top, NULL, NULL, hInst, NULL);
    ShowWindow(hwnd, nShow);
    MSG msg; while (GetMessage(&msg, NULL, 0, 0)) { TranslateMessage(&msg); DispatchMessage(&msg); }
    return 0;
}
