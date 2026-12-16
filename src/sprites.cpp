#include "sprites.hpp"
#include "engine2d.hpp"
#include <cmath>

namespace Sprites {

unsigned int paletteColor(char ch) {
    switch (ch) {
        case '.':
        case ' ': return Pal::TRANSPARENT_COL;
        case 'K': return Pal::BLACK;
        case 'k': return 0xFF1F1929; // outline caldo scuro
        case 'W': return Pal::WHITE;
        case 'H': return 0xFFFFF8E8; // highlight caldo
        case 'L': return Pal::LIGHT_GRAY;
        case 'G': return Pal::GRAY;
        case 'D': return Pal::DARK_GRAY;
        case 'S': return Pal::STONE;
        case 's': return Pal::STONE_DARK;
        case 'R': return Pal::RED;
        case 'r': return Pal::DARK_RED;
        case 'm': return 0xFF9C294A; // cremisi morbido
        case 'V': return Pal::GREEN;
        case 'v': return Pal::DARK_GREEN;
        case 'e': return 0xFF55FF99; // smeraldo
        case 'C': return Pal::CYAN;
        case 'c': return 0xFF99F2FF; // ghiaccio
        case 'B': return Pal::BLUE;
        case 'b': return Pal::DARK_BLUE;
        case 'I': return Pal::INDIGO;
        case 'Y': return Pal::YELLOW;
        case 'y': return 0xFFFFEB8A; // ambra chiara
        case 'O': return Pal::ORANGE;
        case 'M': return Pal::MAGENTA;
        case 'P': return Pal::PURPLE;
        case 'p': return Pal::DARK_PURPLE;
        case 'N': return Pal::BROWN;
        case 'n': return Pal::DARK_BROWN;
        case 't': return 0xFFF7CFA0; // pelle luce
        case 'T': return Pal::TAN;   // pelle media
        case 'd': return Pal::SKIN_SHADOW; // pelle ombra
        case 'g': return Pal::GOLD;
        default:  return Pal::TRANSPARENT_COL;
    }
}

const unsigned char* getGlyph5x7(unsigned char ch) {
    static const unsigned char BLANK[5] = {0x00, 0x00, 0x00, 0x00, 0x00};
    static const unsigned char FONT95[95][5] = {
        {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00}, {0x00,0x07,0x00,0x07,0x00},
        {0x14,0x7F,0x14,0x7F,0x14}, {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62},
        {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00}, {0x00,0x1C,0x22,0x41,0x00},
        {0x00,0x41,0x22,0x1C,0x00}, {0x14,0x08,0x3E,0x08,0x14}, {0x08,0x08,0x3E,0x08,0x08},
        {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, {0x00,0x60,0x60,0x00,0x00},
        {0x20,0x10,0x08,0x04,0x02}, {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
        {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31}, {0x18,0x14,0x12,0x7F,0x10},
        {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
        {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, {0x00,0x36,0x36,0x00,0x00},
        {0x00,0x56,0x36,0x00,0x00}, {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14},
        {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06}, {0x32,0x49,0x79,0x41,0x3E},
        {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22},
        {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01},
        {0x3E,0x41,0x49,0x49,0x7A}, {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00},
        {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40},
        {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E},
        {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46},
        {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F},
        {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F}, {0x63,0x14,0x08,0x14,0x63},
        {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}, {0x00,0x7F,0x41,0x41,0x00},
        {0x02,0x04,0x08,0x10,0x20}, {0x00,0x41,0x41,0x7F,0x00}, {0x04,0x02,0x01,0x02,0x04},
        {0x40,0x40,0x40,0x40,0x40}, {0x00,0x01,0x02,0x04,0x00}, {0x20,0x54,0x54,0x54,0x78},
        {0x7F,0x48,0x44,0x44,0x38}, {0x38,0x44,0x44,0x44,0x20}, {0x38,0x44,0x44,0x48,0x7F},
        {0x38,0x54,0x54,0x54,0x18}, {0x08,0x7E,0x09,0x01,0x02}, {0x0C,0x52,0x52,0x52,0x3E},
        {0x7F,0x08,0x04,0x04,0x78}, {0x00,0x44,0x7D,0x40,0x00}, {0x20,0x40,0x44,0x3D,0x00},
        {0x7F,0x10,0x28,0x44,0x00}, {0x00,0x41,0x7F,0x40,0x00}, {0x7C,0x04,0x18,0x04,0x78},
        {0x7C,0x08,0x04,0x04,0x78}, {0x38,0x44,0x44,0x44,0x38}, {0x7C,0x14,0x14,0x14,0x08},
        {0x08,0x14,0x14,0x18,0x7C}, {0x7C,0x08,0x04,0x04,0x08}, {0x48,0x54,0x54,0x54,0x20},
        {0x04,0x3F,0x44,0x40,0x20}, {0x3C,0x40,0x40,0x20,0x7C}, {0x1C,0x20,0x40,0x20,0x1C},
        {0x3C,0x40,0x30,0x40,0x3C}, {0x44,0x28,0x10,0x28,0x44}, {0x0C,0x50,0x50,0x50,0x3C},
        {0x44,0x64,0x54,0x4C,0x44}, {0x00,0x08,0x36,0x41,0x00}, {0x00,0x00,0x7F,0x00,0x00},
        {0x00,0x41,0x36,0x08,0x00}, {0x10,0x08,0x08,0x10,0x08}
    };
    static const unsigned char A_GRAVE[5] = {0x20,0x55,0x56,0x54,0x78};
    static const unsigned char E_GRAVE[5] = {0x38,0x55,0x56,0x54,0x18};
    static const unsigned char E_ACUTE[5] = {0x38,0x54,0x56,0x55,0x18};
    static const unsigned char I_GRAVE[5] = {0x00,0x45,0x7E,0x40,0x00};
    static const unsigned char O_GRAVE[5] = {0x38,0x45,0x46,0x44,0x38};
    static const unsigned char U_GRAVE[5] = {0x3C,0x41,0x42,0x20,0x7C};
    static const unsigned char CAP_E_GR[5]= {0x7C,0x51,0x52,0x50,0x40};

    if (ch >= 32 && ch <= 126) return FONT95[ch - 32];
    if (ch == 0xE0) return A_GRAVE;
    if (ch == 0xE8) return E_GRAVE;
    if (ch == 0xE9) return E_ACUTE;
    if (ch == 0xEC) return I_GRAVE;
    if (ch == 0xF2) return O_GRAVE;
    if (ch == 0xF9) return U_GRAVE;
    if (ch == 0xC8 || ch == 0xC9) return CAP_E_GR;
    if (ch == 0xC0) return FONT95['A' - 32];
    if (ch == 0xCC) return FONT95['I' - 32];
    if (ch == 0xD2) return FONT95['O' - 32];
    if (ch == 0xD9) return FONT95['U' - 32];
    return BLANK;
}

// ============================================================
// SFONDI MULTIPLI PROCEDURALI IN PIXEL ART (640x400)
// ============================================================

void drawBackground(Engine2D& eng, BgStyle style) {
    float t = eng.getTime();
    if (style == BG_TITLE) {
        eng.fillGradientV(0, 0, 640, 400, 0xFF140928, 0xFF281022);
        // Stelle
        for (int i = 0; i < 45; ++i) {
            int sx = (i * 97 + 31) % 640;
            int sy = (i * 53 + 17) % 240;
            unsigned int col = ((static_cast<int>(t * 2.0f) + i) % 5 == 0) ? Pal::YELLOW : Pal::LIGHT_GRAY;
            eng.setPixel(sx, sy, col);
        }
        // Sole Eclissato gigante dietro la Guglia
        eng.fillCircle(320, 118, 58, Pal::ORANGE);
        eng.fillCircle(320, 118, 53, Pal::GOLD);
        eng.fillCircle(320, 118, 46, 0xFF11071A);
        // Sagoma della Guglia centrale
        eng.fillRect(284, 105, 72, 295, 0xFF0A0812);
        eng.fillRect(298, 70, 44, 40, 0xFF0A0812);
        eng.fillRect(314, 38, 12, 36, 0xFF0A0812);
        // Finestre illuminate sulla Guglia
        for (int wy = 120; wy < 320; wy += 32) {
            eng.fillRect(306, wy, 6, 10, Pal::ORANGE);
            eng.fillRect(328, wy, 6, 10, Pal::CYAN);
        }
        // Braci che salgono
        for (int i = 0; i < 20; ++i) {
            int ex = (i * 73 + 20) % 640;
            int ey = 400 - ((static_cast<int>(t * 25.0f) + i * 37) % 380);
            eng.fillRect(ex, ey, 2, 2, (i % 2 == 0) ? Pal::ORANGE : Pal::YELLOW);
        }
    } else if (style == BG_ACT1) {
        // Catacombe di Cenere: archi in pietra e torce d'ambra
        eng.fillGradientV(0, 0, 640, 400, 0xFF19151C, 0xFF0E0B10);
        for (int x = 0; x < 640; x += 80) {
            eng.fillRect(x, 28, 16, 372, 0xFF28222C);
            eng.fillRect(x + 2, 28, 4, 372, 0xFF38303E);
            eng.fillRect(x + 16, 34, 64, 10, 0xFF221D26);
        }
        // Torce tremolanti
        int flick = static_cast<int>(t * 8.0f) % 3;
        for (int tx = 44; tx < 640; tx += 160) {
            eng.fillRect(tx, 92, 4, 16, Pal::BROWN);
            eng.fillCircle(tx + 2, 86, 6 + flick, 0x33FF8822);
            eng.fillCircle(tx + 2, 86, 4, Pal::ORANGE);
            eng.fillRect(tx + 1, 82 - flick, 2, 4, Pal::YELLOW);
        }
        // Pavimento cenere
        eng.fillRect(0, 224, 640, 176, 0xFF17131A);
        eng.fillRect(0, 224, 640, 3, Pal::STONE);
    } else if (style == BG_ACT2) {
        // Citta' Sospesa di Vetro: cielo notturno, stelle e pilastri di cristallo
        eng.fillGradientV(0, 0, 640, 400, 0xFF0E1D3D, 0xFF14122B);
        for (int i = 0; i < 40; ++i) {
            int sx = (i * 89 + 13) % 640;
            int sy = (i * 41 + 29) % 210;
            eng.setPixel(sx, sy, (i % 3 == 0) ? Pal::CYAN : Pal::WHITE);
        }
        // Archi gotici di vetro azzurro
        for (int x = 30; x < 640; x += 120) {
            eng.fillRect(x, 30, 14, 196, 0xFF1D3A5C);
            eng.drawRect(x + 2, 40, 10, 140, Pal::TEAL);
            eng.fillCircle(x + 7, 52, 4, Pal::CYAN);
        }
        // Ponti sospesi e pavimento cristallino
        eng.fillRect(0, 224, 640, 176, 0xFF12182C);
        eng.fillRect(0, 224, 640, 3, Pal::CYAN);
    } else if (style == BG_ACT3) {
        // Cuore dell'Eclissi: cielo cremisi-viola, grande eclissi e obelischi d'ossidiana
        eng.fillGradientV(0, 0, 640, 400, 0xFF2B0B24, 0xFF120714);
        eng.fillCircle(320, 96, 44, Pal::CRIMSON);
        eng.fillCircle(320, 96, 40, Pal::GOLD);
        eng.fillCircle(320, 96, 35, 0xFF100614);
        // Obelischi neri
        for (int x = 40; x < 640; x += 140) {
            eng.fillRect(x, 56, 18, 170, 0xFF17111F);
            eng.drawLine(x + 9, 36, x, 56, Pal::MAGENTA);
            eng.drawLine(x + 9, 36, x + 18, 56, Pal::MAGENTA);
            eng.fillRect(x + 7, 74, 4, 80, Pal::DARK_PURPLE);
        }
        eng.fillRect(0, 224, 640, 176, 0xFF160B1A);
        eng.fillRect(0, 224, 640, 3, Pal::MAGENTA);
    } else if (style == BG_CAMP) {
        eng.fillGradientV(0, 0, 640, 400, 0xFF1D1412, 0xFF0E0909);
        int flick = static_cast<int>(t * 10.0f) % 3;
        eng.fillCircle(320, 250, 90 + flick * 4, 0xFF2B140C);
        eng.fillRect(0, 270, 640, 130, 0xFF140D0B);
        // Fiamma al centro
        eng.fillRect(298, 266, 44, 10, Pal::BROWN);
        eng.fillCircle(320, 252, 16 + flick, Pal::ORANGE);
        eng.fillCircle(320, 254, 10, Pal::YELLOW);
        eng.fillCircle(320, 256, 5, Pal::WHITE);
    } else if (style == BG_SHOP) {
        eng.fillGradientV(0, 0, 640, 400, 0xFF261826, 0xFF120C14);
        // Tendone del mercante a strisce
        for (int x = 0; x < 640; x += 32) {
            eng.fillRect(x, 26, 16, 20, Pal::CRIMSON);
            eng.fillRect(x + 16, 26, 16, 20, Pal::CREAM);
        }
        eng.fillRect(0, 46, 640, 3, Pal::GOLD);
    } else {
        // BG_TREASURE
        eng.fillGradientV(0, 0, 640, 400, 0xFF282012, 0xFF120F09);
        for (int i = 0; i < 25; ++i) {
            int sx = (i * 83 + 21) % 640;
            int sy = 40 + (i * 47 + 19) % 240;
            if ((static_cast<int>(t * 4.0f) + i) % 4 == 0) {
                eng.fillRect(sx - 1, sy, 3, 1, Pal::GOLD);
                eng.fillRect(sx, sy - 1, 1, 3, Pal::GOLD);
            }
        }
    }
}

// ============================================================
// RITRATTI STARDEW-VALLEY STYLE 32x32 (Ombreggiature ricche!)
// ============================================================

static const char* PORT_FABBRO[32] = {
    "................................",
    "..........kkkkkkkkkkkk..........",
    "........kkNNNNNNNNNNNNkk........",
    ".......kNNNOOOOOONNNNNNNk.......",
    "......kNNOOyyyyOOONNNNNNNk......",
    ".....kNNNOOOOOOOOONNNnnnnNk.....",
    ".....kNNkGGGGGGGGGGkNnnnnnk.....",
    "....kNNkGCCCCCCCCCCGkNnnnnnk....",
    "....kNNkGccWWWWccWWGkNnnnnnk....",
    ".....kNkGGGGGGGGGGGGkNnnnk......",
    ".....kNttttttttttttttNnnk.......",
    ".....kTtTTTTTTTTTTTTTNnk........",
    ".....kTTTkkTTTTTTkkTTTdk........",
    ".....kTTkWKkTTTTkWKkTTdk........",
    ".....kTTTkkTTTTTTkkTTTdk........",
    "......kTTTTTTTddTTTTTdk.........",
    "......kTTddTTTTTTTddTdk.........",
    "......kTTNNNNdddddNNTdk.........",
    ".......kTNNNNNNNNNNNTk..........",
    "........kNNNNNNNNNNNk...........",
    "........kkNNNNNNNNNkk...........",
    "......kkRmmRRRRRRRRmmkk.........",
    ".....kRRRRmmRRRRRRmmRRRk........",
    "....kRRRnnnnnnnnnnnnnRRRk.......",
    "....kRRkNNNNNNNNNNNNNkRRk.......",
    "...kRRkNNNNgNNNNNNgNNNkRRk......",
    "...kRRkNNNNNNNNNNNNNNNkRRk......",
    "...kRRkNNNNNNgOOgNNNNNkRRk......",
    "...kRRkNNNNNNNNNNNNNNNkRRk......",
    "....kk.kkkkkkkkkkkkkkk.kk.......",
    "................................",
    "................................"
};

static const char* PORT_TESSITRICE[32] = {
    "................................",
    "..........kkkkkkkkkkkk..........",
    "........kkLLLLLLLLLLLLkk........",
    ".......kLLWWWWWWWWLLLLLLk.......",
    "......kLLWWPPPPPWWWLLLLLLk......",
    ".....kLLWWPPPPPPPWWWLLLLLLk.....",
    ".....kLLWPPttttttPPWLLLLLLk.....",
    "....kLLWPttttttttttPWLLLLLLk....",
    "....kLLWPttTTTTTTttPWLLLLLLk....",
    "....kLLWktTTTTTTTTtkWLLLLLLk....",
    "....kLLWkTkkTTTTkkTkWLLLLLLk....",
    "....kLLWkCWCkTTkCWCkWLLLLLLk....",
    "....kLLWkTCCkTTkCCTkWLLLLLLk....",
    "....kLLWkTTTTddTTTTkWLLLLLLk....",
    ".....kLWkTTTmTTmTTTkWLPPPLk.....",
    ".....kLWkkTTTTTTTTkkWLPPLk......",
    "......kLLkTTTddTTTkLLLPk........",
    "......kLPkTTTTTTTTkLPPk.........",
    ".......kk.kTTddTTk.kkk..........",
    "........kkIIIIIIIIkk............",
    "......kkIIgIIIIIIgIIkk..........",
    ".....kIIIIIIgCCgIIIIIIk.........",
    "....kIIIIIIIgCCgIIIIIIIk........",
    "....kIIIBBBBBBBBBBBBIIIk........",
    "....kIIIBBCCCCCCCCBBIIIk........",
    "...kIIIIBBCCCCCCCCBBIIIIk.......",
    "...kIIIIBBBBBBBBBBBBIIIIk.......",
    "...kIIIIIIPPPPPPPPIIIIIIk.......",
    "....kIIIIIIIIIIIIIIIIIIk........",
    ".....kkkkkkkkkkkkkkkkkk.........",
    "................................",
    "................................"
};

static const char* PORT_LUNARE[32] = {
    "................................",
    ".........kkkkkkkkkkkkkk.........",
    ".......kkWWWWWWWWWWWWWWkk.......",
    "......kWWLLLLLLLLLLLLLLWWk......",
    ".....kWWLLGGGGGGGGGGLLLLWWk.....",
    "....kWWLLGttttttttttGLLLLWWk....",
    "....kWWLGttttttttttttGLLLWWk....",
    "....kWWLGtTTTTTTTTTTtGLLLWWk....",
    "....kWLLkTTTTTTTTTTTTkLLLWWk....",
    "....kWLLkTkkTTTTTTkkTkLLLWWk....",
    "....kWLLkTRRkTTTTkRRWkLLLWWk....",
    "....kWLLkTkkTTTTTTkkTkLLLWWk....",
    "....kWLLkTTTTTddTTTTTkLLLWWk....",
    ".....kWLkTTTmmTTTmmTTkLLWWk.....",
    ".....kWLkTTTTTmmTTTTTkLLWk......",
    "......kWkTTTTTddTTTTTkWWk.......",
    ".......kkTTTTTddTTTTTkk.........",
    "........kkppppppppppkk..........",
    "......kkppmmmmmmmmmmppkk........",
    ".....kppmmmmmmmmmmmmmmppk.......",
    "....kppmmppCCCCCCCCppmmppk......",
    "....kppmmppCCWWWWCCppmmppk......",
    "...kpppmmppCCCCCCCCppmmpppk.....",
    "...kpppmmppppppppppppmmpPPk.....",
    "...kpppmmppppggggppppmmpppk.....",
    "...kpppmmppppppppppppmmpppk.....",
    "....kppmmmmmmmmmmmmmmmmppk......",
    ".....kkkkkkkkkkkkkkkkkkkk.......",
    "................................",
    "................................",
    "................................",
    "................................"
};

static const char* PORT_VESPERA[32] = {
    "................................",
    "........kkkkkkkkkkkkkkkk........",
    "......kkmmmmmmmmmmmmmmmmkk......",
    ".....kmmRRRRRRRRRRRRRRRRmmk.....",
    "....kmmRRggggggggggggggRRmmk....",
    "....kmRRgttttttttttttttgRRmk....",
    "....kmRgtTTTTTTTTTTTTTTtgRmk....",
    "....kmRtTTTTTTTTTTTTTTTTtRmk....",
    "....kmRtggggggggggggggggtRmk....",
    "....kmRtggWWWWgKKgWWWWggtRmk....",
    "....kmRtggggggggggggggggtRmk....",
    "....kmRtTTTTTTTddTTTTTTTtRmk....",
    "....kmRtTTTTTTTTTTTTTTTTtRmk....",
    ".....kmtTTTTmmTTTTmmTTTTtmk.....",
    ".....kmtTTTTTTmmmmTTTTTTtmk.....",
    "......ktTTTTTTTddTTTTTTTtk......",
    ".......kkTTTTTTddTTTTTTkk.......",
    ".......kgkkTTTTTTTTTTkkgk.......",
    "......kggkppppppppppppkggk......",
    ".....kmmkppppggggggppppkmmk.....",
    "....kmmmkppppgYYYYgppppkmmmk....",
    "....kmmmkppppggggggppppkmmmk....",
    "...kmmmmkppppppppppppppkmmmmk...",
    "...kmmmmkppppmmmmmmppppkmmmmk...",
    "...kmmmmkppppmmmmmmppppkmmmmk...",
    "....kmmmkppppppppppppppkmmmk....",
    ".....kkk.kkkkkkkkkkkkkk.kkk.....",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................"
};

static const char* PORT_TORIN[32] = {
    "................................",
    ".........kkkkkkkkkkkkkk.........",
    ".......kkLLLLLLLLLLLLLLkk.......",
    "......kLLGGGGGGGGGGGGGGLLk......",
    ".....kLLGttttttttttttttGLLk.....",
    ".....kLGttttttttttttttttGLk.....",
    "....kLLGtTTTTTTTTTTTTTTtGLLk....",
    "....kLLGtTTkkTTTTTTkkTTtGLLk....",
    "....kLLGtTkWYkTTTTkWKkTtGLLk....",
    "....kLLGtTTkkTTTTTTkkTTtGLLk....",
    "....kLLGtTTTTTTddTTTTTTtGLLk....",
    ".....kLGtWWWWWWWWWWWWWWtGLk.....",
    ".....kLGWWWWWWWWWWWWWWWWGLk.....",
    ".....kLWWWWWWWWWWWWWWWWWWLk.....",
    "......kWWWWLLLLLLLLLLWWWWk......",
    "......kWWWLLLLLLLLLLLLWWWk......",
    ".......kWWLLLLGGGGLLLLWWk.......",
    ".......kkWWLLGGGGGGLLWWkk.......",
    ".....kkNNkkWWGGGGGGWWkkNNkk.....",
    "....kNNNNNNkkWWWWWWkkNNNNNNk....",
    "...kNNNNNNNNNkkkkkkNNNNNNNNNk...",
    "...kNNNNggNNNNNNNNNNNNggNNNNk...",
    "...kNNNNOONNNNNNNNNNNNOONNNNk...",
    "...kNNNNNNNNNNNNNNNNNNNNNNNNk...",
    "....kNNNNNNNNNNNNNNNNNNNNNNk....",
    ".....kkkkkkkkkkkkkkkkkkkkkk.....",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................"
};

static const char* PORT_KAEL[32] = {
    "................................",
    ".........kkkkkkkkkkkkkk.........",
    ".......kkIIIIIIIIIIIIIIkk.......",
    "......kIIBBBBBBBBBBBBBBIIk......",
    ".....kIIBBttttttttttttBBIIk.....",
    "....kIIBBttttttttttttttBBIIk....",
    "....kIIBbtTTTTTTTTTTTTTbBIIk....",
    "....kIIBbtTggggTTggggTTbBIIk....",
    "....kIIBbtTgWKgTTgKWgTTbBIIk....",
    "....kIIBbtTggggTTggggTTbBIIk....",
    "....kIIBbtTTTTTddTTTTTTbBIIk....",
    "....kIIBbtTTmmTTTTmmTTTbBIIk....",
    ".....kIBbtTTTTmmmmTTTTTbBIk.....",
    ".....kIBbttTTTTddTTTTTtbBIk.....",
    "......kIBbttTTTTTTTTTttbBIk.....",
    ".......kIBbkkkkkkkkkkbBIIk......",
    ".......kIIbBBBBBBBBBBbIIIk......",
    "......kIIIBBWWWWWWWWBBIIIIk.....",
    ".....kIIIIBBWCCCCCCWBBIIIIIk....",
    "....kIIIIIBBWWWWWWWWBBIIIIIIk...",
    "....kIIIIIBBBBBBBBBBBBIIIIIIk...",
    "...kIIIIIIBBggggggggBBIIIIIIIk..",
    "...kIIIIIIBBBBBBBBBBBBIIIIIIIk..",
    "....kIIIIIIIIIIIIIIIIIIIIIIIk...",
    ".....kkkkkkkkkkkkkkkkkkkkkkk....",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................"
};

void drawHeroPortrait(Engine2D& eng, HeroClass hc, int x, int y, int scale) {
    int size = 32 * scale;
    unsigned int border = (hc == HC_FABBRO) ? Pal::ORANGE : ((hc == HC_TESSITRICE) ? Pal::CYAN : Pal::MAGENTA);
    eng.drawOrnatePanel(x - 4, y - 4, size + 8, size + 8, border, Pal::INDIGO);
    const char** p = PORT_FABBRO;
    if (hc == HC_TESSITRICE) p = PORT_TESSITRICE;
    else if (hc == HC_LUNARE) p = PORT_LUNARE;
    eng.drawSprite(x, y, p, 32, 32, scale);
}

void drawNpcPortrait(Engine2D& eng, NpcId npc, int x, int y, int scale) {
    int size = 32 * scale;
    unsigned int border = Pal::GOLD;
    const char** p = PORT_VESPERA;
    if (npc == NPC_TORIN) { border = Pal::ORANGE; p = PORT_TORIN; }
    else if (npc == NPC_KAEL) { border = Pal::CYAN; p = PORT_KAEL; }
    eng.drawOrnatePanel(x - 4, y - 4, size + 8, size + 8, border, Pal::DARK_BLUE);
    eng.drawSprite(x, y, p, 32, 32, scale);
}

// ============================================================
// SPRITE COMBATTIMENTO EROI 24x24
// ============================================================

static const char* HERO_FABBRO_SPR[24] = {
    "........................",
    "........kkkkkkkk........",
    ".......kNNNNNNNNk.......",
    "......kNNOOOOOONNk......",
    "......kNGGCCCCGGNk......",
    "......kTTTTTTTTTTk......",
    "......kTTkWKKWkTTk......",
    "......kTTNNNNNNTTk......",
    ".....kkRRRRRRRRRRkk.....",
    "....kRRRRnnnnnnRRRRk....",
    "...kRRkNNNNNNNNNNkRRk...",
    "...kRRkNNNNggNNNNkRRk...",
    "..kLLLkNNNNNNNNNNk..k...",
    "..kLgLkNNNNNNNNNNk.gSk..",
    "..kLLLkNNNNNNNNNNk.gSk..",
    "...kkk.kNNNNNNNNk.gSSk..",
    ".......kNNNNNNNNk..kkk..",
    ".......kDDD..DDDk.......",
    ".......kDDD..DDDk.......",
    "......kKKKK..KKKKk......",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* HERO_TESSITRICE_SPR[24] = {
    "........................",
    "........kkkkkkkk........",
    ".......kLLLLLLLLk.......",
    "......kLLPPPPPPWLk......",
    "......kLPttttttPLk......",
    "......kLTkCKKCkTLk......",
    "......kLTTTTTTTTLk......",
    "......kkIIIIIIIIkk......",
    ".....kIIIIgCCgIIIIk.....",
    "....kIIIIBgCCgBIIIIk....",
    "...kIIIBBBBBBBBBBIIIk...",
    "..kCCkIBBBBBBBBBBIk.k...",
    "..kCgkIBBBBBBBBBBIk.C...",
    "..kCCkIBBBBBBBBBBIkCC...",
    "...kk.kIIPPPPPPIIk..C...",
    "......kIIIIIIIIIIk......",
    "......kIIIIIIIIIIk......",
    "......kbbb....bbbk......",
    ".....kKKKK....KKKKk.....",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* HERO_LUNARE_SPR[24] = {
    "........................",
    "........kkkkkkkk........",
    ".......kWWWWWWWWk.......",
    "......kWWLLLLLLWWk......",
    "......kWLttttttLWk......",
    "......kWTkRKKRkTWk......",
    "......kWTTTTTTTTWk......",
    ".....kkppppppppppkk.....",
    "....kppmmmmmmmmmmppk....",
    "...kpmmpppCCCCpppmmpk...",
    "...kpmmpppCWWCpppmmpk...",
    "..kpmmmpppCCCCpppmmmk...",
    "..kW.mmppppppppppmm.k...",
    "..W..mmppppggggppmm..W..",
    ".W...mmppppppppppmm..L..",
    ".L....kmmmmmmmmmmk...g..",
    "......kpppp..ppppk...K..",
    "......kpppp..ppppk......",
    ".....kKKKKK..KKKKKk.....",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

void drawHeroCombat(Engine2D& eng, HeroClass hc, int x, int y, int scale, unsigned int flashCol) {
    const char** s = HERO_FABBRO_SPR;
    if (hc == HC_TESSITRICE) s = HERO_TESSITRICE_SPR;
    else if (hc == HC_LUNARE) s = HERO_LUNARE_SPR;
    eng.drawSprite(x, y, s, 24, 24, scale, false, flashCol);
}

// ============================================================
// 14 SPRITE NEMICI DISTINTI 24x24
// ============================================================

static const char* EN_MELMA[24] = {
    "........................",
    "........kkkkkkkk........",
    "......kkvvvvvvvvkk......",
    ".....kvVVVVVVVVVVvk.....",
    "....kvVVVWWWWVVVVVvk....",
    "...kvVVVVWWWWVVVVVVvk...",
    "...kvVVVVVVVVVVVVVVvk...",
    "..kvVVVKKKKVVVVKKKKVvk..",
    "..kvVVVKYYKVVVVKYYKVvk..",
    "..kvVVVKKKKVVVVKKKKVvk..",
    "..kvVVVVVVVVVVVVVVVVvk..",
    "..kvVVVVKKKVVVVKKKVVvk..",
    ".kvVVVVVVKKKKKKKKVVVVvk.",
    ".kvVVVVVVVVVVVVVVVVVVvk.",
    ".kvVVVVvvVVVVVVVVvvVVvk.",
    "..kvvvvvVVVVVVVVvvvvvk..",
    "...kkkkkkkkkkkkkkkkkk...",
    "....kvv..kvv....kvv.....",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_CULTISTA[24] = {
    ".........kkkkkk.........",
    "........kPPPPPPk........",
    ".......kPPPMMMMPk.......",
    "......kPPKKKKKKPPk......",
    ".....kPPKWWWWWWKPPk.....",
    "....kPPKWKMKKMKWKPPk....",
    "....kPPKWWWWWWWWKPPk....",
    ".....kPPKWWKKWWKPPk.....",
    "......kPPKKKKKKPPk......",
    ".....kPPPPPMMMMPPPPk....",
    "....kPPPPPPPPPPPPPPk....",
    "...kPPPPPPPPPPPPPPPPk...",
    "..kPPP.kPPPPPPPPk.PPk...",
    "..kPP..kPPgPPgPPk..Wk...",
    ".......kPPPPPPPPk..Wk...",
    "......kPPPPPPPPPPk.Lk...",
    "......kPPPPPPPPPPk.gK...",
    ".....kPPPPPPPPPPPPk.....",
    "......kKKKK..KKKKk......",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_GOBLIN[24] = {
    "........................",
    "..kk................kk..",
    ".kvvk..............kvvk.",
    "..kvvkk..kkkkkk..kkvvk..",
    "...kvVVkkVVVVVVkkVVvk...",
    "....kvVVVVVVVVVVVVvk....",
    "....kvVVKKVVVVKKVVvk....",
    "....kvVVKYKVVVKYKVvk....",
    ".....kvVVVVVVVVVVvk.....",
    ".....kvVVKWKKWKVVvk.....",
    "......kkVVVVVVVVkk......",
    "....kkNNNNNNNNNNNNkk....",
    "...kNNNNNNNNNNNNNNNNk...",
    "..kNNkNNNNgNNgNNNNkNNk..",
    "..kTk.kNNNNNNNNNNk.kNNk.",
    "......kNNNNNNNNNNk..kNk.",
    "......kvvv....vvvk..kNk.",
    "......kvvv....vvvk......",
    ".....kNNNN....NNNNk.....",
    ".....kKKKK....KKKKk.....",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_PIPISTRELLO[24] = {
    "........................",
    "........................",
    ".kk..................kk.",
    "kPPk.....kkkkkk.....kPPk",
    "kPPPk...kppppppk...kPPPk",
    "kPPPPk.kpPPKKPPpk.kPPPPk",
    "kPPPPpkpPKRKKRKPpkpPPPPk",
    "kPPPPPppPPPPPPPPppPPPPPk",
    ".kPPPPppPPKWWKPPppPPPPk.",
    "..kPPPpPPPPPPPPPPpPPPk..",
    "...kPPpPPPPPPPPPPpPPk...",
    "....kk.kppppppppk.kk....",
    "........kppppppk........",
    "........kpp..ppk........",
    "........kY....Yk........",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_SENTINELLA[24] = {
    "......kkkkkkkkkkkk......",
    ".....kSSSSSSSSSSSSk.....",
    "....kSSSWWWWWWWWSSSk....",
    "....kSSSWCCCCCCWSSSk....",
    "....kSSSKKKKKKKKSSSk....",
    "....kSSSKKCKKKCKSSSk....",
    "....kSSSKKKKKKKKSSSk....",
    "..kkSSSSSSSSSSSSSSSSkk..",
    ".kSSSSCCSSSSSSSSSSCCSSk.",
    ".kSSSCCCCSSSSSSSSCCCCSk.",
    "kBBBBkSSSSCCCCCCSSSSkSSk",
    "kBCgBkSSSSSSSSSSSSSSkNNk",
    "kBCgBkSSSSSSSSSSSSSSkNNk",
    "kBBBBkSSSSSSSSSSSSSSkNNk",
    "kBBBBkSSSS.SS.SSSSSSkSSk",
    ".kkkk.kSSS.SS.SSSk..kkkk",
    "......kSSS....SSSk......",
    ".....kSSSS....SSSSk.....",
    "....ksssss....sssssk....",
    "....kKKKKK....KKKKKk....",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_RAGNO[24] = {
    "........................",
    "........................",
    "..kk................kk..",
    ".kDDk....kkkkkk....kDDk.",
    "kDDk....kPPPPPPk....kDDk",
    "kDk..kkkPPPPPPPPkkk..kDk",
    ".kDkDPPPPPPPPPPPPPPDkDk.",
    "..kDDPPKKPPKKPPKKPPDDk..",
    "kDDkPPKRRPKRRPKRRPKkDDk.",
    "kDk.kPPPPPPPPPPPPPPk.kDk",
    "kDk.kPPPPVVVVVVPPPPk.kDk",
    ".k..kPPPPPVVVVPPPPPk..k.",
    "...kDkPPPPPPPPPPPPkDk...",
    "..kDk..kPPKWWKPPk..kDk..",
    ".kDk....kkkkkkkk....kDk.",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_RE_RUGGINE[24] = {
    "...gg....gg..gg....gg...",
    "...gYg..gYYggYYg..gYg...",
    "....kkkkkkkkkkkkkkkk....",
    "...kNNNNNNNNNNNNNNNNk...",
    "..kNNOOOOOOOOOOOOOONNk..",
    "..kNNKKKKKRRRRKKKKKNNk..",
    "..kNNKRRRRKRRKRRRRKNNk..",
    "..kNNKKKKKKKKKKKKKKNNk..",
    ".kkNNNNNNNOOOONNNNNNNkk.",
    "kNNNNNNNNNNNNNNNNNNNNNNk",
    "kNNgNNNNNOOOOOONNNNgNNNk",
    "kNN.kNNNNNNNNNNNNNNk.NNk",
    "kW..kNNNNgNNNNgNNNNk.NNk",
    "kL..kNNNNNNNNNNNNNNk.OO.",
    "kL..kNNNNNOOOONNNNNk.OO.",
    "kg...kNNNN....NNNNk.....",
    ".k...kNNNN....NNNNk.....",
    ".....kKKKK....KKKKk.....",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_AUTOMA[24] = {
    "........kkkkkkkk........",
    ".......kCCCCCCCCk.......",
    "......kCCWWWWWWCCk......",
    ".....kCCSSSSSSSSCCk.....",
    ".....kCSKKKKKKKKSCk.....",
    ".....kCSKCCKKCCKSCk.....",
    ".....kCSKKKKKKKKSCk.....",
    "...kkSSSSSSSSSSSSSSkk...",
    "..kSSCCCCCCCCCCCCCCSSk..",
    "..kSSCWWWWWWWWWWWWCSSk..",
    "..kSSCCCCCCCCCCCCCCSSk..",
    ".kCCkSSSgSSSSSSgSSSkCCk.",
    ".kCk.kSSSSSSSSSSSSk.kCk.",
    ".....kSSSSSSSSSSSSk.....",
    ".....kSSSS....SSSSk.....",
    ".....kSSSS....SSSSk.....",
    "....kCCCCC....CCCCCk....",
    "....kKKKKK....KKKKKk....",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_LADRO[24] = {
    ".......kkkkkkkkkk.......",
    "......kDDDDDDDDDDk......",
    ".....kDDDDKKKKDDDDk.....",
    ".....kDDDKWKKWKDDDk.....",
    ".....kDDDKRRRRKDDDk.....",
    ".....kDDRRRRRRRRDDk.....",
    "......kDRRRRRRRRDk......",
    ".....kDDDDDDDDDDDDk.....",
    "....kDDDDDDDDDDDDDDk....",
    "...kDDkDDDDgGgDDDkDDk...",
    "..kWDk.kDDDDDDDDk.kDWk..",
    "..kWWk.kDDDDDDDDk.kWWk..",
    "..kLLk.kDDDDDDDDk.kLLk..",
    "...kk...kDDDDDDk...kk...",
    "........kDDD.DDDk.......",
    ".......kDDDD.DDDDk......",
    ".......kKKKK.KKKKk......",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_ALCHIMISTA[24] = {
    "........kkkkkkkk........",
    ".......kvvvvvvvvk.......",
    "......kvvVVVVVVvvk......",
    ".....kvvKKKKKKKKvvk.....",
    ".....kvKGGGGGGGGKvk.....",
    ".....kvKGYKGGKYGKvk.....",
    ".....kvKGGGGGGGGKvk.....",
    "....kkvvvVVVVVVvvvkk....",
    "...kvvvvvvVVVVvvvvvvk...",
    "..kvvv.kvvgVVgvvvk.Wvk..",
    "..kVVk.kvvvvvvvvvk.Vvk..",
    "..kVVk.kvvBBBBvvvk.eek..",
    "...kk..kvvBBBBvvvk..k...",
    ".......kvvvvvvvvvk......",
    ".......kvvv...vvvk......",
    "......kKKKK...KKKKk.....",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_SPETTRO[24] = {
    "........kkkkkkkk........",
    "......kkCCCCCCCCkk......",
    ".....kCCWWWWWWWWCCk.....",
    "....kCCWCCCCCCCCWCCk....",
    "....kCCWCKKCCKKCWCCk....",
    "....kCCWCKMCCMKCWCCk....",
    "....kCCWCCCCCCCCWCCk....",
    "....kCCWCCKWWKCCWCCk....",
    ".....kCCCCCCCCCCCCk.....",
    "....kCCCCBBBBBBCCCCk....",
    "...kCCCBBBBBBBBBBCCCk...",
    "...kCCBBBBBBBBBBBBCCk...",
    "..kCCBBBBBBBBBBBBBBCCk..",
    "..kCCBB.kBBBBBBk.BBCCk..",
    "...kk...kBB..BBk...kk...",
    ".......kBC....CBk.......",
    ".......kC......Ck.......",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_GOLEM[24] = {
    "......kkkkkkkkkkkk......",
    ".....kDDDDDDDDDDDDk.....",
    "....kDDDOOOOOOOODDDk....",
    "....kDDDYYYYYYYYDDDk....",
    "....kDDDKOOKKKOOKDDk....",
    "....kDDDKYYKKKYYKDDk....",
    "....kDDDDDDDDDDDDDDk....",
    "..kkDDDDOOOOOOOODDDDkk..",
    ".kDDDDYYYYYYYYYYYYDDDDk.",
    "kDDDDOODDDDDDDDDDOODDDDk",
    "kDDDDYYDDDDYYYYDDDDYYDDk",
    "kDDDDOODDDDYYYYDDDDOODDk",
    "kOOYkDDDDDDDOOODDDDDkYOk",
    "kOOYkDDDDDDDDDDDDDDDkYOk",
    ".kkk.kDDDDDDDDDDDDDk.kk.",
    ".....kDDDDD...DDDDDk....",
    ".....kDDDOO...OODDDk....",
    ".....kOOOOO...OOOOOk....",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_INQUISITORE[24] = {
    ".........kkkkkk.........",
    "........kLLLLLLk........",
    ".......kLLWWWWLLk.......",
    "......kLLWggggWLLk......",
    "......kLLKKKKKKLLk......",
    "......kLLKYKKYKLLk......",
    "......kLLKKKKKKLLk......",
    "....kkWWWWWWWWWWWWkk....",
    "...kWWWWggggggggWWWWk...",
    "..kWWLLWWWWWWWWWWLLWWk..",
    "..kWWkWWggggggggWWkWWk..",
    ".kWW.kWWWWWWWWWWWWk.WWk.",
    ".kgg.kWWWWLLLLWWWWk.LLk.",
    ".kYY.kWWWWWWWWWWWWk.WWk.",
    "..k..kLLLL....LLLLk..k..",
    ".....kLLLL....LLLLk.....",
    "....kKKKKK....KKKKKk....",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_ARCHITETTO[24] = {
    "......gg........gg......",
    "......gCggggggggCg......",
    ".....kCCCCCCCCCCCCk.....",
    "....kCCKKKKKKKKKKCCk....",
    "...kCCKWWWWWWWWWWKCCk...",
    "...kCCKWKCCKKCCKWKCCk...",
    "...kCCKWWWWWWWWWWKCCk...",
    "....kCCKKKKKKKKKKCCk....",
    "..kkIIIIIICCCCIIIIIIkk..",
    ".kIIIIIIICWWWWCIIIIIIIk.",
    "kIIIIgIIICCCCCCIgIIIIIIk",
    "kIII.kIIIIIIIIIIIIk.IIIk",
    "kCC..kIIIIggggIIIIk..CCk",
    "kCC..kIIIIIIIIIIIIk..CCk",
    ".kk..kIIIIIBBIIIIIk..kk.",
    ".....kIIIIIBBIIIIIk.....",
    "....kCCCCCC..CCCCCCk....",
    "....kKKKKKK..KKKKKKk....",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_CAVALIERE_ECL[24] = {
    "...gg..............gg...",
    "...gMk....kkkk....kMg...",
    "....kMkkkMMMMMMkkkMk....",
    ".....kMMMMMMMMMMMMk.....",
    ".....kMMKKKKKKKKMMk.....",
    ".....kMMKRRKKRRKMMk.....",
    ".....kMMKKKKKKKKMMk.....",
    "..kkkPPPPPPPPPPPPPPkkk..",
    ".kPPPPmmmmmmmmmmmmPPPPk.",
    "kPPPmmPPPPggggPPPPmmPPPk",
    "kPPk.kPPPPPPPPPPPPk.kPPk",
    "kRRk.kPPPPmmmmPPPPk.kWWk",
    "kMMk.kPPPPPPPPPPPPk.kMMk",
    ".kk..kPPPP....PPPPk..kk.",
    ".....kPPPP....PPPPk.....",
    "....kKKKKK....KKKKKk....",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_DIVORATORE[24] = {
    "......kkkkkkkkkkkk......",
    "....kkPPPPPPPPPPPPkk....",
    "...kPPpKKKKKKKKKKpPPk...",
    "..kPPKYYYYYYYYYYYYKPPk..",
    ".kPPKYKKKKKYYKKKKKYKPPk.",
    ".kPPKYKMMKYYYYKMMKYKPPk.",
    ".kPPKYKKKKKYYKKKKKYKPPk.",
    "..kPPKYYYYYYYYYYYYKPPk..",
    "...kPPpKKWWWWWWKKpPPk...",
    "..kPPPPpKKKKKKKKpPPPPk..",
    ".kPPPPpPPPPPPPPPPpPPPPk.",
    ".kPPp.kPPpPPPPpPPk.pPPk.",
    ".kPk..kPP..PP..PPk..kPk.",
    "......kPp..pP..pPk......",
    "......kp........pk......",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_IDRA[24] = {
    ".kkkk.....kkkk.....kkkk.",
    "kVVVVk...kVVVVk...kVVVVk",
    "kVKRVk...kVKRVk...kVKRVk",
    "kVVVVk...kVVVVk...kVVVVk",
    ".kVVk.....kVVk.....kVVk.",
    "..kVVk....kVVk....kVVk..",
    "...kVVkkkkVVVVkkkkVVk...",
    "...kVVVVVVVVVVVVVVVVk...",
    "..kVVVVDDDDDDDDDDVVVVk..",
    "..kVVVDDDDgDDgDDDDVVVk..",
    "..kVVVDDDDDDDDDDDDVVVk..",
    "...kVVVDDDDDDDDDDVVVk...",
    "....kVVVV..VV..VVVVk....",
    "....kDDDD..DD..DDDDk....",
    "....kKKKK..KK..KKKKk....",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* EN_OROLOGIAIO[24] = {
    ".gg..................gg.",
    ".gYg..kkkkkkkkkkkk..gYg.",
    "..ggkGGGGGGGGGGGGGGkgg..",
    "...kgGKKKKKKKKKKKKGGk...",
    "...kGKggggggggggggGKk...",
    "...kGKgRRRRKKRRRRgGKk...",
    "...kGKgRRKKKKKKRRgGKk...",
    "...kGKggggggggggggGKk...",
    "..kkGGGGKKKKKKKKGGGGkk..",
    ".kPPPPPPggggggggPPPPPPk.",
    "kPPPPggPPgYYYYgPPggPPPPk",
    "kPPP.kPPPggggggPPPk.PPPk",
    "kgg..kPPPPRRRRPPPPk..ggk",
    "kYY..kPPPPPPPPPPPPk..YYk",
    "kgg..kPPPPgPPgPPPPk..ggk",
    ".k...kPPPPPPPPPPPPk...k.",
    ".....kPPPP....PPPPk.....",
    "....kKKKKK....KKKKKk....",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

void drawEnemy(Engine2D& eng, EnemyKind ek, int x, int y, int scale, unsigned int flashCol) {
    const char** s = EN_MELMA;
    switch (ek) {
        case EK_MELMA:             s = EN_MELMA; break;
        case EK_CULTISTA:          s = EN_CULTISTA; break;
        case EK_GOBLIN:            s = EN_GOBLIN; break;
        case EK_PIPISTRELLO:       s = EN_PIPISTRELLO; break;
        case EK_SENTINELLA:        s = EN_SENTINELLA; break;
        case EK_RAGNO_TESSITORE:   s = EN_RAGNO; break;
        case EK_BOSS_RE_RUGGINE:   s = EN_RE_RUGGINE; break;
        case EK_AUTOMA_VETRO:      s = EN_AUTOMA; break;
        case EK_LADRO:             s = EN_LADRO; break;
        case EK_ALCHIMISTA:        s = EN_ALCHIMISTA; break;
        case EK_SPETTRO_CAMPANA:   s = EN_SPETTRO; break;
        case EK_GOLEM_MAGMA:       s = EN_GOLEM; break;
        case EK_INQUISITORE:       s = EN_INQUISITORE; break;
        case EK_BOSS_ARCHITETTO:   s = EN_ARCHITETTO; break;
        case EK_CAVALIERE_ECLISSI: s = EN_CAVALIERE_ECL; break;
        case EK_DIVORATORE_STELLE: s = EN_DIVORATORE; break;
        case EK_IDRA_OSSIDIANA:    s = EN_IDRA; break;
        case EK_BOSS_OROLOGIAIO:   s = EN_OROLOGIAIO; break;
    }
    eng.drawSprite(x, y, s, 24, 24, scale, false, flashCol);
}

// ============================================================
// ICONE NODI MAPPA SLAY THE SPIRE
// ============================================================

void drawMapNodeIcon(Engine2D& eng, RoomType rt, int cx, int cy, bool active, bool visited) {
    unsigned int bg = visited ? Pal::DARK_GRAY : (active ? Pal::DARK_BLUE : Pal::PANEL_BG);
    unsigned int border = visited ? Pal::GRAY : (active ? Pal::YELLOW : Pal::LIGHT_GRAY);
    int r = (rt == RT_BOSS) ? 14 : 11;
    eng.fillCircle(cx, cy, r, bg);
    eng.drawCircle(cx, cy, r, border);

    if (rt == RT_COMBATTIMENTO) {
        drawStatusIcon(eng, SI_STRENGTH, cx - 5, cy - 5);
    } else if (rt == RT_MINIBOSS) {
        drawStatusIcon(eng, SI_POISON, cx - 5, cy - 5);
    } else if (rt == RT_EVENTO) {
        eng.drawText(cx - 2, cy - 3, "?", Pal::CYAN, 1);
    } else if (rt == RT_MERCANTE) {
        eng.drawText(cx - 2, cy - 3, "$", Pal::GOLD, 1);
    } else if (rt == RT_FALO) {
        drawStatusIcon(eng, SI_HEAT, cx - 5, cy - 5);
    } else if (rt == RT_TESORO) {
        drawStatusIcon(eng, SI_GOLD, cx - 5, cy - 5);
    } else if (rt == RT_BOSS) {
        eng.drawText(cx - 5, cy - 3, "!!", Pal::RED, 1);
    }
}

// ============================================================
// SCRIGNO TESORO 24x20
// ============================================================

static const char* CHEST_CLOSED[20] = {
    "........................",
    "........................",
    "....kkkkkkkkkkkkkkkk....",
    "...kggggggggggggggggk...",
    "..kgNNNNNNNNNNNNNNNNGk..",
    "..kgNNNNNNNNNNNNNNNNGk..",
    "..kggggggggYYggggggggk..",
    "..kgNNNNNNgYYgNNNNNNGk..",
    "..kgNNNNNNggggNNNNNNGk..",
    "..kgNNNNNNNNNNNNNNNNGk..",
    "..kgNNNNNNNNNNNNNNNNGk..",
    "..kggggggggggggggggggk..",
    "...kkkkkkkkkkkkkkkkkk...",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

static const char* CHEST_OPEN[20] = {
    "...kkkkkkkkkkkkkkkkkk...",
    "..kggggggggggggggggggk..",
    ".kgNNNNNNNNNNNNNNNNNNgk.",
    ".kgYYYYYYYYYYYYYYYYYYgk.",
    "..kkkkkkkkkkkkkkkkkkkk..",
    "..kgYYYYgYYYYYYgYYYYgk..",
    "..kgYYCCggggggggYYCCgk..",
    "..kggggggggYYggggggggk..",
    "..kgNNNNNNgYYgNNNNNNGk..",
    "..kgNNNNNNggggNNNNNNGk..",
    "..kgNNNNNNNNNNNNNNNNGk..",
    "..kggggggggggggggggggk..",
    "...kkkkkkkkkkkkkkkkkk...",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................",
    "........................"
};

void drawChest(Engine2D& eng, int x, int y, int scale, bool opened) {
    eng.drawSprite(x, y, opened ? CHEST_OPEN : CHEST_CLOSED, 24, 20, scale);
}

// ============================================================
// ICONE EFFETTI 10x10
// ============================================================

void drawStatusIcon(Engine2D& eng, StatusIconKind icon, int x, int y) {
    static const char* IC_HP[10] = {
        "..........",
        ".RR....RR.",
        "RRRR..RRRR",
        "RRRRRRRRRR",
        "RRRRRRRRRR",
        ".RRRRRRRR.",
        "..RRRRRR..",
        "...RRRR...",
        "....RR....",
        ".........."
    };
    static const char* IC_SHIELD[10] = {
        "..........",
        ".CCCCCCCC.",
        "CCWWWWWWCC",
        "CCCCCCCCCC",
        "CCCCCCCCCC",
        ".CCCCCCCC.",
        ".CCCCCCCC.",
        "..CCCCCC..",
        "...CCCC...",
        "....CC...."
    };
    static const char* IC_STR[10] = {
        ".......WWW",
        "......WWYW",
        ".....WWYW.",
        "....WWYW..",
        ".W.WWYW...",
        "..WWYW....",
        "..gWW.....",
        ".gW.W.....",
        "g.........",
        ".........."
    };
    static const char* IC_DEX[10] = {
        "....CC....",
        "...CCCC...",
        "..CCWWCC..",
        ".CC....CC.",
        "....CC....",
        "...CCCC...",
        "..CC..CC..",
        ".CC....CC.",
        "..........",
        ".........."
    };
    static const char* IC_VULN[10] = {
        ".MM....MM.",
        "MM.M..M.MM",
        "MM..MM..MM",
        "MM.M..M.MM",
        ".MM....MM.",
        ".MM.MM.MM.",
        "..M.MM.M..",
        "...MMMM...",
        "....MM....",
        ".........."
    };
    static const char* IC_WEAK[10] = {
        "....YY....",
        "....YY....",
        "....YY....",
        "....YY....",
        ".Y..YY..Y.",
        "..Y.YY.Y..",
        "...YYYY...",
        "....YY....",
        "..........",
        ".........."
    };
    static const char* IC_POISON[10] = {
        "...VVVV...",
        "..VVVVVV..",
        ".VVKKKKVV.",
        ".VVKVVVKV.",
        ".VVVVVVVV.",
        "..VVVVVV..",
        "..V.VV.V..",
        "..........",
        "..........",
        ".........."
    };
    static const char* IC_HEAT[10] = {
        "....OO....",
        "...OYYO...",
        "..ORRYRO..",
        ".ORRYYRRO.",
        ".ORRRRRRO.",
        ".ORRYRYRO.",
        "..ORRRRO..",
        "...OOOO...",
        "..........",
        ".........."
    };
    static const char* IC_ECHO[10] = {
        ".CCCCCCCC.",
        "..CCWWCC..",
        "...CCCC...",
        "....CC....",
        "....CC....",
        "...CCCC...",
        "..CCWWCC..",
        ".CCCCCCCC.",
        "..........",
        ".........."
    };
    static const char* IC_MOON_C[10] = {
        "...CCCC...",
        "..CCWW....",
        ".CCWW.....",
        ".CCW......",
        ".CCW......",
        ".CCWW.....",
        "..CCWW....",
        "...CCCC...",
        "..........",
        ".........."
    };
    static const char* IC_MOON_R[10] = {
        "...RRRR...",
        "..RRRRRR..",
        ".RRRRRRRR.",
        ".RRRmmRRR.",
        ".RRRmmRRR.",
        ".RRRRRRRR.",
        "..RRRRRR..",
        "...RRRR...",
        "..........",
        ".........."
    };
    static const char* IC_THORNS[10] = {
        "....MM....",
        "...MLLM...",
        "..MMLLMM..",
        ".M..LL..M.",
        "MMLLLLLLMM",
        "....LL....",
        "...MLLM...",
        "..MM..MM..",
        "..........",
        ".........."
    };
    static const char* IC_REGEN[10] = {
        "....VV....",
        "....VV....",
        "..VVVVVV..",
        "..VVWWVV..",
        "..VVVVVV..",
        "....VV....",
        "....VV....",
        "..........",
        "..........",
        ".........."
    };
    static const char* IC_BOLT[10] = {
        "....YYYY..",
        "...YYYY...",
        "..YYYY....",
        ".YYYYYYY..",
        "....YYYY..",
        "...YYY....",
        "..YY......",
        "..........",
        "..........",
        ".........."
    };
    static const char* IC_GOLD[10] = {
        "..gggggg..",
        ".ggYYYYgg.",
        "ggYYggYYgg",
        "ggYg..gYgg",
        "ggYYggYYgg",
        ".ggYYYYgg.",
        "..gggggg..",
        "..........",
        "..........",
        ".........."
    };

    const char** s = IC_HP;
    switch (icon) {
        case SI_HP:            s = IC_HP; break;
        case SI_SHIELD:        s = IC_SHIELD; break;
        case SI_STRENGTH:      s = IC_STR; break;
        case SI_DEXTERITY:     s = IC_DEX; break;
        case SI_VULNERABLE:    s = IC_VULN; break;
        case SI_WEAK:          s = IC_WEAK; break;
        case SI_POISON:        s = IC_POISON; break;
        case SI_HEAT:          s = IC_HEAT; break;
        case SI_ECHO:          s = IC_ECHO; break;
        case SI_MOON_CRESCENT: s = IC_MOON_C; break;
        case SI_MOON_RED:      s = IC_MOON_R; break;
        case SI_THORNS:        s = IC_THORNS; break;
        case SI_REGEN:         s = IC_REGEN; break;
        case SI_BOLT:          s = IC_BOLT; break;
        case SI_GOLD:          s = IC_GOLD; break;
    }
    eng.drawSprite(x, y, s, 10, 10, 1);
}

void drawCardArt(Engine2D& eng, const Card& c, int x, int y) {
    StatusIconKind ic = SI_STRENGTH;
    if (c.calore > 0) ic = SI_HEAT;
    else if (c.eco > 0 || c.gelo > 0) ic = SI_ECHO;
    else if (c.cambiaLuna == 2) ic = SI_MOON_RED;
    else if (c.cambiaLuna > 0) ic = SI_MOON_CRESCENT;
    else if (c.veleno > 0) ic = SI_POISON;
    else if (c.scudo > 0 && c.danno == 0) ic = SI_SHIELD;
    else if (c.cura > 0) ic = SI_HP;
    else if (c.energia > 0) ic = SI_BOLT;
    else if (c.tipo == CT_POTERE) ic = SI_GOLD;
    drawStatusIcon(eng, ic, x, y);
}

} // namespace Sprites
