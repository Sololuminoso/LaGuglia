#ifndef SPRITES_HPP
#define SPRITES_HPP

#include "types.hpp"

class Engine2D;

enum BgStyle {
    BG_TITLE = 0,
    BG_ACT1,
    BG_ACT2,
    BG_ACT3,
    BG_CAMP,
    BG_SHOP,
    BG_TREASURE
};

enum StatusIconKind {
    SI_HP = 0,
    SI_SHIELD,
    SI_STRENGTH,
    SI_DEXTERITY,
    SI_VULNERABLE,
    SI_WEAK,
    SI_POISON,
    SI_HEAT,
    SI_ECHO,
    SI_MOON_CRESCENT,
    SI_MOON_RED,
    SI_THORNS,
    SI_REGEN,
    SI_BOLT,
    SI_GOLD
};

namespace Sprites {

unsigned int paletteColor(char ch);
const unsigned char* getGlyph5x7(unsigned char ch);

// Sfondi multipli
void drawBackground(Engine2D& eng, BgStyle style);

// Ritratti dettagliati stile Stardew Valley (32x32 disegnati in cornice)
void drawHeroPortrait(Engine2D& eng, HeroClass hc, int x, int y, int scale = 2);
void drawNpcPortrait(Engine2D& eng, NpcId npc, int x, int y, int scale = 2);

// Sprite da combattimento eroi (24x24) e nemici (24x24)
void drawHeroCombat(Engine2D& eng, HeroClass hc, int x, int y, int scale, unsigned int flashCol = 0);
void drawEnemy(Engine2D& eng, EnemyKind ek, int x, int y, int scale, unsigned int flashCol = 0);

// Icone nodi mappa stile Slay the Spire (16x16)
void drawMapNodeIcon(Engine2D& eng, RoomType rt, int cx, int cy, bool active, bool visited);

// Scrigno tesoro (24x20) chiuso o aperto
void drawChest(Engine2D& eng, int x, int y, int scale, bool opened);

// Simboli effetti / stati (10x10)
void drawStatusIcon(Engine2D& eng, StatusIconKind icon, int x, int y);

// Mini-illustrazioni interne alle carte (16x16)
void drawCardArt(Engine2D& eng, const Card& c, int x, int y);

} // namespace Sprites

#endif
