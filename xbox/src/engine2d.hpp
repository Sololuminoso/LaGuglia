#ifndef ENGINE2D_XBOX_HPP
#define ENGINE2D_XBOX_HPP

#include <string>

#if defined(_WIN32) && !defined(XBOX_BACKEND_SDL2)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#ifndef VK_TAB
#define VK_TAB    0x09
#define VK_RETURN 0x0D
#define VK_ESCAPE 0x1B
#define VK_SPACE  0x20
#define VK_LEFT   0x25
#define VK_UP     0x26
#define VK_RIGHT  0x27
#define VK_DOWN   0x28
#define VK_F11    0x7A
#endif

namespace Pal {
    const unsigned int TRANSPARENT_COL = 0x00000000;
    const unsigned int BLACK       = 0xFF000000;
    const unsigned int DARK_BG     = 0xFF0D0C14;
    const unsigned int PANEL_BG    = 0xFF12111D;
    const unsigned int WHITE       = 0xFFFFFFFF;
    const unsigned int CREAM       = 0xFFFFF2D6;
    const unsigned int LIGHT_GRAY  = 0xFFCCCCDD;
    const unsigned int GRAY        = 0xFF77778C;
    const unsigned int DARK_GRAY   = 0xFF2B2B3D;
    const unsigned int STONE       = 0xFF4D4D64;
    const unsigned int STONE_DARK  = 0xFF2B2B3A;
    const unsigned int RED         = 0xFFFF384C;
    const unsigned int DARK_RED    = 0xFF7A1422;
    const unsigned int CRIMSON     = 0xFFCC1F3A;
    const unsigned int GREEN       = 0xFF4BE86D;
    const unsigned int DARK_GREEN  = 0xFF185E2B;
    const unsigned int CYAN        = 0xFF3DE3FF;
    const unsigned int TEAL        = 0xFF1A8FA3;
    const unsigned int BLUE        = 0xFF4280FF;
    const unsigned int DARK_BLUE   = 0xFF18254D;
    const unsigned int INDIGO      = 0xFF28204A;
    const unsigned int YELLOW      = 0xFFFFE140;
    const unsigned int ORANGE      = 0xFFFF8A2B;
    const unsigned int MAGENTA     = 0xFFEE5CFF;
    const unsigned int PURPLE      = 0xFF8C3AD9;
    const unsigned int DARK_PURPLE = 0xFF3B175E;
    const unsigned int BROWN       = 0xFF8C582B;
    const unsigned int DARK_BROWN  = 0xFF4D2D14;
    const unsigned int TAN         = 0xFFE3B688;
    const unsigned int SKIN_SHADOW = 0xFFC2895D;
    const unsigned int GOLD        = 0xFFFFCC22;
    const unsigned int SILVER      = 0xFFD0D8E8;

    // Colori ufficiali pulsanti Xbox
    const unsigned int XBOX_GREEN  = 0xFF107C10;
    const unsigned int XBOX_A_COL  = 0xFF28B846;
    const unsigned int XBOX_B_COL  = 0xFFE03232;
    const unsigned int XBOX_X_COL  = 0xFF2B7CE9;
    const unsigned int XBOX_Y_COL  = 0xFFF2C21A;
}

enum PadButton {
    PAD_A = 0,
    PAD_B,
    PAD_X,
    PAD_Y,
    PAD_LB,
    PAD_RB,
    PAD_VIEW,   // Tasto View / Back
    PAD_MENU,   // Tasto Menu / Start
    PAD_UP,
    PAD_DOWN,
    PAD_LEFT,
    PAD_RIGHT,
    PAD_COUNT
};

class Engine2D {
public:
    static const int VW = 640;
    static const int VH = 400;

    Engine2D();
    ~Engine2D();

    bool init(const std::string& title);
    void shutdown();

    bool processEvents();
    void present();
    void sleepFrame(int ms = 16);

    // Tastiera & Mouse
    bool isKeyDown(int vk) const;
    bool wasKeyPressed(int vk) const;
    int getMouseX() const { return mouseX; }
    int getMouseY() const { return mouseY; }
    bool wasMouseClicked() const { return mouseLeftClicked; }
    bool wasRightClicked() const { return mouseRightClicked; }
    bool pointInRect(int px, int py, int x, int y, int w, int h) const;
    bool mouseInRect(int x, int y, int w, int h) const;

    // Xbox Controller / Gamepad API
    bool isPadConnected() const { return padConnected; }
    bool isPadMode() const { return padMode; }
    bool isPadDown(PadButton b) const;
    bool wasPadPressed(PadButton b) const;
    void setRumble(float leftMotor, float rightMotor, float durationSec);
    void toggleFullscreen();
    void requestQuit() { running = false; }

    // Helper combinati (Controller Xbox + Tastiera fallback per test comodo)
    bool navLeft() const;
    bool navRight() const;
    bool navUp() const;
    bool navDown() const;
    bool navConfirm() const;  // (A) o INVIO / SPAZIO
    bool navCancel() const;   // (B) o ESC / 0
    bool navInspect() const;  // (X) o I
    bool navSecondary() const;// (Y)

    // Disegna badge grafico pulsante Xbox (A/B/X/Y colorato o bumper LB/RB/MENU/VIEW) + etichetta
    int drawPadBadge(int x, int y, PadButton b, const std::string& actionText = "",
                     unsigned int textCol = Pal::CREAM);

    // Drawing API (100% compatibile con sprites.cpp originale)
    void clear(unsigned int col = Pal::BLACK);
    void setPixel(int x, int y, unsigned int col);
    void fillRect(int x, int y, int w, int h, unsigned int col);
    void fillGradientV(int x, int y, int w, int h, unsigned int topCol, unsigned int botCol);
    void drawRect(int x, int y, int w, int h, unsigned int col);
    void drawLine(int x0, int y0, int x1, int y1, unsigned int col);
    void fillCircle(int cx, int cy, int r, unsigned int col);
    void drawCircle(int cx, int cy, int r, unsigned int col);

    void drawUndertaleBox(int x, int y, int w, int h,
                          unsigned int borderCol = Pal::WHITE,
                          unsigned int fillCol = Pal::BLACK);
    void drawOrnatePanel(int x, int y, int w, int h,
                         unsigned int borderCol = Pal::GOLD,
                         unsigned int fillCol = Pal::PANEL_BG);
    void drawButton(int x, int y, int w, int h, const std::string& label,
                    bool hovered, bool enabled = true, unsigned int accent = Pal::WHITE);
    void drawSprite(int x, int y, const char** rows, int w, int h,
                    int scale = 1, bool flipX = false, unsigned int flashCol = 0);
    void drawText(int x, int y, const std::string& text,
                  unsigned int col = Pal::WHITE, int scale = 1);
    void drawTextCentered(int cx, int y, const std::string& text,
                          unsigned int col = Pal::WHITE, int scale = 1);
    int textWidth(const std::string& text, int scale = 1) const;

    void setShake(int pixels) { shakeMag = pixels; }
    float getTime() const { return elapsedTime; }

private:
    unsigned int framebuffer[VW * VH];
    bool keysDown[256];
    bool keysJustPressed[256];
    int mouseX;
    int mouseY;
    bool mouseLeftClicked;
    bool mouseRightClicked;
    bool running;
    int shakeMag;
    float elapsedTime;
    int clientW;
    int clientH;

    // Stato Controller Xbox
    bool padConnected;
    bool padMode;
    bool padDown[PAD_COUNT];
    bool padJustPressed[PAD_COUNT];
    float padHoldTimer[PAD_COUNT];
    float rumbleLeft;
    float rumbleRight;
    float rumbleTimer;
    int padScanCooldown;

    void applyPadRawState(const bool rawState[PAD_COUNT], float dt);
    void updateRumbleTimer(float dt);

#if defined(_WIN32) && !defined(XBOX_BACKEND_UWP) && !defined(XBOX_BACKEND_SDL2)
    HWND hwnd;
    HDC hdc;
    BITMAPINFO bmi;
    bool isFullscreen;
    RECT windowedRect;
    DWORD windowedStyle;
    int viewX;
    int viewY;
    int viewW;
    int viewH;
    static LRESULT CALLBACK wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp);
    void updateMouseCoords(LPARAM lp);
    void recalcViewport();
#endif
};

#endif
