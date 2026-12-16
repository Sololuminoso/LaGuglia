#include "engine2d.hpp"
#include "sprites.hpp"
#include <cstdlib>
#include <cstring>

namespace {
    Engine2D* g_engineInstance = NULL;

    unsigned char decodeNextChar(const std::string& s, size_t& i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            ++i;
            return c;
        }
        if ((c == 0xC3) && (i + 1 < s.size())) {
            unsigned char c2 = static_cast<unsigned char>(s[i + 1]);
            i += 2;
            return static_cast<unsigned char>(c2 + 0x40);
        }
        if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) {
            i += 2;
            return '?';
        }
        if ((c & 0xF0) == 0xE0 && i + 2 < s.size()) {
            i += 3;
            return '?';
        }
        ++i;
        return '?';
    }

    unsigned int lerpColor(unsigned int c1, unsigned int c2, int num, int den) {
        if (den <= 0) return c1;
        int r1 = (c1 >> 16) & 0xFF, g1 = (c1 >> 8) & 0xFF, b1 = c1 & 0xFF;
        int r2 = (c2 >> 16) & 0xFF, g2 = (c2 >> 8) & 0xFF, b2 = c2 & 0xFF;
        int r = r1 + ((r2 - r1) * num) / den;
        int g = g1 + ((g2 - g1) * num) / den;
        int b = b1 + ((b2 - b1) * num) / den;
        return 0xFF000000u | (static_cast<unsigned int>(r) << 16) |
               (static_cast<unsigned int>(g) << 8) | static_cast<unsigned int>(b);
    }
}

Engine2D::Engine2D()
    : mouseX(0),
      mouseY(0),
      mouseLeftClicked(false),
      mouseRightClicked(false),
      running(false),
      shakeMag(0),
      elapsedTime(0.0f),
      clientW(VW * 2),
      clientH(VH * 2) {
    std::memset(framebuffer, 0, sizeof(framebuffer));
    std::memset(keysDown, 0, sizeof(keysDown));
    std::memset(keysJustPressed, 0, sizeof(keysJustPressed));
#ifdef _WIN32
    hwnd = NULL;
    hdc = NULL;
    std::memset(&bmi, 0, sizeof(bmi));
#endif
}

Engine2D::~Engine2D() {
    shutdown();
}

#ifdef _WIN32
LRESULT CALLBACK Engine2D::wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    Engine2D* eng = g_engineInstance;
    switch (msg) {
        case WM_CLOSE:
        case WM_DESTROY:
            if (eng) eng->running = false;
            PostQuitMessage(0);
            return 0;
        case WM_SIZE:
            if (eng) {
                eng->clientW = LOWORD(lp);
                eng->clientH = HIWORD(lp);
                if (eng->clientW < 1) eng->clientW = 1;
                if (eng->clientH < 1) eng->clientH = 1;
            }
            return 0;
        case WM_KEYDOWN:
            if (eng && wp < 256) {
                if (!(lp & 0x40000000)) {
                    eng->keysJustPressed[wp] = true;
                }
                eng->keysDown[wp] = true;
            }
            return 0;
        case WM_KEYUP:
            if (eng && wp < 256) {
                eng->keysDown[wp] = false;
            }
            return 0;
        case WM_MOUSEMOVE:
            if (eng) eng->updateMouseCoords(lp);
            return 0;
        case WM_LBUTTONDOWN:
            if (eng) {
                eng->updateMouseCoords(lp);
                eng->mouseLeftClicked = true;
            }
            return 0;
        case WM_RBUTTONDOWN:
            if (eng) {
                eng->updateMouseCoords(lp);
                eng->mouseRightClicked = true;
            }
            return 0;
    }
    return DefWindowProcA(h, msg, wp, lp);
}

void Engine2D::updateMouseCoords(LPARAM lp) {
    int sx = static_cast<short>(LOWORD(lp));
    int sy = static_cast<short>(HIWORD(lp));
    mouseX = (sx * VW) / (clientW > 0 ? clientW : 1);
    mouseY = (sy * VH) / (clientH > 0 ? clientH : 1);
    if (mouseX < 0) mouseX = 0;
    if (mouseX >= VW) mouseX = VW - 1;
    if (mouseY < 0) mouseY = 0;
    if (mouseY >= VH) mouseY = VH - 1;
}
#endif

bool Engine2D::init(const std::string& title) {
#ifdef _WIN32
    g_engineInstance = this;
    HINSTANCE hInst = GetModuleHandleA(NULL);

    WNDCLASSA wc;
    std::memset(&wc, 0, sizeof(wc));
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wc.lpszClassName = "LaGugliaEngine2DV2Class";
    RegisterClassA(&wc);

    RECT workArea = {0, 0, 1280, 800};
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &workArea, 0);
    int maxW = workArea.right - workArea.left - 40;
    int maxH = workArea.bottom - workArea.top - 60;

    clientW = VW * 2;
    clientH = VH * 2;
    if (clientW > maxW || clientH > maxH) {
        clientW = (VW * 3) / 2;
        clientH = (VH * 3) / 2;
    }

    RECT rc = {0, 0, clientW, clientH};
    DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
    AdjustWindowRect(&rc, style, FALSE);

    hwnd = CreateWindowExA(
        0,
        "LaGugliaEngine2DV2Class",
        title.c_str(),
        style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right - rc.left,
        rc.bottom - rc.top,
        NULL, NULL, hInst, NULL
    );
    if (!hwnd) return false;

    hdc = GetDC(hwnd);

    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = VW;
    bmi.bmiHeader.biHeight = -VH;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    running = true;
    return true;
#else
    (void)title;
    return false;
#endif
}

void Engine2D::shutdown() {
#ifdef _WIN32
    if (hwnd && hdc) {
        ReleaseDC(hwnd, hdc);
        hdc = NULL;
    }
    if (hwnd) {
        DestroyWindow(hwnd);
        hwnd = NULL;
    }
    g_engineInstance = NULL;
#endif
}

bool Engine2D::processEvents() {
    std::memset(keysJustPressed, 0, sizeof(keysJustPressed));
    mouseLeftClicked = false;
    mouseRightClicked = false;

#ifdef _WIN32
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            running = false;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
#endif
    return running;
}

void Engine2D::present() {
#ifdef _WIN32
    if (!hdc) return;
    int ox = 0;
    int oy = 0;
    if (shakeMag > 0) {
        ox = (std::rand() % (shakeMag * 2 + 1)) - shakeMag;
        oy = (std::rand() % (shakeMag * 2 + 1)) - shakeMag;
        --shakeMag;
    }
    SetStretchBltMode(hdc, COLORONCOLOR);
    StretchDIBits(
        hdc,
        ox, oy, clientW, clientH,
        0, 0, VW, VH,
        framebuffer, &bmi, DIB_RGB_COLORS, SRCCOPY
    );
#endif
}

void Engine2D::sleepFrame(int ms) {
#ifdef _WIN32
    Sleep(static_cast<DWORD>(ms));
#endif
    elapsedTime += static_cast<float>(ms) / 1000.0f;
}

bool Engine2D::isKeyDown(int vk) const {
    if (vk < 0 || vk >= 256) return false;
    return keysDown[vk];
}

bool Engine2D::wasKeyPressed(int vk) const {
    if (vk < 0 || vk >= 256) return false;
    return keysJustPressed[vk];
}

bool Engine2D::pointInRect(int px, int py, int x, int y, int w, int h) const {
    return px >= x && px < x + w && py >= y && py < y + h;
}

bool Engine2D::mouseInRect(int x, int y, int w, int h) const {
    return pointInRect(mouseX, mouseY, x, y, w, h);
}

void Engine2D::clear(unsigned int col) {
    for (int i = 0; i < VW * VH; ++i) {
        framebuffer[i] = col;
    }
}

void Engine2D::setPixel(int x, int y, unsigned int col) {
    if (x < 0 || x >= VW || y < 0 || y >= VH) return;
    framebuffer[y * VW + x] = col;
}

void Engine2D::fillRect(int x, int y, int w, int h, unsigned int col) {
    if (w <= 0 || h <= 0) return;
    int x0 = (x < 0) ? 0 : x;
    int y0 = (y < 0) ? 0 : y;
    int x1 = (x + w > VW) ? VW : (x + w);
    int y1 = (y + h > VH) ? VH : (y + h);
    for (int py = y0; py < y1; ++py) {
        unsigned int* row = &framebuffer[py * VW];
        for (int px = x0; px < x1; ++px) {
            row[px] = col;
        }
    }
}

void Engine2D::fillGradientV(int x, int y, int w, int h, unsigned int topCol, unsigned int botCol) {
    if (w <= 0 || h <= 0) return;
    int x0 = (x < 0) ? 0 : x;
    int y0 = (y < 0) ? 0 : y;
    int x1 = (x + w > VW) ? VW : (x + w);
    int y1 = (y + h > VH) ? VH : (y + h);
    for (int py = y0; py < y1; ++py) {
        unsigned int c = lerpColor(topCol, botCol, py - y, h);
        unsigned int* row = &framebuffer[py * VW];
        for (int px = x0; px < x1; ++px) {
            row[px] = c;
        }
    }
}

void Engine2D::drawRect(int x, int y, int w, int h, unsigned int col) {
    if (w <= 0 || h <= 0) return;
    fillRect(x, y, w, 1, col);
    fillRect(x, y + h - 1, w, 1, col);
    fillRect(x, y, 1, h, col);
    fillRect(x + w - 1, y, 1, h, col);
}

void Engine2D::drawLine(int x0, int y0, int x1, int y1, unsigned int col) {
    int dx = std::abs(x1 - x0);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = -std::abs(y1 - y0);
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    while (true) {
        setPixel(x0, y0, col);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void Engine2D::fillCircle(int cx, int cy, int r, unsigned int col) {
    for (int dy = -r; dy <= r; ++dy) {
        for (int dx = -r; dx <= r; ++dx) {
            if (dx * dx + dy * dy <= r * r) {
                setPixel(cx + dx, cy + dy, col);
            }
        }
    }
}

void Engine2D::drawCircle(int cx, int cy, int r, unsigned int col) {
    int x = r, y = 0, err = 1 - r;
    while (x >= y) {
        setPixel(cx + x, cy + y, col);
        setPixel(cx + y, cy + x, col);
        setPixel(cx - y, cy + x, col);
        setPixel(cx - x, cy + y, col);
        setPixel(cx - x, cy - y, col);
        setPixel(cx - y, cy - x, col);
        setPixel(cx + y, cy - x, col);
        setPixel(cx + x, cy - y, col);
        ++y;
        if (err < 0) err += 2 * y + 1;
        else { --x; err += 2 * (y - x) + 1; }
    }
}

void Engine2D::drawUndertaleBox(int x, int y, int w, int h,
                                unsigned int borderCol,
                                unsigned int fillCol) {
    fillRect(x, y, w, h, fillCol);
    drawRect(x, y, w, h, borderCol);
    if (w > 4 && h > 4) {
        drawRect(x + 1, y + 1, w - 2, h - 2, borderCol);
    }
}

void Engine2D::drawOrnatePanel(int x, int y, int w, int h,
                               unsigned int borderCol,
                               unsigned int fillCol) {
    fillRect(x, y, w, h, fillCol);
    drawRect(x, y, w, h, borderCol);
    if (w > 6 && h > 6) {
        drawRect(x + 2, y + 2, w - 4, h - 4, Pal::DARK_GRAY);
        // Angoli decorativi stile RPG
        fillRect(x, y, 4, 4, borderCol);
        fillRect(x + w - 4, y, 4, 4, borderCol);
        fillRect(x, y + h - 4, 4, 4, borderCol);
        fillRect(x + w - 4, y + h - 4, 4, 4, borderCol);
    }
}

void Engine2D::drawButton(int x, int y, int w, int h, const std::string& label,
                          bool hovered, bool enabled, unsigned int accent) {
    unsigned int border = enabled ? (hovered ? Pal::YELLOW : accent) : Pal::GRAY;
    unsigned int bg = (hovered && enabled) ? Pal::DARK_BLUE : Pal::PANEL_BG;
    drawUndertaleBox(x, y, w, h, border, bg);
    unsigned int textCol = enabled ? (hovered ? Pal::YELLOW : accent) : Pal::GRAY;
    int tw = textWidth(label, 1);
    int tx = x + (w - tw) / 2;
    int ty = y + (h - 7) / 2;
    drawText(tx, ty, label, textCol, 1);
}

void Engine2D::drawSprite(int x, int y, const char** rows, int w, int h,
                          int scale, bool flipX, unsigned int flashCol) {
    for (int sy = 0; sy < h; ++sy) {
        const char* line = rows[sy];
        for (int sx = 0; sx < w; ++sx) {
            char ch = line[flipX ? (w - 1 - sx) : sx];
            unsigned int col = Sprites::paletteColor(ch);
            if (col == Pal::TRANSPARENT_COL) continue;
            if (flashCol != 0) col = flashCol;
            if (scale == 1) {
                setPixel(x + sx, y + sy, col);
            } else {
                fillRect(x + sx * scale, y + sy * scale, scale, scale, col);
            }
        }
    }
}

int Engine2D::textWidth(const std::string& text, int scale) const {
    int count = 0;
    size_t i = 0;
    while (i < text.size()) {
        decodeNextChar(text, i);
        ++count;
    }
    if (count == 0) return 0;
    return (count * 6 - 1) * scale;
}

void Engine2D::drawText(int x, int y, const std::string& text,
                        unsigned int col, int scale) {
    int cx = x;
    size_t i = 0;
    while (i < text.size()) {
        unsigned char ch = decodeNextChar(text, i);
        if (ch == '\n') {
            cx = x;
            y += 9 * scale;
            continue;
        }
        const unsigned char* glyph = Sprites::getGlyph5x7(ch);
        for (int colIdx = 0; colIdx < 5; ++colIdx) {
            unsigned char bits = glyph[colIdx];
            for (int rowIdx = 0; rowIdx < 7; ++rowIdx) {
                if (bits & (1 << rowIdx)) {
                    if (scale == 1) {
                        setPixel(cx + colIdx, y + rowIdx, col);
                    } else {
                        fillRect(cx + colIdx * scale, y + rowIdx * scale, scale, scale, col);
                    }
                }
            }
        }
        cx += 6 * scale;
    }
}

void Engine2D::drawTextCentered(int cx, int y, const std::string& text,
                                unsigned int col, int scale) {
    int w = textWidth(text, scale);
    drawText(cx - w / 2, y, text, col, scale);
}
