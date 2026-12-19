#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>
#include <windows.h>

#include "inktag_gui.h"
#include "inktag_gui_assets.h"
#include "inktag_gui_asset_package.h"
#include "inktag_gui_fonts.h"

#define EMU_WIDTH 250
#define EMU_HEIGHT 128
#define EMU_SCALE 2
#define EMU_WINDOW_WIDTH 620
#define EMU_WINDOW_HEIGHT 460

static HWND g_window;
static display_mode_t g_mode = MODE_CALENDAR;
static uint16_t g_color = 2;
static uint8_t g_week_start = 0;
static time_t g_display_time;
static uint8_t g_pixels[EMU_WIDTH * EMU_HEIGHT * 3];

static uint8_t g_package[32768];
static uint32_t g_package_size;
static inktag_gui_asset_package_header_t g_package_header;
static inktag_gui_asset_entry_t g_entries[6];
static bool g_asset_active;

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
        inktag_gui_fallback_font_wqy9,
        inktag_gui_fallback_font_wqy12,
        inktag_gui_fallback_font_helvB14,
        inktag_gui_fallback_font_helvB18,
    };

    if (id >= 4)
        return NULL;

    return g_package_size ? g_package + g_entries[id].offset : defaults[id];
}

bool inktag_gui_assets_role_snapshot(inktag_gui_role_snapshot_t *out)
{
    memset(out, 0, sizeof(*out));
    out->entry_count = 4;

    if (!g_package_size)
        return true;

    out->schema = INKTAG_GUI_NATIVE_PACKAGE_SCHEMA;
    out->entry_count = g_package_header.entry_count;
    out->generation = g_package_header.generation;
    out->crc32 = g_package_header.package_crc32;

    if (g_package_header.entry_count == 6) {
        for (uint8_t i = 0; i < 2; i++) {
            out->large[i] = g_package + g_entries[i + 4].offset;
            out->length[i] = g_entries[i + 4].length;
        }
    }

    return true;
}

static void draw_bitmap(void *user_data,
                        uint8_t *black,
                        uint8_t *color,
                        uint16_t x,
                        uint16_t y,
                        uint16_t w,
                        uint16_t h)
{
    (void)user_data;

    uint16_t row_bytes = (EMU_WIDTH + 7) / 8;

    if (!black)
        return;

    for (uint16_t row = 0; row < h && y + row < EMU_HEIGHT; row++) {
        for (uint16_t column = 0;
             column < w && x + column < EMU_WIDTH;
             column++) {
            uint32_t byte_offset =
                (uint32_t)(row_bytes * (y + row)) +
                ((x + column) / 8);

            uint8_t bit = 7 - ((x + column) & 7);
            bool is_black = !(black[byte_offset] & (1u << bit));
            bool is_color = color &&
                            !(color[byte_offset] & (1u << bit));

            uint32_t pixel_offset =
                ((uint32_t)(y + row) * EMU_WIDTH +
                 (x + column)) * 3;

            if (is_color) {
                g_pixels[pixel_offset + 0] = 255;
                g_pixels[pixel_offset + 1] = 0;
                g_pixels[pixel_offset + 2] = 0;
            } else if (is_black) {
                g_pixels[pixel_offset + 0] = 0;
                g_pixels[pixel_offset + 1] = 0;
                g_pixels[pixel_offset + 2] = 0;
            } else {
                g_pixels[pixel_offset + 0] = 255;
                g_pixels[pixel_offset + 1] = 255;
                g_pixels[pixel_offset + 2] = 255;
            }
        }
    }
}

static void render_gui(void)
{
    memset(g_pixels, 255, sizeof(g_pixels));

    gui_data_t data = {0};
    data.mode = g_mode;
    data.color = g_color;
    data.width = EMU_WIDTH;
    data.height = EMU_HEIGHT;
    data.visible_x = 0;
    data.visible_y = 0;
    data.visible_width = EMU_WIDTH;
    data.visible_height = EMU_HEIGHT;
    data.force_rotation = true;
    data.rotation = GFX_ROTATE_0;
    data.mirror_x = false;
    data.mirror_y = false;
    data.native_ui_scale = 0;
    data.timestamp = (uint32_t)g_display_time;
    data.week_start = g_week_start;
    data.temperature = 25;
    data.voltage = 2920;
    data.activated = true;
    data.brand_hidden = false;
    data.board_name = "VN-213";
    data.board_name_short = "VN-213";
    data.screen_info = "128x250";
    data.device_name = "InkTag Emulator";
    data.mcu_name = "nRF52811";

    strcpy(data.ssid, "NRF_EPD_EMU");
    data.bluetooth_name = "NRF_EPD_EMU";

    uint32_t buffer_size =
        (uint32_t)((EMU_WIDTH + 7) / 8) * EMU_HEIGHT * 2;

    uint8_t *render_buffer = malloc(buffer_size);
    if (!render_buffer)
        return;

    gui_options_t options = {0};
    options.color_plane = GFX_COLOR_PLANE_ALL;
    options.force_buffer_color = true;
    options.buffer_color = g_color;
    options.prefer_full_frame = true;
    options.render_buffer = render_buffer;
    options.render_buffer_size = buffer_size;

    DrawGUIEx(&data, draw_bitmap, NULL, &options);

    free(render_buffer);
}

static void paint_window(HWND window)
{
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(window, &ps);

    RECT client;
    GetClientRect(window, &client);

    HBRUSH background =
        CreateSolidBrush(RGB(235, 235, 235));

    FillRect(hdc, &client, background);
    DeleteObject(background);

    render_gui();

    int row_bytes =
        ((EMU_WIDTH * 3 + 3) / 4) * 4;

    uint32_t image_size =
        (uint32_t)row_bytes * EMU_HEIGHT;

    uint8_t *dib = calloc(1, image_size);
    if (!dib) {
        EndPaint(window, &ps);
        return;
    }

    for (int y = 0; y < EMU_HEIGHT; y++) {
        for (int x = 0; x < EMU_WIDTH; x++) {
            uint32_t source =
                ((uint32_t)y * EMU_WIDTH + x) * 3;

            uint32_t target =
                (uint32_t)y * row_bytes + x * 3;

            dib[target + 0] = g_pixels[source + 2];
            dib[target + 1] = g_pixels[source + 1];
            dib[target + 2] = g_pixels[source + 0];
        }
    }

    BITMAPINFO bmi = {0};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = EMU_WIDTH;
    bmi.bmiHeader.biHeight = -EMU_HEIGHT;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 24;
    bmi.bmiHeader.biCompression = BI_RGB;

    int draw_width = EMU_WIDTH * EMU_SCALE;
    int draw_height = EMU_HEIGHT * EMU_SCALE;

    int draw_x = (client.right - draw_width) / 2;
    int draw_y = (client.bottom - draw_height) / 2;

    StretchDIBits(
        hdc,
        draw_x,
        draw_y,
        draw_width,
        draw_height,
        0,
        0,
        EMU_WIDTH,
        EMU_HEIGHT,
        dib,
        &bmi,
        DIB_RGB_COLORS,
        SRCCOPY);

    /* Draw border around the bitmap area */
    HPEN borderPen = CreatePen(PS_DOT, 1, RGB(0, 0, 255));
    HPEN oldPen = SelectObject(hdc, borderPen);
    HBRUSH oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, draw_x - 1, draw_y - 1,
              draw_x + draw_width + 1,
              draw_y + draw_height + 1);
    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(borderPen);

    /* Display current mode at the top of the bitmap */
    const wchar_t *modeText =
        (g_mode == MODE_CLOCK) ? L"Clock Mode" :
        (g_mode == MODE_CALENDAR) ? L"Calendar Mode" :
        (g_mode == MODE_PICTURE) ? L"Picture Mode" :
        (g_mode == MODE_DEVICE_INFO) ? L"Device Info" :
        (g_mode == MODE_LOW_BATTERY) ? L"Low Battery" :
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
    int modeCenteredX = draw_x + (draw_width - modeTextSize.cx) / 2;
    TextOutW(hdc, modeCenteredX, draw_y - 20, modeText, wcslen(modeText));

    SelectObject(hdc, oldFont);
    DeleteObject(modeFont);

    /* Draw help text below the bitmap */
    const wchar_t helpText[] =
        L"Space - Toggle | R - Toggle Color | W - Week Start | Arrows - Date/Month";
    int helpTextY = draw_y + draw_height + 5;
    SetTextColor(hdc, RGB(80, 80, 80));

    HFONT helpFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                 CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                 DEFAULT_PITCH | FF_SWISS, L"Arial");
    SelectObject(hdc, helpFont);

    SIZE textSize;
    GetTextExtentPoint32W(hdc, helpText, wcslen(helpText), &textSize);
    int centeredX = draw_x + (draw_width - textSize.cx) / 2;
    TextOutW(hdc, centeredX, helpTextY, helpText, wcslen(helpText));

    SelectObject(hdc, oldFont);
    DeleteObject(helpFont);

    free(dib);
    EndPaint(window, &ps);
}

static void adjust_month(int delta)
{
    struct tm tm = {0};
    localtime_s(&tm, &g_display_time);
    tm.tm_mon += delta;
    g_display_time = mktime(&tm);
}

static LRESULT CALLBACK window_proc(HWND window,
                                    UINT message,
                                    WPARAM w_param,
                                    LPARAM l_param)
{
    switch (message) {
        case WM_CREATE:
            g_display_time = time(NULL);
            SetTimer(window, 1, 1000, NULL);
            return 0;

        case WM_PAINT:
            paint_window(window);
            return 0;

        case WM_TIMER:
            if (g_mode == MODE_CLOCK) {
                g_display_time = time(NULL);
                InvalidateRect(window, NULL, FALSE);
            }
            return 0;

        case WM_KEYDOWN:
            switch (w_param) {
                case VK_SPACE:
                    g_mode =
                        g_mode == MODE_CALENDAR
                            ? MODE_CLOCK
                            : MODE_CALENDAR;
                    break;

                case 'R':
                    g_color = g_color == 2 ? 1 : 2;
                    break;

                case 'W':
                    g_week_start =
                        g_week_start < 1 ? g_week_start + 1 : 0;
                    break;

                case VK_UP:
                    adjust_month(1);
                    break;

                case VK_DOWN:
                    adjust_month(-1);
                    break;

                case VK_RIGHT: {
                    struct tm tm;
                    localtime_s(&tm, &g_display_time);
                    tm.tm_mday++;
                    g_display_time = mktime(&tm);
                    break;
                }

                case VK_LEFT: {
                    struct tm tm;
                    localtime_s(&tm, &g_display_time);
                    tm.tm_mday--;
                    g_display_time = mktime(&tm);
                    break;
                }
            }

            InvalidateRect(window, NULL, TRUE);
            return 0;

        case WM_DESTROY:
            KillTimer(window, 1);
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcA(window, message, w_param, l_param);
}

int WINAPI WinMain(HINSTANCE instance,
                   HINSTANCE previous,
                   LPSTR command_line,
                   int show_command)
{
    (void)previous;
    (void)command_line;

    WNDCLASSA window_class = {0};
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorA(NULL, IDC_ARROW);
    window_class.hbrBackground =
        (HBRUSH)(COLOR_WINDOW + 1);
    window_class.lpszClassName = "InkTagEmulator";

    if (!RegisterClassA(&window_class))
        return 0;

    g_window = CreateWindowA(
        "InkTagEmulator",
        "InkTag Emulator",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        EMU_WINDOW_WIDTH,
        EMU_WINDOW_HEIGHT,
        NULL,
        NULL,
        instance,
        NULL);

    if (!g_window)
        return 0;

    ShowWindow(g_window, show_command);
    UpdateWindow(g_window);

    MSG message;
    while (GetMessageA(&message, NULL, 0, 0)) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }

    return (int)message.wParam;
}
