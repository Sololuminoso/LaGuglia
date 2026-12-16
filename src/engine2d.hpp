#ifndef ENGINE2D_HPP
#define ENGINE2D_HPP

#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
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
}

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

    bool isKeyDown(int vk) const;
    bool wasKeyPressed(int vk) const;
    int getMouseX() const { return mouseX; }
    int getMouseY() const { return mouseY; }
    bool wasMouseClicked() const { return mouseLeftClicked; }
    bool wasRightClicked() const { return mouseRightClicked; }
    bool pointInRect(int px, int py, int x, int y, int w, int h) const;
    bool mouseInRect(int x, int y, int w, int h) const;

    // Drawing API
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

#ifdef _WIN32
    HWND hwnd;
    HDC hdc;
    BITMAPINFO bmi;
    static LRESULT CALLBACK wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp);
    void updateMouseCoords(LPARAM lp);
#endif
};

#endif
