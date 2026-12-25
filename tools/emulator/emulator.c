// GUI emulator for Windows
// This code is a simple Windows GUI application that emulates the display of
// an e-paper device, rendering the ink-tag GUI firmware natively on the host.

#define _CRT_SECURE_NO_WARNINGS

#include <stdint.h>
#include <string.h>
#include <time.h>
#include <wchar.h>
#include <windows.h>

#include "inktag_gui.h"
#include "inktag_gui_assets.h"
#include "inktag_gui_asset_package.h"
#include "inktag_gui_fonts.h"
#undef u8g2_font_wqy9_t_lunar
#undef u8g2_font_wqy12_t_lunar
#undef u8g2_font_helvB14_tn
#undef u8g2_font_helvB18_tn
#include "fonts_ui.h"
#include "Adafruit_GFX.h"

#define BITMAP_WIDTH  250
#define BITMAP_HEIGHT 128
#define WINDOW_WIDTH  350
#define WINDOW_HEIGHT 250

// Global variables
HINSTANCE g_hInstance;
HWND g_hwnd;
HDC g_paintHDC = NULL;
display_mode_t g_display_mode = MODE_CALENDAR;
BOOL g_bwr_mode = TRUE;
uint8_t g_week_start = 0;
time_t g_display_time;
struct tm g_tm_time;

static uint8_t g_package[32768];
static uint32_t g_package_size;
static inktag_gui_asset_entry_t g_entries[6];
static bool g_asset_active;

/* -------------------------------------------------------------------------- */
/* Port stubs                                                                 */
/* -------------------------------------------------------------------------- */

bool inktag_gui_assets_begin(void)
{
    if (g_asset_active)
        return false;
    g_asset_active = true;
    return true;
}

void inktag_gui_assets_end(void)
{
    g_asset_active = false;
}

bool inktag_gui_assets_healthy(void)
{
    return g_asset_active;
}

bool inktag_gui_asset_font_read_failed(void)
{
    return false;
}

uint8_t inktag_gui_asset_read_byte(const uint8_t *address)
{
    return address ? *address : 0;
}

const uint8_t *inktag_gui_asset_font(uint8_t id)
{
    static const uint8_t *const defaults[] = {
        font_ui_r13,
        font_ui_b16,
        font_ui_r13,
        font_ui_b16,
    };

    if (id >= 4u)
        return NULL;

    return g_package_size ? g_package + g_entries[id].offset : defaults[id];
}

/* -------------------------------------------------------------------------- */
/* Bitmap rendering callback                                                  */
/* -------------------------------------------------------------------------- */

void DrawBitmap(void *user_data, uint8_t *black, uint8_t *color, uint16_t x,
                uint16_t y, uint16_t w, uint16_t h)
{
    (void)user_data;
    HDC hdc = g_paintHDC;
    if (!hdc)
        return;

    int scale = 1;

    /* BITMAPINFO only reserves space for one RGBQUAD; allocate room for the
     * full 16-entry color table we actually use. */
    size_t bmi_size = sizeof(BITMAPINFO) + (16u - 1u) * sizeof(RGBQUAD);
    BITMAPINFO *bmi = (BITMAPINFO *)malloc(bmi_size);
    if (!bmi)
        return;

    ZeroMemory(bmi, bmi_size);
    bmi->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi->bmiHeader.biWidth = w;
    bmi->bmiHeader.biHeight = -h;  /* Negative for top-down bitmap */
    bmi->bmiHeader.biPlanes = 1;
    bmi->bmiHeader.biBitCount = 4;  /* 4 bits per pixel */
    bmi->bmiHeader.biCompression = BI_RGB;
    bmi->bmiHeader.biClrUsed = 16;  /* 16 colors (2^4) */

    /* Color 0: White */
    bmi->bmiColors[0].rgbBlue = 255;
    bmi->bmiColors[0].rgbGreen = 255;
    bmi->bmiColors[0].rgbRed = 255;

    /* Color 1: Black */
    bmi->bmiColors[1].rgbBlue = 0;
    bmi->bmiColors[1].rgbGreen = 0;
    bmi->bmiColors[1].rgbRed = 0;

    /* Color 2: Red */
    bmi->bmiColors[2].rgbBlue = 0;
    bmi->bmiColors[2].rgbGreen = 0;
    bmi->bmiColors[2].rgbRed = 255;

    /* Create 4-bit bitmap data */
    int pixelsPerByte = 2;
    int bytesPerRow = ((w + pixelsPerByte - 1) / pixelsPerByte);
    /* Align to DWORD boundary (4 bytes) */
    bytesPerRow = ((bytesPerRow + 3) / 4) * 4;
    int totalSize = bytesPerRow * h;

    uint8_t *bitmap4bit = (uint8_t *)malloc(totalSize);
    if (!bitmap4bit) {
        free(bmi);
        return;
    }
    memset(bitmap4bit, 0, totalSize);  /* Initialize to white (0) */

    int ePaperBytesPerRow = (w + 7) / 8;
    for (int row = 0; row < h; row++) {
        for (int col = 0; col < w; col++) {
            int bytePos = row * ePaperBytesPerRow + col / 8;
            int bitPos = 7 - (col % 8);

            int blackBit = !((black[bytePos] >> bitPos) & 0x01);
            int colorBit = color ? !((color[bytePos] >> bitPos) & 0x01) : 0;

            uint8_t pixelValue = colorBit ? 2 : (blackBit ? 1 : 0);

            int bitmap4bitBytePos = row * bytesPerRow + col / pixelsPerByte;
            int isHighNibble = (col % pixelsPerByte) == 0;

            if (isHighNibble) {
                bitmap4bit[bitmap4bitBytePos] &= 0x0F;
                bitmap4bit[bitmap4bitBytePos] |= (pixelValue << 4);
            } else {
                bitmap4bit[bitmap4bitBytePos] &= 0xF0;
                bitmap4bit[bitmap4bitBytePos] |= pixelValue;
            }
        }
    }

    /* Draw the bitmap at its position within the client area */
    RECT clientRect;
    GetClientRect(g_hwnd, &clientRect);
    int drawX = (clientRect.right - BITMAP_WIDTH * scale) / 2;
    int drawY = (clientRect.bottom - BITMAP_HEIGHT * scale) / 2;

    StretchDIBits(hdc, drawX + x * scale, drawY + y * scale, w * scale,
                  h * scale, 0, 0, w, h, bitmap4bit, bmi,
                  DIB_RGB_COLORS, SRCCOPY);

    free(bitmap4bit);
    free(bmi);
}

/* -------------------------------------------------------------------------- */
/* Window procedure                                                           */
/* -------------------------------------------------------------------------- */

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
        case WM_CREATE:
            g_display_time = time(NULL) + 8 * 3600;
            SetTimer(hwnd, 1, 1000, NULL);
            return 0;

        case WM_TIMER:
            if (g_display_mode == MODE_CLOCK || g_display_mode == MODE_CALENDAR) {
                g_display_time = time(NULL) + 8 * 3600;
                if (g_display_time % 60 == 0) {
                    InvalidateRect(hwnd, NULL, FALSE);
                }
            }
            return 0;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            g_paintHDC = hdc;

            RECT clientRect;
            GetClientRect(hwnd, &clientRect);

            HBRUSH bgBrush = CreateSolidBrush(RGB(240, 240, 240));
            FillRect(hdc, &clientRect, bgBrush);
            DeleteObject(bgBrush);

            int scale = 1;
            int drawX = (clientRect.right - BITMAP_WIDTH * scale) / 2;
            int drawY = (clientRect.bottom - BITMAP_HEIGHT * scale) / 2;

            HPEN borderPen = CreatePen(PS_DOT, 1, RGB(0, 0, 255));
            HPEN oldPen = SelectObject(hdc, borderPen);
            HBRUSH oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Rectangle(hdc, drawX - 1, drawY - 1,
                      drawX + BITMAP_WIDTH * scale + 1,
                      drawY + BITMAP_HEIGHT * scale + 1);
            SelectObject(hdc, oldPen);
            SelectObject(hdc, oldBrush);
            DeleteObject(borderPen);

            const wchar_t *modeText =
                (g_display_mode == MODE_CLOCK) ? L"Clock Mode" :
                (g_display_mode == MODE_CALENDAR) ? L"Calendar Mode" :
                (g_display_mode == MODE_PICTURE) ? L"Picture Mode" :
                (g_display_mode == MODE_DEVICE_INFO) ? L"Device Info" :
                (g_display_mode == MODE_LOW_BATTERY) ? L"Low Battery" :
                                                       L"Calendar Mode";
            SetTextColor(hdc, RGB(50, 50, 50));
            SetBkMode(hdc, TRANSPARENT);

            HFONT modeFont = CreateFontW(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                        CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                        DEFAULT_PITCH | FF_SWISS, L"Arial");
            HFONT oldFont = SelectObject(hdc, modeFont);

            SIZE modeTextSize;
            GetTextExtentPoint32W(hdc, modeText, wcslen(modeText), &modeTextSize);
            int modeCenteredX = drawX + (BITMAP_WIDTH - modeTextSize.cx) / 2;
            TextOutW(hdc, modeCenteredX, drawY - 20, modeText, wcslen(modeText));

            SelectObject(hdc, oldFont);
            DeleteObject(modeFont);

            const wchar_t helpText[] =
                L"Space - Toggle | R - Toggle Color | W - Week Start | Arrows - Date/Month";
            int helpTextY = drawY + BITMAP_HEIGHT * scale + 5;
            SetTextColor(hdc, RGB(80, 80, 80));

            HFONT helpFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                        CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                        DEFAULT_PITCH | FF_SWISS, L"Arial");
            SelectObject(hdc, helpFont);

            SIZE textSize;
            GetTextExtentPoint32W(hdc, helpText, wcslen(helpText), &textSize);
            int centeredX = drawX + (BITMAP_WIDTH - textSize.cx) / 2;
            TextOutW(hdc, centeredX, helpTextY, helpText, wcslen(helpText));

            SelectObject(hdc, oldFont);
            DeleteObject(helpFont);

            gui_data_t data = {0};
            data.mode = g_display_mode;
            data.color = g_bwr_mode ? 2 : 1;
            data.width = BITMAP_WIDTH;
            data.height = BITMAP_HEIGHT;
            data.visible_x = 0;
            data.visible_y = 0;
            data.visible_width = BITMAP_WIDTH;
            data.visible_height = BITMAP_HEIGHT;
            data.force_rotation = true;
            data.rotation = GFX_ROTATE_0;
            data.mirror_x = false;
            data.mirror_y = false;
            data.native_ui_scale = 0;
            data.timestamp = (uint32_t)g_display_time;
            data.week_start = g_week_start;
            data.temperature = 25;
            data.voltage = 2920u;
            data.activated = true;
            data.brand_hidden = false;
            data.board_name = "VN-213";
            data.board_name_short = "VN-213";
            data.screen_info = "128x250";
            data.device_name = "InkTag Emulator";
            data.mcu_name = "nRF52811";

            strcpy(data.ssid, "NRF_EPD_84AC");
            data.bluetooth_name = "NRF_EPD_84AC";

            DrawGUI(&data, DrawBitmap, NULL);

            g_paintHDC = NULL;

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_KEYDOWN:
            if (wParam == VK_SPACE) {
                g_display_mode =
                    g_display_mode == MODE_CALENDAR ? MODE_CLOCK : MODE_CALENDAR;
                InvalidateRect(hwnd, NULL, TRUE);
            } else if (wParam == 'R') {
                g_bwr_mode = !g_bwr_mode;
                InvalidateRect(hwnd, NULL, TRUE);
            } else if (wParam == 'W') {
                g_week_start++;
                if (g_week_start > 6)
                    g_week_start = 0;
                InvalidateRect(hwnd, NULL, TRUE);
            } else if (wParam == VK_UP || wParam == VK_DOWN ||
                       wParam == VK_LEFT || wParam == VK_RIGHT) {
                g_tm_time = *localtime(&g_display_time);

                if (wParam == VK_UP) {
                    g_tm_time.tm_mon++;
                    if (g_tm_time.tm_mon > 11) {
                        g_tm_time.tm_mon = 0;
                        g_tm_time.tm_year++;
                    }
                } else if (wParam == VK_DOWN) {
                    g_tm_time.tm_mon--;
                    if (g_tm_time.tm_mon < 0) {
                        g_tm_time.tm_mon = 11;
                        g_tm_time.tm_year--;
                    }
                } else if (wParam == VK_RIGHT) {
                    g_tm_time.tm_mday++;
                } else if (wParam == VK_LEFT) {
                    g_tm_time.tm_mday--;
                }

                g_display_time = mktime(&g_tm_time);
                InvalidateRect(hwnd, NULL, TRUE);
            }
            return 0;

        case WM_DESTROY:
            KillTimer(hwnd, 1);
            PostQuitMessage(0);
            return 0;

        default:
            return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

/* -------------------------------------------------------------------------- */
/* Entry point                                                                */
/* -------------------------------------------------------------------------- */

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow)
{
    (void)hPrevInstance;
    (void)lpCmdLine;

    g_hInstance = hInstance;

    WNDCLASSW wc = {0};
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"InkTagEmulator";

    if (!RegisterClassW(&wc)) {
        MessageBoxW(NULL, L"Window Registration Failed!", L"Error",
                    MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    g_hwnd = CreateWindowW(L"InkTagEmulator", L"InkTag Emulator",
                           WS_POPUPWINDOW | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                           CW_USEDEFAULT, CW_USEDEFAULT,
                           WINDOW_WIDTH, WINDOW_HEIGHT,
                           NULL, NULL, hInstance, NULL);

    if (!g_hwnd) {
        MessageBoxW(NULL, L"Window Creation Failed!", L"Error",
                    MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    ShowWindow(g_hwnd, nCmdShow);
    UpdateWindow(g_hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}