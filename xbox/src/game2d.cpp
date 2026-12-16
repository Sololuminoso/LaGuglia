#include "game2d.hpp"
#include "audio.hpp"
#include "data.hpp"
#include "map2d.hpp"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>

namespace {

void shuffleCards(std::vector<Card>& cards) {
    if (cards.size() <= 1) return;
    for (size_t i = cards.size() - 1; i > 0; --i) {
        size_t j = static_cast<size_t>(std::rand()) % (i + 1);
        std::swap(cards[i], cards[j]);
    }
}

void shuffleCardIds(std::vector<CardId>& ids) {
    if (ids.size() <= 1) return;
    for (size_t i = ids.size() - 1; i > 0; --i) {
        size_t j = static_cast<size_t>(std::rand()) % (i + 1);
        std::swap(ids[i], ids[j]);
    }
}

int drawTextWrapped(Engine2D& eng, int x, int y, int maxW,
                    const std::string& text, unsigned int col) {
    std::string line;
    std::string word;
    int curY = y;
    for (size_t i = 0; i <= text.size(); ++i) {
        char ch = (i < text.size()) ? text[i] : ' ';
        if (ch == ' ' || ch == '\n') {
            if (!word.empty()) {
                std::string cand = line.empty() ? word : (line + " " + word);
                if (eng.textWidth(cand, 1) > maxW && !line.empty()) {
                    eng.drawText(x, curY, line, col, 1);
                    curY += 10;
                    line = word;
                } else {
                    line = cand;
                }
                word.clear();
            }
            if (ch == '\n' && !line.empty()) {
                eng.drawText(x, curY, line, col, 1);
                curY += 10;
                line.clear();
            }
        } else {
            word += ch;
        }
    }
    if (!line.empty()) {
        eng.drawText(x, curY, line, col, 1);
        curY += 10;
    }
    return curY;
}

int effectiveCardCost(const Card& c, const Player& p) {
    if (!c.giocabile) return 0;
    int cost = c.costo;
    if (p.ecoCariche > 0 && cost > 0) --cost;
    return (cost < 0) ? 0 : cost;
}

int calcPlayerDmg(const Card& c, const Player& p, const Enemy& e) {
    int base = c.danno;
    if (c.id == CID_COLPO_FUSIONE) {
        base += p.calore * 2;
    }
    if (p.classe == HC_FABBRO && p.calore >= 3) {
        base += p.forgiaEterna ? 10 : 6;
    }
    if (p.classe == HC_LUNARE && p.faseLunare == MP_ROSSA) {
        base += 3;
    }
    int dmg = base + p.forza;
    if (p.debole > 0) dmg = (dmg * 3) / 4;
    if (e.vulnerabile > 0) dmg = (dmg * 3) / 2;
    return (dmg < 0) ? 0 : dmg;
}

int calcEnemyDmg(const Enemy& e, const Player& p) {
    int dmg = e.intento.danno + e.forza - e.gelo;
    if (e.debole > 0) dmg = (dmg * 3) / 4;
    if (p.vulnerabile > 0) dmg = (dmg * 3) / 2;
    return (dmg < 0) ? 0 : dmg;
}

void drawCardsFromPiles(int count,
                        std::vector<Card>& drawPile,
                        std::vector<Card>& hand,
                        std::vector<Card>& discardPile) {
    const int MAX_HAND = 8;
    for (int i = 0; i < count; ++i) {
        if (static_cast<int>(hand.size()) >= MAX_HAND) break;
        if (drawPile.empty()) {
            if (discardPile.empty()) break;
            drawPile = discardPile;
            discardPile.clear();
            shuffleCards(drawPile);
        }
        hand.push_back(drawPile.back());
        drawPile.pop_back();
    }
}

unsigned int cardTypeColor(CardType t) {
    if (t == CT_ATTACCO) return Pal::RED;
    if (t == CT_ABILITA) return Pal::CYAN;
    if (t == CT_POTERE)  return Pal::GOLD;
    return Pal::MAGENTA;
}

std::string roomTypeName(RoomType rt) {
    switch (rt) {
        case RT_COMBATTIMENTO: return "Combattimento";
        case RT_MINIBOSS:      return "Miniboss (Artefatto!)";
        case RT_EVENTO:        return "Evento Misterioso";
        case RT_MERCANTE:      return "Mercante Vespera";
        case RT_FALO:          return "Falo' di Mastro Torin";
        case RT_TESORO:        return "Sala del Tesoro";
        case RT_BOSS:          return "BOSS DELL'ATTO";
    }
    return "";
}

#ifdef __EMSCRIPTEN__
void emMainLoopCallback(void* arg) {
    Game2D* g = static_cast<Game2D*>(arg);
    if (!g->stepFrame()) {
        emscripten_cancel_main_loop();
        g->shutdownGame();
    }
}
#endif

} // namespace

Game2D::Game2D()
    : state(GS_TITLE),
      returnState(GS_MAP),
      currentAct(1),
      titleFocus(0),
      mapFocusCol(0),
      handFocus(0),
      potionFocus(0),
      rewardFocus(0),
      campFocus(0),
      shopFocus(0),
      eventFocus(0),
      listFocus(0),
      enemiesDefeated(0),
      cardsPlayedTotal(0),
      floorsClearedTotal(0),
      energy(3),
      turnNumber(0),
      selectedTarget(0),
      isMinibossFight(false),
      isBossFight(false),
      heroFlashTimer(0.0f),
      heroLunge(0.0f),
      rewardGold(0),
      treasureOpened(false),
      treasureFromBoss(false),
      treasureFromMiniboss(false),
      treasureGold(0),
      shopPotionSold(false),
      shopHasRelic(false),
      shopRemoveUsed(false),
      shopRemovingCard(false),
      currentEventId(0),
      eventStep(0),
      eventNpc(NPC_KAEL),
      deckScrollOffset(0),
      deckViewPtr(NULL),
      inspectReturnState(GS_DECK_VIEW) {}

bool Game2D::initGame() {
    std::srand(static_cast<unsigned int>(std::time(NULL)));
    if (!eng.init("La Guglia d'Eclissi - Xbox Edition")) {
        return false;
    }
    Audio::init();
    syncMusic();
    return true;
}

bool Game2D::stepFrame() {
    if (!eng.processEvents()) {
        return false;
    }
    const float dt = 0.016f;
    activeTooltip.clear();
    update(dt);
    render();
    drawTooltipIfAny();
    eng.present();
    eng.sleepFrame(16);
    return true;
}

void Game2D::shutdownGame() {
    Audio::shutdown();
    eng.shutdown();
}

void Game2D::run() {
    if (!initGame()) return;
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg(emMainLoopCallback, this, 0, 1);
#else
    while (stepFrame()) {}
    shutdownGame();
#endif
}

BgStyle Game2D::currentActBg() const {
    if (currentAct == 1) return BG_ACT1;
    if (currentAct == 2) return BG_ACT2;
    return BG_ACT3;
}

void Game2D::syncMusic() {
    if (state == GS_TITLE || state == GS_STORY) {
        Audio::setTrack(MUS_MENU);
    } else if (state == GS_MAP) {
        if (currentAct == 1) Audio::setTrack(MUS_MAP_ACT1);
        else if (currentAct == 2) Audio::setTrack(MUS_MAP_ACT2);
        else Audio::setTrack(MUS_MAP_ACT3);
    } else if (state == GS_COMBAT) {
        Audio::setTrack(isBossFight ? MUS_BOSS : MUS_COMBAT);
    } else if (state == GS_CAMPFIRE || state == GS_CAMPFIRE_FORGE ||
               state == GS_MERCHANT || state == GS_EVENT || state == GS_TREASURE) {
        Audio::setTrack(MUS_CAMP);
    } else if (state == GS_VICTORY) {
        Audio::setTrack(MUS_VICTORY);
    }
}

void Game2D::snapMapFocus() {
    int targetFloor = actMap.currentFloor + 1;
    if (targetFloor < 0 || targetFloor >= ActMap::FLOORS) {
        mapFocusCol = 0;
        return;
    }
    int n = static_cast<int>(actMap.layers[targetFloor].size());
    if (mapFocusCol >= 0 && mapFocusCol < n &&
        Map2D::isNodeReachable(actMap, targetFloor, mapFocusCol)) {
        return;
    }
    for (int c = 0; c < n; ++c) {
        if (Map2D::isNodeReachable(actMap, targetFloor, c)) {
            mapFocusCol = c;
            return;
        }
    }
    mapFocusCol = 0;
}

void Game2D::startNewRun(HeroClass hc) {
    Data::setupPlayerClass(player, hc);
    enemiesDefeated = 0;
    cardsPlayedTotal = 0;
    floorsClearedTotal = 0;
    enterAct(1);
}

void Game2D::enterAct(int act) {
    currentAct = act;
    actMap = Map2D::generateActMap(act);
    snapMapFocus();
    state = GS_STORY;
    syncMusic();
}

void Game2D::openDeckView(const std::vector<Card>* ptr, const std::string& title, GameState backTo) {
    deckViewPtr = ptr;
    deckViewTitle = title;
    deckScrollOffset = 0;
    listFocus = 0;
    returnState = backTo;
    state = GS_DECK_VIEW;
}

void Game2D::openCardInspector(const Card& c, GameState backTo) {
    inspectCard = c;
    inspectReturnState = backTo;
    Audio::playSfx(SFX_CLICK);
    state = GS_CARD_INSPECT;
}

// ============================================================
// HUD SUPERIORE E TOOLTIP
// ============================================================

void Game2D::drawTopHud(bool showCombatInfo) {
    eng.drawOrnatePanel(4, 4, 632, 26, Pal::GOLD, Pal::PANEL_BG);

    Sprites::drawStatusIcon(eng, SI_HP, 12, 12);
    eng.drawText(25, 14, Data::intToStr(player.pv) + "/" + Data::intToStr(player.pvMax), Pal::RED, 1);

    Sprites::drawStatusIcon(eng, SI_GOLD, 80, 12);
    eng.drawText(93, 14, Data::intToStr(player.oro), Pal::GOLD, 1);

    std::string locStr = "Atto " + Data::intToStr(currentAct) + "/3  P." +
                         Data::intToStr(actMap.currentFloor + 1) + "/10";
    eng.drawText(140, 14, locStr, Pal::CREAM, 1);

    if (showCombatInfo) {
        Sprites::drawStatusIcon(eng, SI_BOLT, 246, 12);
        eng.drawText(258, 14, "E:" + Data::intToStr(energy) + "/" + Data::intToStr(player.energiaMax), Pal::YELLOW, 1);
        Sprites::drawStatusIcon(eng, SI_SHIELD, 304, 12);
        eng.drawText(316, 14, Data::intToStr(player.scudo), Pal::CYAN, 1);
    } else {
        eng.drawText(246, 14, player.nome, Pal::CYAN, 1);
    }

    // Audio [MENU / N]
    bool hoverN = eng.mouseInRect(436, 8, 92, 18);
    std::string aLbl = Audio::isMuted() ? "MENU Audio:OFF" : "MENU Audio:ON";
    eng.drawButton(436, 8, 92, 18, aLbl, hoverN, true, Audio::isMuted() ? Pal::GRAY : Pal::GREEN);

    // Mazzo [VIEW / M]
    bool hoverM = eng.mouseInRect(532, 8, 96, 18);
    std::string mLbl = "VIEW Mazzo(" + Data::intToStr(static_cast<int>(player.mazzo.size())) + ")";
    eng.drawButton(532, 8, 96, 18, mLbl, hoverM, true, Pal::CYAN);

    if (eng.wasKeyPressed('N') || eng.wasPadPressed(PAD_MENU) || (eng.wasMouseClicked() && hoverN)) {
        Audio::setMuted(!Audio::isMuted());
        Audio::playSfx(SFX_CLICK);
    }
    if (state != GS_DECK_VIEW && state != GS_CARD_INSPECT &&
        (eng.wasKeyPressed('M') || eng.wasPadPressed(PAD_VIEW) || (eng.wasMouseClicked() && hoverM))) {
        Audio::playSfx(SFX_CLICK);
        openDeckView(&player.mazzo, "IL TUO MAZZO", state);
    }
}

void Game2D::drawTooltipIfAny() {
    if (activeTooltip.empty()) return;
    int tw = eng.textWidth(activeTooltip, 1) + 16;
    if (tw > 460) tw = 460;
    int tx = eng.isPadMode() ? ((Engine2D::VW - tw) / 2) : (eng.getMouseX() + 10);
    int ty = eng.isPadMode() ? 32 : (eng.getMouseY() - 28);
    if (tx + tw > Engine2D::VW - 6) tx = Engine2D::VW - tw - 6;
    if (ty < 34) ty = 34;
    eng.drawUndertaleBox(tx, ty, tw, 22, Pal::YELLOW, Pal::BLACK);
    eng.drawText(tx + 8, ty + 7, activeTooltip, Pal::CREAM, 1);
}

// ============================================================
// DISPATCH
// ============================================================

void Game2D::update(float dt) {
    switch (state) {
        case GS_TITLE:          updateTitle(); break;
        case GS_STORY:          updateStory(); break;
        case GS_MAP:            updateMap(); break;
        case GS_COMBAT:         updateCombat(dt); break;
        case GS_POTIONS:        updatePotions(); break;
        case GS_REWARD:         updateReward(); break;
        case GS_TREASURE:       updateTreasure(); break;
        case GS_CAMPFIRE:       updateCampfire(); break;
        case GS_CAMPFIRE_FORGE: updateCampfireForge(); break;
        case GS_MERCHANT:       updateMerchant(); break;
        case GS_EVENT:          updateEvent(); break;
        case GS_DECK_VIEW:      updateDeckView(); break;
        case GS_CARD_INSPECT:   updateCardInspect(); break;
        case GS_VICTORY:        updateEndScreen(true); break;
        case GS_DEFEAT:         updateEndScreen(false); break;
    }
}

void Game2D::render() {
    eng.clear(Pal::BLACK);
    switch (state) {
        case GS_TITLE:          renderTitle(); break;
        case GS_STORY:          renderStory(); break;
        case GS_MAP:            renderMap(); break;
        case GS_COMBAT:         renderCombat(); break;
        case GS_POTIONS:        renderPotions(); break;
        case GS_REWARD:         renderReward(); break;
        case GS_TREASURE:       renderTreasure(); break;
        case GS_CAMPFIRE:       renderCampfire(); break;
        case GS_CAMPFIRE_FORGE: renderCampfireForge(); break;
        case GS_MERCHANT:       renderMerchant(); break;
        case GS_EVENT:          renderEvent(); break;
        case GS_DECK_VIEW:      renderDeckView(); break;
        case GS_CARD_INSPECT:   renderCardInspect(); break;
        case GS_VICTORY:        renderEndScreen(true); break;
        case GS_DEFEAT:         renderEndScreen(false); break;
    }
}

// ============================================================
// MENU PRINCIPALE & SCELTA 3 ARCHETIPI (XBOX EDITION)
// ============================================================

void Game2D::updateTitle() {
    if (eng.wasKeyPressed('N') || eng.navSecondary() ||
        (eng.wasMouseClicked() && eng.mouseInRect(536, 12, 92, 20))) {
        Audio::setMuted(!Audio::isMuted());
        Audio::playSfx(SFX_CLICK);
    }
    if (eng.wasPadPressed(PAD_MENU)) {
        eng.toggleFullscreen();
    }

    if (eng.navLeft() || eng.wasPadPressed(PAD_LB)) {
        titleFocus = (titleFocus + 2) % 3;
        Audio::playSfx(SFX_CLICK);
    }
    if (eng.navRight() || eng.wasPadPressed(PAD_RB)) {
        titleFocus = (titleFocus + 1) % 3;
        Audio::playSfx(SFX_CLICK);
    }

    HeroClass classes[3] = {HC_FABBRO, HC_TESSITRICE, HC_LUNARE};

    if (eng.navInspect()) {
        Player tmp;
        Data::setupPlayerClass(tmp, classes[titleFocus]);
        previewDeckBuf = tmp.mazzo;
        Audio::playSfx(SFX_CLICK);
        openDeckView(&previewDeckBuf, "MAZZO INIZIALE: " + Data::classArchetypeTitle(classes[titleFocus]), GS_TITLE);
        return;
    }

    if (eng.navConfirm()) {
        Audio::playSfx(SFX_CARD);
        eng.setRumble(0.25f, 0.35f, 0.12f);
        startNewRun(classes[titleFocus]);
        return;
    }

    for (int i = 0; i < 3; ++i) {
        int bx = 18 + i * 204;
        if (!eng.isPadMode() && eng.mouseInRect(bx, 98, 196, 260)) {
            titleFocus = i;
        }
        if (eng.wasMouseClicked() && eng.mouseInRect(bx + 14, 326, 168, 22)) {
            titleFocus = i;
            Player tmp;
            Data::setupPlayerClass(tmp, classes[i]);
            previewDeckBuf = tmp.mazzo;
            Audio::playSfx(SFX_CLICK);
            openDeckView(&previewDeckBuf, "MAZZO INIZIALE: " + Data::classArchetypeTitle(classes[i]), GS_TITLE);
            return;
        }
        if (eng.wasKeyPressed('1' + i) || (eng.wasMouseClicked() && eng.mouseInRect(bx, 98, 196, 224))) {
            titleFocus = i;
            Audio::playSfx(SFX_CARD);
            eng.setRumble(0.25f, 0.35f, 0.12f);
            startNewRun(classes[i]);
            return;
        }
    }
}

void Game2D::renderTitle() {
    Sprites::drawBackground(eng, BG_TITLE);

    // Badge Xbox Edition in alto a sinistra
    unsigned int padBg = eng.isPadConnected() ? Pal::XBOX_GREEN : Pal::DARK_GRAY;
    unsigned int padBd = eng.isPadConnected() ? Pal::XBOX_A_COL : Pal::SILVER;
    eng.fillRect(14, 12, 132, 20, padBg);
    eng.drawRect(14, 12, 132, 20, padBd);
    eng.drawTextCentered(80, 18, eng.isPadConnected() ? "XBOX PAD: ATTIVO" : "XBOX EDITION", Pal::WHITE, 1);

    eng.drawTextCentered(334, 14, "LA GUGLIA D'ECLISSI", Pal::GOLD, 3);
    eng.drawTextCentered(320, 44, "Xbox Edition - Tre regni spezzati, 30 piani, un orologio eterno.", Pal::CREAM, 1);

    bool hovN = eng.mouseInRect(536, 12, 92, 20);
    eng.drawButton(536, 12, 92, 20, Audio::isMuted() ? "(Y)Audio:OFF" : "(Y)Audio:ON",
                   hovN, true, Audio::isMuted() ? Pal::GRAY : Pal::GREEN);

    eng.drawOrnatePanel(18, 60, 604, 28, Pal::STONE, Pal::PANEL_BG);
    eng.drawTextCentered(320, 70, "SCEGLI IL TUO ARCHETIPO CON D-PAD / LEVETTA E PREMI (A)", Pal::YELLOW, 1);

    HeroClass classes[3] = {HC_FABBRO, HC_TESSITRICE, HC_LUNARE};
    unsigned int borders[3] = {Pal::ORANGE, Pal::CYAN, Pal::MAGENTA};
    const char* mechTag[3] = {"MECCANICA: CALORE & FORGIA", "MECCANICA: ECO & GELO", "MECCANICA: FASI LUNARI"};
    const char* relTxt[3] = {"Reliquia: Incudine Portatile", "Reliquia: Pendolo Spezzato", "Reliquia: Talismano Eclissi"};

    for (int i = 0; i < 3; ++i) {
        int bx = 18 + i * 204;
        int by = (i == titleFocus) ? 94 : 98;
        int bw = 196;
        int bh = 258;
        bool focused = (i == titleFocus);

        eng.drawOrnatePanel(bx, by, bw, bh, focused ? Pal::YELLOW : borders[i],
                            focused ? Pal::DARK_BLUE : Pal::PANEL_BG);
        if (focused) {
            eng.drawRect(bx - 1, by - 1, bw + 2, bh + 2, Pal::XBOX_A_COL);
        }

        eng.drawTextCentered(bx + bw / 2, by + 10,
                             Data::classArchetypeTitle(classes[i]),
                             focused ? Pal::YELLOW : borders[i], 1);

        Sprites::drawHeroPortrait(eng, classes[i], bx + (bw - 64) / 2, by + 26, 2);

        eng.drawTextCentered(bx + bw / 2, by + 102, mechTag[i], Pal::GOLD, 1);
        eng.drawTextCentered(bx + bw / 2, by + 116, Data::classSubtitle(classes[i]), Pal::WHITE, 1);
        eng.drawTextCentered(bx + bw / 2, by + 130, relTxt[i], Pal::GREEN, 1);
        drawTextWrapped(eng, bx + 12, by + 146, bw - 24, Data::classLore(classes[i]), Pal::LIGHT_GRAY);

        if (focused) {
            eng.drawPadBadge(bx + 42, by + 204, PAD_A, "Inizia Scalata", Pal::YELLOW);
        } else {
            eng.drawTextCentered(bx + bw / 2, by + 205, "Seleziona", Pal::GRAY, 1);
        }

        bool hovDeck = eng.mouseInRect(bx + 14, by + 226, 168, 22);
        eng.drawButton(bx + 14, by + 226, 168, 22, focused ? "(X) Vedi Mazzo Iniziale" : "Vedi Mazzo Iniziale",
                       hovDeck || focused, true, borders[i]);
    }

    // Barra comandi Xbox in fondo
    eng.fillRect(0, 368, Engine2D::VW, 32, 0xE80A0A12);
    eng.drawLine(0, 368, Engine2D::VW, 368, Pal::XBOX_A_COL);
    int lx = 26;
    lx = eng.drawPadBadge(lx, 380, PAD_LEFT, "Cambia Eroe");
    lx = eng.drawPadBadge(lx, 380, PAD_A, "Inizia", Pal::YELLOW);
    lx = eng.drawPadBadge(lx, 380, PAD_X, "Mazzo Iniziale", Pal::CYAN);
    lx = eng.drawPadBadge(lx, 380, PAD_Y, "Audio");
    eng.drawPadBadge(lx, 380, PAD_MENU, "Schermo Intero");
}

// ============================================================
// STORIA TRA GLI ATTI
// ============================================================

void Game2D::updateStory() {
    if (eng.navConfirm() || eng.wasKeyPressed(VK_SPACE) ||
        (eng.wasMouseClicked() && eng.mouseInRect(210, 326, 220, 30))) {
        Audio::playSfx(SFX_CLICK);
        snapMapFocus();
        state = GS_MAP;
        syncMusic();
    }
}

void Game2D::renderStory() {
    Sprites::drawBackground(eng, currentActBg());
    drawTopHud(false);

    eng.drawOrnatePanel(36, 48, 568, 324, Pal::GOLD, Pal::PANEL_BG);
    eng.drawTextCentered(320, 64, Data::actName(currentAct), Pal::GOLD, 2);

    Sprites::drawHeroPortrait(eng, player.classe, 66, 108, 2);
    Sprites::drawNpcPortrait(eng, NPC_KAEL, 510, 108, 2);

    eng.drawTextCentered(320, 104, "Cronaca della Guglia d'Eclissi", Pal::CYAN, 1);
    drawTextWrapped(eng, 154, 124, 330, Data::actStoryIntro(currentAct), Pal::CREAM);

    std::string classTip;
    if (player.classe == HC_FABBRO) {
        classTip = "Suggerimento Fabbro: accumula 3+ Calore per potenziare i tuoi Attacchi (+6 danni)!";
    } else if (player.classe == HC_TESSITRICE) {
        classTip = "Suggerimento Tessitrice: usa Eco per ridurre i costi e Gelo per smorzare i colpi nemici!";
    } else {
        classTip = "Suggerimento Lunare: alterna Luna Crescente (+Scudo) e Luna Rossa (+Danni)!";
    }
    eng.drawUndertaleBox(64, 246, 512, 46, Pal::CYAN, Pal::BLACK);
    drawTextWrapped(eng, 76, 258, 488, classTip, Pal::YELLOW);

    bool hov = eng.mouseInRect(210, 326, 220, 30) || eng.isPadMode();
    eng.drawButton(210, 326, 220, 30, "(A) Entra nella Mappa", hov, true, Pal::GOLD);
}

// ============================================================
// MAPPA RAMIFICATA CON CURSORE CONTROLLER XBOX
// ============================================================

void Game2D::enterRoom(RoomType rt) {
    ++floorsClearedTotal;
    if (rt == RT_COMBATTIMENTO) {
        startCombat(Data::pickEncounter(currentAct, actMap.currentFloor, false, false), false, false);
    } else if (rt == RT_MINIBOSS) {
        startCombat(Data::pickEncounter(currentAct, actMap.currentFloor, true, false), true, false);
    } else if (rt == RT_BOSS) {
        Audio::playSfx(SFX_BOSS_ROAR);
        eng.setRumble(0.65f, 0.85f, 0.35f);
        startCombat(Data::pickEncounter(currentAct, actMap.currentFloor, false, true), false, true);
    } else if (rt == RT_FALO) {
        openCampfire();
    } else if (rt == RT_MERCANTE) {
        openMerchant();
    } else if (rt == RT_EVENTO) {
        openRandomEvent();
    } else if (rt == RT_TESORO) {
        openTreasure(false, false);
    }
}

void Game2D::updateMap() {
    if (eng.wasKeyPressed('P') || eng.navSecondary() ||
        (eng.wasMouseClicked() && eng.mouseInRect(520, 336, 98, 24))) {
        if (!player.pozioni.empty()) {
            Audio::playSfx(SFX_CLICK);
            potionFocus = 0;
            returnState = GS_MAP;
            state = GS_POTIONS;
            return;
        }
    }

    int targetFloor = actMap.currentFloor + 1;
    if (targetFloor >= ActMap::FLOORS) return;

    std::vector<int> reachableCols;
    const std::vector<MapNode>& nextLayer = actMap.layers[targetFloor];
    for (size_t c = 0; c < nextLayer.size(); ++c) {
        if (Map2D::isNodeReachable(actMap, targetFloor, static_cast<int>(c))) {
            reachableCols.push_back(static_cast<int>(c));
        }
    }
    if (reachableCols.empty()) return;

    // Assicura che mapFocusCol punti a un nodo raggiungibile
    int curIdx = 0;
    bool found = false;
    for (size_t i = 0; i < reachableCols.size(); ++i) {
        if (reachableCols[i] == mapFocusCol) {
            curIdx = static_cast<int>(i);
            found = true;
            break;
        }
    }
    if (!found) {
        mapFocusCol = reachableCols[0];
        curIdx = 0;
    }

    if (eng.navUp() || eng.navLeft()) {
        curIdx = (curIdx + static_cast<int>(reachableCols.size()) - 1) % static_cast<int>(reachableCols.size());
        mapFocusCol = reachableCols[static_cast<size_t>(curIdx)];
        Audio::playSfx(SFX_CLICK);
    }
    if (eng.navDown() || eng.navRight()) {
        curIdx = (curIdx + 1) % static_cast<int>(reachableCols.size());
        mapFocusCol = reachableCols[static_cast<size_t>(curIdx)];
        Audio::playSfx(SFX_CLICK);
    }

    if (eng.navConfirm()) {
        Audio::playSfx(SFX_CLICK);
        eng.setRumble(0.15f, 0.25f, 0.08f);
        actMap.currentFloor = targetFloor;
        actMap.currentCol = mapFocusCol;
        actMap.layers[targetFloor][static_cast<size_t>(mapFocusCol)].visited = true;
        enterRoom(actMap.layers[targetFloor][static_cast<size_t>(mapFocusCol)].tipo);
        return;
    }

    for (size_t c = 0; c < nextLayer.size(); ++c) {
        if (!Map2D::isNodeReachable(actMap, targetFloor, static_cast<int>(c))) continue;
        int n = static_cast<int>(nextLayer.size());
        int nx = 46 + targetFloor * 59;
        int ny = (n == 1) ? 168 : ((n == 2) ? (116 + static_cast<int>(c) * 104) : (92 + static_cast<int>(c) * 76));

        if (!eng.isPadMode() && eng.mouseInRect(nx - 16, ny - 16, 32, 32)) {
            mapFocusCol = static_cast<int>(c);
        }
        bool clicked = eng.wasMouseClicked() && eng.mouseInRect(nx - 16, ny - 16, 32, 32);
        bool keyPick = eng.wasKeyPressed('1' + static_cast<int>(c));
        if (clicked || keyPick) {
            Audio::playSfx(SFX_CLICK);
            actMap.currentFloor = targetFloor;
            actMap.currentCol = static_cast<int>(c);
            actMap.layers[targetFloor][c].visited = true;
            enterRoom(actMap.layers[targetFloor][c].tipo);
            return;
        }
    }
}

void Game2D::renderMap() {
    Sprites::drawBackground(eng, currentActBg());
    drawTopHud(false);

    eng.drawOrnatePanel(12, 36, 616, 266, Pal::STONE, 0xCC0D0C14);
    eng.drawTextCentered(320, 46, Data::actName(currentAct) + " - Scegli il prossimo nodo con D-Pad e (A)", Pal::GOLD, 1);

    int nodeX[ActMap::FLOORS][3];
    int nodeY[ActMap::FLOORS][3];
    for (int f = 0; f < ActMap::FLOORS; ++f) {
        int n = static_cast<int>(actMap.layers[f].size());
        for (int c = 0; c < n; ++c) {
            nodeX[f][c] = 46 + f * 59;
            nodeY[f][c] = (n == 1) ? 168 : ((n == 2) ? (116 + c * 104) : (92 + c * 76));
        }
    }

    for (int f = 0; f < ActMap::FLOORS - 1; ++f) {
        int n = static_cast<int>(actMap.layers[f].size());
        for (int c = 0; c < n; ++c) {
            const MapNode& nd = actMap.layers[f][static_cast<size_t>(c)];
            for (size_t k = 0; k < nd.nextCols.size(); ++k) {
                int nc = nd.nextCols[k];
                unsigned int lineCol = Pal::GRAY;
                if (f == actMap.currentFloor && c == actMap.currentCol) {
                    lineCol = (nc == mapFocusCol) ? Pal::XBOX_A_COL : Pal::GOLD;
                } else if (nd.visited && actMap.layers[f + 1][static_cast<size_t>(nc)].visited) {
                    lineCol = Pal::CYAN;
                }
                eng.drawLine(nodeX[f][c], nodeY[f][c], nodeX[f + 1][nc], nodeY[f + 1][nc], lineCol);
            }
        }
    }

    int targetFloor = actMap.currentFloor + 1;
    std::string hoverInfo = "Usa Su/Giu per scegliere il percorso e premi (A) per entrare.";
    for (int f = 0; f < ActMap::FLOORS; ++f) {
        eng.drawTextCentered(46 + f * 59, 274, "P" + Data::intToStr(f + 1),
                             (f == targetFloor) ? Pal::YELLOW : Pal::GRAY, 1);
        int n = static_cast<int>(actMap.layers[f].size());
        for (int c = 0; c < n; ++c) {
            const MapNode& nd = actMap.layers[f][static_cast<size_t>(c)];
            bool reach = Map2D::isNodeReachable(actMap, f, c);
            bool padSel = (f == targetFloor && c == mapFocusCol && reach);
            int nx = nodeX[f][c];
            int ny = nodeY[f][c];
            bool hov = eng.mouseInRect(nx - 15, ny - 15, 30, 30);

            if (reach) {
                int pulse = (static_cast<int>(eng.getTime() * 5.0f) % 2 == 0) ? 16 : 14;
                eng.drawCircle(nx, ny, pulse, padSel ? Pal::XBOX_A_COL : Pal::YELLOW);
            }
            if (padSel) {
                eng.drawRect(nx - 19, ny - 19, 38, 38, Pal::WHITE);
                eng.drawRect(nx - 18, ny - 18, 36, 36, Pal::XBOX_A_COL);
                hoverInfo = "SELEZIONATO -> Piano " + Data::intToStr(f + 1) + ": " + roomTypeName(nd.tipo);
            }
            if (f == actMap.currentFloor && c == actMap.currentCol) {
                eng.drawCircle(nx, ny, 15, Pal::CYAN);
            }
            Sprites::drawMapNodeIcon(eng, nd.tipo, nx, ny, reach || hov || padSel, nd.visited);

            if (hov) {
                hoverInfo = "Piano " + Data::intToStr(f + 1) + ": " + roomTypeName(nd.tipo);
            }
        }
    }

    eng.drawOrnatePanel(12, 308, 616, 86, Pal::WHITE, Pal::PANEL_BG);
    Sprites::drawHeroPortrait(eng, player.classe, 24, 320, 2);

    eng.drawText(98, 316, hoverInfo, Pal::YELLOW, 1);

    std::string relStr = "Reliquie (" + Data::intToStr(static_cast<int>(player.reliquie.size())) + "): ";
    for (size_t i = 0; i < player.reliquie.size(); ++i) {
        relStr += player.reliquie[i].nome + (i + 1 < player.reliquie.size() ? ", " : "");
    }
    eng.drawText(98, 333, relStr, Pal::GOLD, 1);

    std::string potStr = "Pozioni (" + Data::intToStr(static_cast<int>(player.pozioni.size())) + "/" +
                         Data::intToStr(player.maxPozioni) + "): ";
    if (player.pozioni.empty()) potStr += "nessuna";
    for (size_t i = 0; i < player.pozioni.size(); ++i) {
        potStr += player.pozioni[i].nome + (i + 1 < player.pozioni.size() ? ", " : "");
    }
    eng.drawText(98, 349, potStr, Pal::GREEN, 1);

    int lx = 98;
    lx = eng.drawPadBadge(lx, 372, PAD_UP, "Scegli Nodo");
    lx = eng.drawPadBadge(lx, 372, PAD_A, "Entra", Pal::YELLOW);
    lx = eng.drawPadBadge(lx, 372, PAD_Y, "Pozioni", Pal::GREEN);
    eng.drawPadBadge(lx, 372, PAD_VIEW, "Mazzo", Pal::CYAN);

    bool hovP = eng.mouseInRect(520, 336, 98, 24);
    eng.drawButton(520, 336, 98, 24, "(Y) Pozioni", hovP, !player.pozioni.empty(), Pal::GREEN);
}

// ============================================================
// COMBATTIMENTO CON CONTROLLI CONSOLE XBOX COMPLETI
// ============================================================

void Game2D::startCombat(const std::vector<EnemyKind>& kinds, bool miniboss, bool boss) {
    isMinibossFight = miniboss;
    isBossFight = boss;
    player.resetCombatStates();

    if (player.hasRelic(RID_PIETRA_AMBRA)) player.scudo += 7;
    if (player.hasRelic(RID_SCUDO_SPECCHIO)) player.scudo += 12;
    if (player.hasRelic(RID_ZANNA_LUPO)) player.forza += 2;
    if (player.hasRelic(RID_PRISMA_VETRO)) player.destrezza += 2;
    if (player.hasRelic(RID_CORONA_CENERE)) player.energiaMax = 4;
    else player.energiaMax = 3;

    enemies.clear();
    for (size_t i = 0; i < kinds.size(); ++i) {
        enemies.push_back(Data::makeEnemy(kinds[i]));
    }

    drawPile = player.mazzo;
    shuffleCards(drawPile);
    hand.clear();
    discardPile.clear();
    exhaustPile.clear();
    floatTexts.clear();

    turnNumber = 0;
    selectedTarget = 0;
    handFocus = 0;
    heroFlashTimer = 0.0f;
    heroLunge = 0.0f;
    combatLog = boss ? "SCONTRO CON IL BOSS! Prepara la tua strategia!"
                     : (miniboss ? "Un temibile Miniboss ti sbarra il cammino!" : "Inizia il combattimento!");

    startPlayerTurn();
    state = GS_COMBAT;
    syncMusic();
}

void Game2D::startPlayerTurn() {
    ++turnNumber;
    player.scudo = 0;
    player.attacchiGiocatiTurno = 0;

    if (player.veleno > 0) {
        player.pv = std::max(0, player.pv - player.veleno);
        spawnFloat(90.0f, 96.0f, "-" + Data::intToStr(player.veleno) + " VEL", Pal::GREEN);
        --player.veleno;
        if (player.pv <= 0) {
            state = GS_DEFEAT;
            return;
        }
    }

    if (turnNumber > 1 && player.hasRelic(RID_PENDOLO_SPEZZATO) && player.carteGiocateScorsoTurno > 0) {
        player.scudo += player.carteGiocateScorsoTurno;
        spawnFloat(90.0f, 108.0f, "+" + Data::intToStr(player.carteGiocateScorsoTurno) + " SCUDO", Pal::CYAN);
    }
    player.carteGiocateScorsoTurno = 0;

    if (player.calorePerTurno > 0) player.calore += player.calorePerTurno;
    if (player.forzaOgniTurno > 0) player.forza += player.forzaOgniTurno;
    if (player.classe == HC_TESSITRICE && player.forgiaEterna) {
        player.ecoCariche += 1;
    }
    if (player.spiritoAstrale) {
        if (player.faseLunare == MP_CRESCENTE) player.scudo += 4;
        else player.forza += 2;
    }

    energy = player.energiaMax;
    if (turnNumber == 1 && player.hasRelic(RID_LANTERNA_ANTICA)) {
        energy += 1;
    }

    if (player.hasRelic(RID_CLESSIDRA_FERRO)) {
        for (size_t i = 0; i < enemies.size(); ++i) {
            int rem = 3 - std::min(enemies[i].scudo, 3);
            enemies[i].scudo = std::max(0, enemies[i].scudo - 3);
            enemies[i].pv = std::max(0, enemies[i].pv - rem);
            enemies[i].flashTimer = 0.16f;
            spawnFloat(390.0f + static_cast<float>(i * 120), 90.0f, "-3", Pal::ORANGE);
        }
        for (int i = static_cast<int>(enemies.size()) - 1; i >= 0; --i) {
            if (enemies[static_cast<size_t>(i)].pv <= 0) {
                ++enemiesDefeated;
                enemies.erase(enemies.begin() + i);
            }
        }
        if (enemies.empty()) {
            endCombatVictory();
            return;
        }
    }

    int toDraw = 5;
    if (turnNumber == 1) {
        if (player.hasRelic(RID_BORSA_VIAGGIO)) toDraw += 2;
        if (player.hasRelic(RID_PENDOLO_SPEZZATO)) toDraw += 1;
    }
    drawCardsFromPiles(toDraw, drawPile, hand, discardPile);
    handFocus = 0;
}

void Game2D::playCard(int handIdx) {
    if (handIdx < 0 || handIdx >= static_cast<int>(hand.size())) return;
    Card c = hand[static_cast<size_t>(handIdx)];
    if (!c.giocabile) {
        combatLog = "Non puoi giocare '" + c.nome + "'!";
        eng.setRumble(0.15f, 0.0f, 0.07f);
        return;
    }
    int realCost = effectiveCardCost(c, player);
    if (energy < realCost) {
        combatLog = "Energia insufficiente per " + c.nome + "!";
        eng.setRumble(0.15f, 0.0f, 0.07f);
        return;
    }
    if (selectedTarget < 0 || selectedTarget >= static_cast<int>(enemies.size())) {
        selectedTarget = 0;
    }

    if (player.ecoCariche > 0 && c.costo > 0) {
        --player.ecoCariche;
    }
    energy -= realCost;
    hand.erase(hand.begin() + handIdx);
    if (handFocus >= static_cast<int>(hand.size()) && handFocus > 0) {
        handFocus = static_cast<int>(hand.size()) - 1;
    }
    ++cardsPlayedTotal;
    ++player.carteGiocateScorsoTurno;

    if (c.autoDanno > 0) {
        player.pv = std::max(0, player.pv - c.autoDanno);
        heroFlashTimer = 0.2f;
        spawnFloat(90.0f, 100.0f, "-" + Data::intToStr(c.autoDanno), Pal::RED);
        if (player.pv <= 0) {
            state = GS_DEFEAT;
            return;
        }
    }

    if (c.energia > 0) {
        energy += c.energia;
        spawnFloat(90.0f, 80.0f, "+" + Data::intToStr(c.energia) + "E", Pal::YELLOW);
    }

    if (c.tipo == CT_ATTACCO) {
        heroLunge = 16.0f;
        eng.setShake(3);
        Audio::playSfx(SFX_HIT);
        int totalHpDmg = 0;
        bool consumedHeat = (player.classe == HC_FABBRO && player.calore >= 3);
        eng.setRumble(consumedHeat ? 0.65f : 0.28f, consumedHeat ? 0.80f : 0.40f, consumedHeat ? 0.20f : 0.11f);

        if (c.bersaglio == TT_NEMICO_SINGOLO) {
            Enemy& target = enemies[static_cast<size_t>(selectedTarget)];
            int ex = (enemies.size() == 1) ? 430 : (320 + selectedTarget * 170);
            int sumDmg = 0;
            for (int h = 0; h < c.colpi; ++h) {
                int d = calcPlayerDmg(c, player, target);
                int blk = std::min(target.scudo, d);
                target.scudo -= blk;
                int hpLoss = d - blk;
                target.pv = std::max(0, target.pv - hpLoss);
                totalHpDmg += hpLoss;
                sumDmg += d;
                if (target.enrage && hpLoss > 0) target.forza += 1;
            }
            target.flashTimer = 0.22f;
            spawnFloat(static_cast<float>(ex), 88.0f, "-" + Data::intToStr(sumDmg), Pal::RED);
            if (c.vulnerabile > 0) target.vulnerabile += c.vulnerabile;
            if (c.veleno > 0) target.veleno += c.veleno;
            if (c.gelo > 0) target.gelo += c.gelo;

            if (target.spine > 0) {
                int th = target.spine;
                int blk = std::min(player.scudo, th);
                player.scudo -= blk;
                int hpL = th - blk;
                player.pv = std::max(0, player.pv - hpL);
                if (hpL > 0) spawnFloat(90.0f, 100.0f, "-" + Data::intToStr(hpL) + " SPINE", Pal::MAGENTA);
            }
            combatLog = "Giochi " + c.nome + " su " + target.nome + " (" + Data::intToStr(sumDmg) + " danni)!";
        } else if (c.bersaglio == TT_TUTTI_NEMICI) {
            for (size_t e = 0; e < enemies.size(); ++e) {
                int ex = (enemies.size() == 1) ? 430 : (320 + static_cast<int>(e) * 170);
                int sumDmg = 0;
                for (int h = 0; h < c.colpi; ++h) {
                    int d = calcPlayerDmg(c, player, enemies[e]);
                    int blk = std::min(enemies[e].scudo, d);
                    enemies[e].scudo -= blk;
                    int hpLoss = d - blk;
                    enemies[e].pv = std::max(0, enemies[e].pv - hpLoss);
                    totalHpDmg += hpLoss;
                    sumDmg += d;
                    if (enemies[e].enrage && hpLoss > 0) enemies[e].forza += 1;
                }
                enemies[e].flashTimer = 0.22f;
                if (c.gelo > 0) enemies[e].gelo += c.gelo;
                spawnFloat(static_cast<float>(ex), 88.0f, "-" + Data::intToStr(sumDmg), Pal::RED);
            }
            combatLog = "Giochi " + c.nome + " su TUTTI i nemici!";
        }

        if (consumedHeat) {
            player.calore -= 3;
            spawnFloat(90.0f, 70.0f, "FIAMMA!", Pal::ORANGE);
        }
        if (c.id == CID_COLPO_FUSIONE) {
            player.calore = 0;
        }

        ++player.attacchiGiocatiTurno;
        if (player.hasRelic(RID_INCUDINE_PORTATILE) && (player.attacchiGiocatiTurno % 3 == 0)) {
            player.scudo += 4;
            player.calore += 1;
            spawnFloat(90.0f, 110.0f, "INCUDINE!", Pal::ORANGE);
        }

        if (c.id == CID_MORSO_ECLISSI && player.faseLunare == MP_ROSSA) {
            int before = player.pv;
            player.pv = std::min(player.pvMax, player.pv + c.cura);
            spawnFloat(90.0f, 88.0f, "+" + Data::intToStr(player.pv - before) + " PV", Pal::GREEN);
        } else if (c.id == CID_VAMPIRO && totalHpDmg > 0) {
            int healAmt = std::min(c.cura, totalHpDmg);
            int before = player.pv;
            player.pv = std::min(player.pvMax, player.pv + healAmt);
            spawnFloat(90.0f, 88.0f, "+" + Data::intToStr(player.pv - before) + " PV", Pal::GREEN);
        }
    } else {
        Audio::playSfx((c.scudo > 0) ? SFX_SHIELD : SFX_CARD);
        eng.setRumble(0.10f, 0.18f, 0.06f);
    }

    if (c.tipo != CT_POTERE && c.scudo > 0) {
        int gain = c.scudo + player.destrezza;
        if (player.classe == HC_LUNARE && player.faseLunare == MP_CRESCENTE) gain += 2;
        if (c.id == CID_SCUDO_INCANDESCENTE && player.calore >= 2) {
            player.calore -= 2;
            gain += 6;
        }
        if (gain < 0) gain = 0;
        player.scudo += gain;
        spawnFloat(90.0f, 96.0f, "+" + Data::intToStr(gain) + " SCUDO", Pal::CYAN);
        if (c.tipo != CT_ATTACCO) combatLog = "Giochi " + c.nome + " (+" + Data::intToStr(gain) + " Scudo).";
    }

    if (c.id == CID_PREGHIERA_LUNARE && player.faseLunare == MP_CRESCENTE) {
        int before = player.pv;
        player.pv = std::min(player.pvMax, player.pv + c.cura);
        spawnFloat(90.0f, 80.0f, "+" + Data::intToStr(player.pv - before) + " PV", Pal::GREEN);
    } else if (c.id == CID_MAREA_CRESCENTE) {
        int before = player.pv;
        player.pv = std::min(player.pvMax, player.pv + c.cura);
        spawnFloat(90.0f, 80.0f, "+" + Data::intToStr(player.pv - before) + " PV", Pal::GREEN);
    }

    if (c.tipo != CT_POTERE && c.forza > 0) {
        player.forza += c.forza;
        spawnFloat(90.0f, 75.0f, "+" + Data::intToStr(c.forza) + " FORZA", Pal::YELLOW);
    }
    if (c.destrezza > 0) player.destrezza += c.destrezza;
    if (c.calore > 0 && c.tipo != CT_POTERE) player.calore += c.calore;
    if (c.eco > 0) player.ecoCariche += c.eco;
    if (c.gelo > 0 && c.tipo != CT_ATTACCO && c.bersaglio == TT_NEMICO_SINGOLO) {
        enemies[static_cast<size_t>(selectedTarget)].gelo += c.gelo;
    }
    if (c.debole > 0 && c.bersaglio == TT_TUTTI_NEMICI) {
        for (size_t e = 0; e < enemies.size(); ++e) enemies[e].debole += c.debole;
    }

    if (c.cambiaLuna > 0) {
        MoonPhase old = player.faseLunare;
        if (c.cambiaLuna == 1) player.faseLunare = (old == MP_CRESCENTE) ? MP_ROSSA : MP_CRESCENTE;
        else if (c.cambiaLuna == 2) player.faseLunare = MP_ROSSA;
        else player.faseLunare = MP_CRESCENTE;

        if (player.faseLunare != old && player.hasRelic(RID_TALISMANO_ECLISSI)) {
            if (player.faseLunare == MP_ROSSA) {
                for (size_t e = 0; e < enemies.size(); ++e) {
                    int rem = 4 - std::min(enemies[e].scudo, 4);
                    enemies[e].scudo = std::max(0, enemies[e].scudo - 4);
                    enemies[e].pv = std::max(0, enemies[e].pv - rem);
                    enemies[e].flashTimer = 0.15f;
                }
                spawnFloat(360.0f, 70.0f, "ECLISSI -4!", Pal::RED);
            } else {
                player.scudo += 4;
                spawnFloat(90.0f, 112.0f, "+4 SCUDO", Pal::CYAN);
            }
        }
    }

    if (c.tipo == CT_POTERE) {
        if (c.id == CID_FORGIA_ETERNA) {
            player.calorePerTurno += c.calore;
            player.scudoFineTurno += c.scudo;
        } else if (c.id == CID_CUORE_VULCANICO) {
            player.forgiaEterna = true;
        } else if (c.id == CID_DISTORSIONE) {
            player.forgiaEterna = true;
        } else if (c.id == CID_BENEDIZIONE_NOTTE) {
            player.spiritoAstrale = true;
        }
        combatLog = "Attivi il Potere: " + c.nome + "!";
    }

    if (c.pesca > 0) {
        drawCardsFromPiles(c.pesca, drawPile, hand, discardPile);
    }

    if (c.esaurisci) exhaustPile.push_back(c);
    else if (c.tipo != CT_POTERE) discardPile.push_back(c);

    for (int i = static_cast<int>(enemies.size()) - 1; i >= 0; --i) {
        if (enemies[static_cast<size_t>(i)].pv <= 0) {
            ++enemiesDefeated;
            enemies.erase(enemies.begin() + i);
        }
    }
    if (selectedTarget >= static_cast<int>(enemies.size())) selectedTarget = 0;

    if (player.pv <= 0) {
        state = GS_DEFEAT;
        return;
    }
    if (enemies.empty()) {
        endCombatVictory();
    }
}

void Game2D::executeEnemyTurn() {
    if (player.scudoFineTurno > 0) player.scudo += player.scudoFineTurno;

    for (size_t i = 0; i < hand.size(); ++i) {
        if (hand[i].id == CID_BRUCIATURA) {
            int blk = std::min(player.scudo, 2);
            player.scudo -= blk;
            player.pv = std::max(0, player.pv - (2 - blk));
            spawnFloat(90.0f, 100.0f, "-2 BRUC", Pal::ORANGE);
        }
    }
    while (!hand.empty()) {
        discardPile.push_back(hand.back());
        hand.pop_back();
    }
    if (player.pv <= 0) {
        state = GS_DEFEAT;
        return;
    }

    for (int i = 0; i < static_cast<int>(enemies.size()); ++i) {
        Enemy& e = enemies[static_cast<size_t>(i)];
        e.scudo = 0;

        if (e.veleno > 0) {
            int pDmg = e.veleno;
            e.pv = std::max(0, e.pv - pDmg);
            e.veleno -= 1;
            int ex = (enemies.size() == 1) ? 430 : (320 + i * 170);
            spawnFloat(static_cast<float>(ex), 80.0f, "-" + Data::intToStr(pDmg) + " VEL", Pal::GREEN);
            if (e.pv <= 0) {
                ++enemiesDefeated;
                enemies.erase(enemies.begin() + i);
                --i;
                continue;
            }
        }

        const EnemyIntent& in = e.intento;
        if (in.tipo == IT_ATTACCO || in.tipo == IT_ATTACCO_DIFESA ||
            in.tipo == IT_ATTACCO_DEBUFF || in.tipo == IT_DEBUFF_STATO ||
            in.tipo == IT_CARICA_PESANTE) {
            e.lungeOffset = -14.0f;
            int totalTaken = 0;
            for (int h = 0; h < in.colpi; ++h) {
                int d = calcEnemyDmg(e, player);
                int blk = std::min(player.scudo, d);
                player.scudo -= blk;
                int hpLoss = d - blk;
                player.pv = std::max(0, player.pv - hpLoss);
                totalTaken += hpLoss;
            }
            if (totalTaken > 0) {
                heroFlashTimer = 0.25f;
                eng.setShake(4);
                eng.setRumble(0.55f, 0.55f, 0.16f);
                Audio::playSfx(SFX_HIT);
                spawnFloat(90.0f, 92.0f, "-" + Data::intToStr(totalTaken), Pal::RED);
            } else {
                Audio::playSfx(SFX_SHIELD);
                spawnFloat(90.0f, 92.0f, "BLOCCATO!", Pal::CYAN);
            }
        }
        if (player.pv <= 0) {
            state = GS_DEFEAT;
            return;
        }

        if (in.scudo > 0) e.scudo += in.scudo;
        if (in.forzaBuff > 0) e.forza += in.forzaBuff;
        if (in.spineBuff > 0) e.spine += in.spineBuff;
        if (in.curaAmt > 0) e.pv = std::min(e.pvMax, e.pv + in.curaAmt);
        if (e.rigenerazione > 0) e.pv = std::min(e.pvMax, e.pv + e.rigenerazione);

        if (in.deboleApplica > 0) player.debole += in.deboleApplica;
        if (in.vulnerabileApplica > 0) player.vulnerabile += in.vulnerabileApplica;
        if (in.velenoApplica > 0) player.veleno += in.velenoApplica;
        for (int w = 0; w < in.feriteAggiunte; ++w) discardPile.push_back(Data::makeCard(CID_FERITA));
        for (int b = 0; b < in.bruciatureAggiunte; ++b) discardPile.push_back(Data::makeCard(CID_BRUCIATURA));

        e.turno += 1;
        Data::rollEnemyIntent(e);
    }

    if (enemies.empty()) {
        endCombatVictory();
        return;
    }

    if (player.vulnerabile > 0) --player.vulnerabile;
    if (player.debole > 0) --player.debole;
    for (size_t i = 0; i < enemies.size(); ++i) {
        if (enemies[i].vulnerabile > 0) --enemies[i].vulnerabile;
        if (enemies[i].debole > 0) --enemies[i].debole;
        if (enemies[i].gelo > 0) --enemies[i].gelo;
    }

    combatLog = "Turno " + Data::intToStr(turnNumber + 1) + ": osserva gli intenti nemici!";
    startPlayerTurn();
}

void Game2D::endCombatVictory() {
    if (player.hasRelic(RID_CUORE_STELLA)) {
        player.pv = std::min(player.pvMax, player.pv + 8);
    }

    rewardGold = isBossFight ? 95 : (isMinibossFight ? (40 + std::rand() % 14) : (20 + std::rand() % 12));
    if (player.hasRelic(RID_AMULETO_ORO)) rewardGold = (rewardGold * 135) / 100;
    player.oro += rewardGold;
    rewardExtraMsg.clear();

    if (!isBossFight && !isMinibossFight && (std::rand() % 100) < 40 &&
        static_cast<int>(player.pozioni.size()) < player.maxPozioni) {
        Potion pot = Data::randomPotion();
        player.pozioni.push_back(pot);
        rewardExtraMsg = "Pozione trovata: " + pot.nome + "!";
    }

    if (isBossFight || isMinibossFight) {
        openTreasure(isMinibossFight, isBossFight);
        return;
    }

    rewardCards.clear();
    std::vector<CardId> pool = Data::getRewardCardPool(player.classe);
    shuffleCardIds(pool);
    for (int i = 0; i < 3 && i < static_cast<int>(pool.size()); ++i) {
        bool upg = (std::rand() % 100) < (12 + currentAct * 8);
        rewardCards.push_back(Data::makeCard(pool[static_cast<size_t>(i)], upg));
    }
    rewardFocus = 0;
    Audio::playSfx(SFX_COIN);
    state = GS_REWARD;
}

void Game2D::usePotion(int idx) {
    if (idx < 0 || idx >= static_cast<int>(player.pozioni.size())) return;
    Potion pot = player.pozioni[static_cast<size_t>(idx)];
    if (returnState == GS_MAP && pot.id != PID_CURA) return;
    player.pozioni.erase(player.pozioni.begin() + idx);
    eng.setRumble(0.20f, 0.35f, 0.12f);

    if (pot.id == PID_CURA) {
        player.pv = std::min(player.pvMax, player.pv + 22);
        Audio::playSfx(SFX_HEAL);
        if (returnState == GS_COMBAT) spawnFloat(90.0f, 92.0f, "+22 PV", Pal::GREEN);
    } else if (pot.id == PID_FORZA) {
        player.forza += 3;
        Audio::playSfx(SFX_CARD);
        spawnFloat(90.0f, 92.0f, "+3 FORZA", Pal::YELLOW);
    } else if (pot.id == PID_SCUDO) {
        player.scudo += 16;
        Audio::playSfx(SFX_SHIELD);
        spawnFloat(90.0f, 92.0f, "+16 SCUDO", Pal::CYAN);
    } else if (pot.id == PID_ENERGIA) {
        energy += 2;
        Audio::playSfx(SFX_CARD);
        spawnFloat(90.0f, 92.0f, "+2 ENERGIA", Pal::YELLOW);
    } else if (pot.id == PID_ESPLOSIVA) {
        eng.setShake(5);
        eng.setRumble(0.70f, 0.85f, 0.22f);
        Audio::playSfx(SFX_HIT);
        for (size_t i = 0; i < enemies.size(); ++i) {
            int blk = std::min(enemies[i].scudo, 18);
            enemies[i].scudo -= blk;
            enemies[i].pv = std::max(0, enemies[i].pv - (18 - blk));
            enemies[i].flashTimer = 0.25f;
        }
        for (int i = static_cast<int>(enemies.size()) - 1; i >= 0; --i) {
            if (enemies[static_cast<size_t>(i)].pv <= 0) {
                ++enemiesDefeated;
                enemies.erase(enemies.begin() + i);
            }
        }
        if (enemies.empty()) {
            endCombatVictory();
            return;
        }
    }
    state = returnState;
}

void Game2D::spawnFloat(float x, float y, const std::string& txt, unsigned int col) {
    FloatingText ft;
    ft.x = x;
    ft.y = y;
    ft.vy = -24.0f;
    ft.timer = 1.0f;
    ft.color = col;
    ft.text = txt;
    floatTexts.push_back(ft);
}

void Game2D::updateCombat(float dt) {
    if (heroFlashTimer > 0.0f) heroFlashTimer = std::max(0.0f, heroFlashTimer - dt);
    if (heroLunge > 0.0f) heroLunge = std::max(0.0f, heroLunge - 70.0f * dt);
    for (size_t i = 0; i < enemies.size(); ++i) {
        if (enemies[i].flashTimer > 0.0f) enemies[i].flashTimer = std::max(0.0f, enemies[i].flashTimer - dt);
        if (enemies[i].lungeOffset < 0.0f) enemies[i].lungeOffset = std::min(0.0f, enemies[i].lungeOffset + 55.0f * dt);
    }
    for (int i = static_cast<int>(floatTexts.size()) - 1; i >= 0; --i) {
        floatTexts[static_cast<size_t>(i)].y += floatTexts[static_cast<size_t>(i)].vy * dt;
        floatTexts[static_cast<size_t>(i)].timer -= dt;
        if (floatTexts[static_cast<size_t>(i)].timer <= 0.0f) {
            floatTexts.erase(floatTexts.begin() + i);
        }
    }

    // Cambio bersaglio nemico con LB / RB / TAB / Su
    if (enemies.size() > 1) {
        if (eng.wasKeyPressed(VK_TAB) || eng.wasPadPressed(PAD_RB) || eng.navUp()) {
            selectedTarget = (selectedTarget + 1) % static_cast<int>(enemies.size());
            Audio::playSfx(SFX_CLICK);
        }
        if (eng.wasPadPressed(PAD_LB)) {
            selectedTarget = (selectedTarget + static_cast<int>(enemies.size()) - 1) % static_cast<int>(enemies.size());
            Audio::playSfx(SFX_CLICK);
        }
        if (eng.wasMouseClicked()) {
            for (size_t i = 0; i < enemies.size(); ++i) {
                int ex = 300 + static_cast<int>(i) * 165;
                if (eng.mouseInRect(ex - 10, 44, 120, 150)) {
                    selectedTarget = static_cast<int>(i);
                }
            }
        }
    }

    // Fine turno con (Y) / 0 / SPAZIO
    if (eng.navSecondary() || eng.wasKeyPressed('0') || eng.wasKeyPressed(VK_SPACE) ||
        (eng.wasMouseClicked() && eng.mouseInRect(534, 224, 96, 24))) {
        Audio::playSfx(SFX_CLICK);
        executeEnemyTurn();
        return;
    }

    // Pozioni con D-Pad Giu' / (B) / P
    if (eng.wasKeyPressed('P') || eng.navDown() || eng.wasPadPressed(PAD_B) ||
        (eng.wasMouseClicked() && eng.mouseInRect(448, 224, 82, 24))) {
        if (!player.pozioni.empty()) {
            Audio::playSfx(SFX_CLICK);
            potionFocus = 0;
            returnState = GS_COMBAT;
            state = GS_POTIONS;
            return;
        }
    }

    if (eng.wasKeyPressed('D') || (eng.wasMouseClicked() && eng.mouseInRect(344, 224, 48, 24))) {
        openDeckView(&drawPile, "PILA DI PESCA (LB/RB cambia pila)", GS_COMBAT);
        return;
    }
    if (eng.wasKeyPressed('S') || (eng.wasMouseClicked() && eng.mouseInRect(396, 224, 48, 24))) {
        openDeckView(&discardPile, "PILA DEGLI SCARTI (LB/RB cambia pila)", GS_COMBAT);
        return;
    }

    // Navigazione carte in mano con D-Pad Sinistra / Destra
    if (!hand.empty()) {
        int n = static_cast<int>(hand.size());
        if (handFocus >= n) handFocus = n - 1;
        if (handFocus < 0) handFocus = 0;

        if (eng.navLeft()) {
            handFocus = (handFocus + n - 1) % n;
            Audio::playSfx(SFX_CLICK);
        }
        if (eng.navRight()) {
            handFocus = (handFocus + 1) % n;
            Audio::playSfx(SFX_CLICK);
        }
        if (eng.navInspect()) {
            openCardInspector(hand[static_cast<size_t>(handFocus)], GS_COMBAT);
            return;
        }
        if (eng.navConfirm()) {
            playCard(handFocus);
            return;
        }
    }

    for (int k = 0; k < static_cast<int>(hand.size()) && k < 8; ++k) {
        if (eng.wasKeyPressed('1' + k)) {
            handFocus = k;
            playCard(k);
            return;
        }
    }

    if (!hand.empty()) {
        int n = static_cast<int>(hand.size());
        int cardW = (n <= 5) ? 114 : std::max(70, (612 - (n - 1) * 4) / n);
        int gap = (n <= 5) ? 6 : 4;
        int totalW = n * cardW + (n - 1) * gap;
        int startX = (Engine2D::VW - totalW) / 2;
        for (int i = 0; i < n; ++i) {
            int cx = startX + i * (cardW + gap);
            if (!eng.isPadMode() && eng.mouseInRect(cx, 250, cardW, 140)) {
                handFocus = i;
                if (eng.wasRightClicked()) {
                    openCardInspector(hand[static_cast<size_t>(i)], GS_COMBAT);
                    return;
                }
                if (eng.wasMouseClicked()) {
                    playCard(i);
                    return;
                }
            }
        }
    }
}

void Game2D::renderCombat() {
    Sprites::drawBackground(eng, currentActBg());
    drawTopHud(true);

    eng.drawOrnatePanel(10, 34, 620, 184, isBossFight ? Pal::RED : Pal::WHITE, 0xB80B0A12);

    if (player.classe == HC_FABBRO) {
        Sprites::drawStatusIcon(eng, SI_HEAT, 22, 44);
        eng.drawText(36, 46, "CALORE: " + Data::intToStr(player.calore) + " (3+ = +danni)", Pal::ORANGE, 1);
    } else if (player.classe == HC_TESSITRICE) {
        Sprites::drawStatusIcon(eng, SI_ECHO, 22, 44);
        eng.drawText(36, 46, "ECO: " + Data::intToStr(player.ecoCariche) + " (prossima carta -1E)", Pal::CYAN, 1);
    } else {
        bool isRed = (player.faseLunare == MP_ROSSA);
        Sprites::drawStatusIcon(eng, isRed ? SI_MOON_RED : SI_MOON_CRESCENT, 22, 44);
        eng.drawText(36, 46, isRed ? "LUNA ROSSA (+3 Danni)" : "LUNA CRESCENTE (+2 Scudo)",
                     isRed ? Pal::RED : Pal::CYAN, 1);
    }

    int bob = static_cast<int>(std::sin(eng.getTime() * 4.0f) * 2.0f);

    int hx = 68 + static_cast<int>(heroLunge);
    int hy = 86 + bob;
    unsigned int hFlash = (heroFlashTimer > 0.0f) ? Pal::RED : 0;
    Sprites::drawHeroCombat(eng, player.classe, hx, hy, 3, hFlash);

    eng.fillRect(48, 166, 112, 8, Pal::DARK_RED);
    int pFill = (player.pvMax > 0) ? (112 * player.pv) / player.pvMax : 0;
    eng.fillRect(48, 166, pFill, 8, Pal::RED);
    eng.drawTextCentered(104, 177, "PV " + Data::intToStr(player.pv) + "/" + Data::intToStr(player.pvMax) +
                                   (player.scudo > 0 ? ("  Scudo:" + Data::intToStr(player.scudo)) : ""),
                         Pal::WHITE, 1);

    int sx = 44;
    if (player.forza != 0) {
        Sprites::drawStatusIcon(eng, SI_STRENGTH, sx, 194);
        eng.drawText(sx + 12, 196, Data::intToStr(player.forza), Pal::YELLOW, 1);
        sx += 32;
    }
    if (player.destrezza != 0) {
        Sprites::drawStatusIcon(eng, SI_DEXTERITY, sx, 194);
        eng.drawText(sx + 12, 196, Data::intToStr(player.destrezza), Pal::CYAN, 1);
        sx += 32;
    }
    if (player.vulnerabile > 0) {
        Sprites::drawStatusIcon(eng, SI_VULNERABLE, sx, 194);
        eng.drawText(sx + 12, 196, Data::intToStr(player.vulnerabile), Pal::MAGENTA, 1);
        sx += 32;
    }
    if (player.debole > 0) {
        Sprites::drawStatusIcon(eng, SI_WEAK, sx, 194);
        eng.drawText(sx + 12, 196, Data::intToStr(player.debole), Pal::YELLOW, 1);
        sx += 32;
    }
    if (player.veleno > 0) {
        Sprites::drawStatusIcon(eng, SI_POISON, sx, 194);
        eng.drawText(sx + 12, 196, Data::intToStr(player.veleno), Pal::GREEN, 1);
    }

    for (size_t i = 0; i < enemies.size(); ++i) {
        const Enemy& e = enemies[i];
        int scale = (enemies.size() == 1) ? 3 : 2;
        int sprSize = 24 * scale;
        int ex = (enemies.size() == 1) ? 414 : (308 + static_cast<int>(i) * 165);
        int ey = (enemies.size() == 1) ? (76 + bob) : (88 + bob);
        ex += static_cast<int>(e.lungeOffset);

        if (enemies.size() > 1 && static_cast<int>(i) == selectedTarget) {
            eng.drawRect(ex - 8, ey - 18, sprSize + 16, sprSize + 60, Pal::YELLOW);
            eng.drawRect(ex - 9, ey - 19, sprSize + 18, sprSize + 62, Pal::XBOX_A_COL);
            eng.drawTextCentered(ex + sprSize / 2, 38, "[LB/RB] BERSAGLIO", Pal::XBOX_A_COL, 1);
        }

        const EnemyIntent& in = e.intento;
        std::string intTxt;
        unsigned int intCol = Pal::YELLOW;
        int intY = (enemies.size() > 1 && static_cast<int>(i) == selectedTarget) ? 50 : 48;
        if (in.tipo == IT_ATTACCO || in.tipo == IT_ATTACCO_DIFESA ||
            in.tipo == IT_ATTACCO_DEBUFF || in.tipo == IT_DEBUFF_STATO ||
            in.tipo == IT_CARICA_PESANTE) {
            int d = calcEnemyDmg(e, player);
            intTxt = "ATT " + Data::intToStr(d) + (in.colpi > 1 ? ("x" + Data::intToStr(in.colpi)) : "");
            intCol = Pal::RED;
            Sprites::drawStatusIcon(eng, SI_STRENGTH, ex + sprSize / 2 - 32, intY - 2);
        } else if (in.tipo == IT_DIFESA_BUFF || in.tipo == IT_CURA_BUFF) {
            intTxt = (in.curaAmt > 0) ? ("CURA +" + Data::intToStr(in.curaAmt)) : ("DIF +" + Data::intToStr(in.scudo));
            intCol = Pal::CYAN;
            Sprites::drawStatusIcon(eng, SI_SHIELD, ex + sprSize / 2 - 32, intY - 2);
        } else {
            intTxt = "POTENZIA";
            intCol = Pal::YELLOW;
            Sprites::drawStatusIcon(eng, SI_BOLT, ex + sprSize / 2 - 32, intY - 2);
        }
        eng.drawText(ex + sprSize / 2 - 18, intY, intTxt, intCol, 1);

        unsigned int eFlash = (e.flashTimer > 0.0f) ? Pal::WHITE : 0;
        Sprites::drawEnemy(eng, e.kind, ex, ey, scale, eFlash);

        int infoY = (enemies.size() == 1) ? 156 : 146;
        eng.drawTextCentered(ex + sprSize / 2, infoY, e.nome,
                             e.isBoss ? Pal::GOLD : (e.isElite ? Pal::MAGENTA : Pal::WHITE), 1);

        int barW = 104;
        int bx = ex + sprSize / 2 - barW / 2;
        eng.fillRect(bx, infoY + 11, barW, 7, Pal::DARK_RED);
        int eFill = (e.pvMax > 0) ? (barW * e.pv) / e.pvMax : 0;
        eng.fillRect(bx, infoY + 11, eFill, 7, Pal::RED);
        eng.drawTextCentered(ex + sprSize / 2, infoY + 21,
                             Data::intToStr(e.pv) + "/" + Data::intToStr(e.pvMax) +
                             (e.scudo > 0 ? ("  S:" + Data::intToStr(e.scudo)) : ""),
                             Pal::CREAM, 1);

        int esx = bx;
        int esy = infoY + 34;
        if (e.forza != 0) {
            Sprites::drawStatusIcon(eng, SI_STRENGTH, esx, esy);
            eng.drawText(esx + 11, esy + 2, Data::intToStr(e.forza), Pal::YELLOW, 1);
            esx += 26;
        }
        if (e.spine > 0) {
            Sprites::drawStatusIcon(eng, SI_THORNS, esx, esy);
            eng.drawText(esx + 11, esy + 2, Data::intToStr(e.spine), Pal::MAGENTA, 1);
            esx += 26;
        }
        if (e.vulnerabile > 0) {
            Sprites::drawStatusIcon(eng, SI_VULNERABLE, esx, esy);
            eng.drawText(esx + 11, esy + 2, Data::intToStr(e.vulnerabile), Pal::MAGENTA, 1);
            esx += 26;
        }
        if (e.veleno > 0) {
            Sprites::drawStatusIcon(eng, SI_POISON, esx, esy);
            eng.drawText(esx + 11, esy + 2, Data::intToStr(e.veleno), Pal::GREEN, 1);
            esx += 26;
        }
        if (e.gelo > 0) {
            Sprites::drawStatusIcon(eng, SI_ECHO, esx, esy);
            eng.drawText(esx + 11, esy + 2, Data::intToStr(e.gelo), Pal::CYAN, 1);
            esx += 26;
        }
        if (e.rigenerazione > 0) {
            Sprites::drawStatusIcon(eng, SI_REGEN, esx, esy);
            eng.drawText(esx + 11, esy + 2, Data::intToStr(e.rigenerazione), Pal::GREEN, 1);
        }
    }

    for (size_t i = 0; i < floatTexts.size(); ++i) {
        eng.drawTextCentered(static_cast<int>(floatTexts[i].x),
                             static_cast<int>(floatTexts[i].y),
                             floatTexts[i].text, floatTexts[i].color, 1);
    }

    // Barra log + pulsanti Xbox
    eng.drawUndertaleBox(10, 224, 330, 24, Pal::STONE, Pal::PANEL_BG);
    eng.drawText(18, 232, "> " + combatLog, Pal::CREAM, 1);

    eng.drawButton(344, 224, 48, 24, "P:" + Data::intToStr(static_cast<int>(drawPile.size())),
                   eng.mouseInRect(344, 224, 48, 24), true, Pal::CYAN);
    eng.drawButton(396, 224, 48, 24, "S:" + Data::intToStr(static_cast<int>(discardPile.size())),
                   eng.mouseInRect(396, 224, 48, 24), true, Pal::LIGHT_GRAY);
    eng.drawButton(448, 224, 82, 24, "(B)Poz(" + Data::intToStr(static_cast<int>(player.pozioni.size())) + ")",
                   eng.mouseInRect(448, 224, 82, 24), !player.pozioni.empty(), Pal::GREEN);
    eng.drawButton(534, 224, 96, 24, "(Y)FINE TURNO",
                   eng.mouseInRect(534, 224, 96, 24), true, Pal::YELLOW);

    int n = static_cast<int>(hand.size());
    if (n == 0) {
        eng.drawTextCentered(320, 315, "(Mano vuota - Premi (Y) per terminare il turno)", Pal::YELLOW, 1);
    } else {
        if (handFocus >= n) handFocus = n - 1;
        int cardW = (n <= 5) ? 114 : std::max(70, (612 - (n - 1) * 4) / n);
        int gap = (n <= 5) ? 6 : 4;
        int totalW = n * cardW + (n - 1) * gap;
        int startX = (Engine2D::VW - totalW) / 2;

        for (int i = 0; i < n; ++i) {
            const Card& c = hand[static_cast<size_t>(i)];
            int cx = startX + i * (cardW + gap);
            bool focused = (i == handFocus);
            int cy = focused ? 248 : 258;
            int effCost = effectiveCardCost(c, player);
            bool playable = c.giocabile && (energy >= effCost);
            unsigned int col = playable ? cardTypeColor(c.tipo) : Pal::GRAY;

            eng.drawOrnatePanel(cx, cy, cardW, 136, focused ? Pal::YELLOW : col,
                                focused ? Pal::DARK_BLUE : Pal::PANEL_BG);
            if (focused) {
                eng.drawRect(cx - 1, cy - 1, cardW + 2, 138, playable ? Pal::XBOX_A_COL : Pal::YELLOW);
            }

            eng.fillRect(cx + 3, cy + 3, cardW - 6, 16,
                         playable ? (c.tipo == CT_ATTACCO ? Pal::DARK_RED : (c.tipo == CT_ABILITA ? Pal::DARK_BLUE : Pal::DARK_PURPLE)) : Pal::DARK_GRAY);
            eng.drawText(cx + 6, cy + 7, "[" + Data::intToStr(i + 1) + "]", Pal::WHITE, 1);

            std::string costStr = c.giocabile ? (Data::intToStr(effCost) + "E") : "--";
            eng.drawText(cx + cardW - eng.textWidth(costStr, 1) - 6, cy + 7, costStr,
                         (effCost < c.costo) ? Pal::GREEN : (playable ? Pal::YELLOW : Pal::GRAY), 1);

            Sprites::drawCardArt(eng, c, cx + cardW / 2 - 5, cy + 23);

            drawTextWrapped(eng, cx + 6, cy + 38, cardW - 12, c.nome, c.potenziata ? Pal::GREEN : col);
            drawTextWrapped(eng, cx + 6, cy + 66, cardW - 12, c.descrizione, playable ? Pal::CREAM : Pal::GRAY);

            if (focused) {
                eng.drawTextCentered(cx + cardW / 2, cy + 123, "(A)Gioca (X)Info", Pal::YELLOW, 1);
            }
        }
    }
}

// ============================================================
// POZIONI CON NAVIGAZIONE PAD
// ============================================================

void Game2D::updatePotions() {
    if (eng.navCancel() || eng.wasKeyPressed('0') ||
        (eng.wasMouseClicked() && eng.mouseInRect(250, 326, 140, 26))) {
        Audio::playSfx(SFX_CLICK);
        state = returnState;
        return;
    }
    int n = static_cast<int>(player.pozioni.size());
    if (n == 0) {
        state = returnState;
        return;
    }
    if (potionFocus >= n) potionFocus = n - 1;
    if (potionFocus < 0) potionFocus = 0;

    if (eng.navUp()) {
        potionFocus = (potionFocus + n - 1) % n;
        Audio::playSfx(SFX_CLICK);
    }
    if (eng.navDown()) {
        potionFocus = (potionFocus + 1) % n;
        Audio::playSfx(SFX_CLICK);
    }
    if (eng.navConfirm()) {
        usePotion(potionFocus);
        return;
    }

    for (size_t i = 0; i < player.pozioni.size(); ++i) {
        int by = 114 + static_cast<int>(i) * 56;
        if (!eng.isPadMode() && eng.mouseInRect(100, by, 440, 44)) {
            potionFocus = static_cast<int>(i);
        }
        if (eng.wasKeyPressed('1' + static_cast<int>(i)) ||
            (eng.wasMouseClicked() && eng.mouseInRect(100, by, 440, 44))) {
            usePotion(static_cast<int>(i));
            return;
        }
    }
}

void Game2D::renderPotions() {
    Sprites::drawBackground(eng, currentActBg());
    drawTopHud(returnState == GS_COMBAT);
    eng.drawOrnatePanel(80, 56, 480, 312, Pal::GREEN, Pal::PANEL_BG);
    eng.drawTextCentered(320, 74, "CINTURA DELLE POZIONI", Pal::GREEN, 2);

    for (size_t i = 0; i < player.pozioni.size(); ++i) {
        int by = 114 + static_cast<int>(i) * 56;
        bool canUse = (returnState == GS_COMBAT) || (player.pozioni[i].id == PID_CURA);
        bool focused = (static_cast<int>(i) == potionFocus);
        std::string lbl = (focused ? "(A) " : "") + player.pozioni[i].nome + ": " + player.pozioni[i].descrizione;
        eng.drawButton(100, by, 440, 44, lbl, focused, canUse, Pal::GREEN);
    }
    eng.drawButton(240, 326, 160, 26, "(B) Indietro", eng.mouseInRect(240, 326, 160, 26), true, Pal::WHITE);
}

// ============================================================
// STANZA DEL TESORO / ARTEFATTI
// ============================================================

void Game2D::openTreasure(bool fromMiniboss, bool fromBoss) {
    treasureOpened = false;
    treasureFromMiniboss = fromMiniboss;
    treasureFromBoss = fromBoss;
    treasureArtifact = Data::randomArtifact(player, currentAct);
    treasureGold = fromBoss ? 65 : (fromMiniboss ? 35 : (45 + std::rand() % 25));
    treasurePotionMsg.clear();
    state = GS_TREASURE;
    syncMusic();
}

void Game2D::updateTreasure() {
    if (!treasureOpened) {
        if (eng.navConfirm() || eng.wasKeyPressed(VK_SPACE) ||
            (eng.wasMouseClicked() && eng.mouseInRect(220, 140, 200, 160))) {
            treasureOpened = true;
            player.reliquie.push_back(treasureArtifact);
            player.oro += treasureGold;
            if (static_cast<int>(player.pozioni.size()) < player.maxPozioni && (std::rand() % 100) < 65) {
                Potion p = Data::randomPotion();
                player.pozioni.push_back(p);
                treasurePotionMsg = "Trovi anche una " + p.nome + "!";
            }
            eng.setRumble(0.45f, 0.70f, 0.24f);
            Audio::playSfx(SFX_RELIC);
        }
        return;
    }

    if (eng.navConfirm() || eng.wasKeyPressed(VK_SPACE) ||
        (eng.wasMouseClicked() && eng.mouseInRect(200, 336, 240, 28))) {
        Audio::playSfx(SFX_CLICK);
        if (treasureFromBoss) {
            if (currentAct < 3) {
                enterAct(currentAct + 1);
            } else {
                state = GS_VICTORY;
                syncMusic();
            }
        } else if (treasureFromMiniboss) {
            rewardCards.clear();
            std::vector<CardId> pool = Data::getRewardCardPool(player.classe);
            shuffleCardIds(pool);
            for (int i = 0; i < 3 && i < static_cast<int>(pool.size()); ++i) {
                rewardCards.push_back(Data::makeCard(pool[static_cast<size_t>(i)], true));
            }
            rewardFocus = 0;
            state = GS_REWARD;
        } else {
            snapMapFocus();
            state = GS_MAP;
            syncMusic();
        }
    }
}

void Game2D::renderTreasure() {
    Sprites::drawBackground(eng, BG_TREASURE);
    drawTopHud(false);

    eng.drawOrnatePanel(60, 48, 520, 332, Pal::GOLD, 0xCC120F09);
    std::string title = treasureFromBoss ? "FORZIERE DEL GUARDIANO SCONFITTO"
                      : (treasureFromMiniboss ? "TESORO DEL MINIBOSS" : "CAMERA DEL TESORO");
    eng.drawTextCentered(320, 66, title, Pal::GOLD, 2);

    Sprites::drawChest(eng, 320 - 48, 126, 4, treasureOpened);

    if (!treasureOpened) {
        eng.drawTextCentered(320, 232, "Uno scrigno antico custodisce un Artefatto della Guglia!", Pal::CREAM, 1);
        eng.drawButton(210, 266, 220, 32, "(A) APRI LO SCRIGNO", true, true, Pal::GOLD);
    } else {
        eng.drawUndertaleBox(96, 224, 448, 94, Pal::YELLOW, Pal::BLACK);
        eng.drawTextCentered(320, 236, "ARTEFATTO OTTENUTO: " + treasureArtifact.nome, Pal::GOLD, 1);
        eng.drawTextCentered(320, 254, treasureArtifact.descrizione, Pal::CREAM, 1);
        eng.drawTextCentered(320, 274, "+" + Data::intToStr(treasureGold) + " Oro dal tesoro!", Pal::YELLOW, 1);
        if (!treasurePotionMsg.empty()) {
            eng.drawTextCentered(320, 292, treasurePotionMsg, Pal::GREEN, 1);
        }
        std::string btn = (treasureFromBoss && currentAct < 3) ? "(A) Sali all'Atto Successivo" : "(A) Prosegui";
        eng.drawButton(196, 336, 248, 28, btn, true, true, Pal::CYAN);
    }
}

// ============================================================
// RICOMPENSA CARTE POST-COMBATTIMENTO
// ============================================================

void Game2D::updateReward() {
    int n = static_cast<int>(rewardCards.size());
    if (eng.navCancel() || eng.wasKeyPressed('0') ||
        (eng.wasMouseClicked() && eng.mouseInRect(220, 342, 200, 26))) {
        Audio::playSfx(SFX_CLICK);
        snapMapFocus();
        state = GS_MAP;
        syncMusic();
        return;
    }

    if (n > 0) {
        if (rewardFocus >= n) rewardFocus = n - 1;
        if (rewardFocus < 0) rewardFocus = 0;

        if (eng.navLeft()) {
            rewardFocus = (rewardFocus + n - 1) % n;
            Audio::playSfx(SFX_CLICK);
        }
        if (eng.navRight()) {
            rewardFocus = (rewardFocus + 1) % n;
            Audio::playSfx(SFX_CLICK);
        }
        if (eng.navInspect()) {
            openCardInspector(rewardCards[static_cast<size_t>(rewardFocus)], GS_REWARD);
            return;
        }
        if (eng.navConfirm()) {
            player.mazzo.push_back(rewardCards[static_cast<size_t>(rewardFocus)]);
            Audio::playSfx(SFX_CARD);
            eng.setRumble(0.20f, 0.30f, 0.10f);
            snapMapFocus();
            state = GS_MAP;
            syncMusic();
            return;
        }
    }

    for (size_t i = 0; i < rewardCards.size(); ++i) {
        int cx = 56 + static_cast<int>(i) * 184;
        if (!eng.isPadMode() && eng.mouseInRect(cx, 128, 160, 194)) {
            rewardFocus = static_cast<int>(i);
            if (eng.wasRightClicked()) {
                openCardInspector(rewardCards[i], GS_REWARD);
                return;
            }
        }
        if (eng.wasKeyPressed('1' + static_cast<int>(i)) ||
            (eng.wasMouseClicked() && eng.mouseInRect(cx, 128, 160, 194))) {
            player.mazzo.push_back(rewardCards[i]);
            Audio::playSfx(SFX_CARD);
            snapMapFocus();
            state = GS_MAP;
            syncMusic();
            return;
        }
    }
}

void Game2D::renderReward() {
    Sprites::drawBackground(eng, currentActBg());
    drawTopHud(false);

    eng.drawOrnatePanel(24, 40, 592, 344, Pal::GOLD, 0xCC100E18);
    eng.drawTextCentered(320, 56, "VITTORIA! SCEGLI UNA CARTA", Pal::YELLOW, 2);
    eng.drawTextCentered(320, 82, "Oro ottenuto: +" + Data::intToStr(rewardGold) +
                                     (rewardExtraMsg.empty() ? "" : ("  |  " + rewardExtraMsg)),
                         Pal::GOLD, 1);
    eng.drawTextCentered(320, 102, "D-Pad Sx/Dx: Scegli | (A) Aggiungi al mazzo | (X) Ispeziona | (B) Salta", Pal::LIGHT_GRAY, 1);

    for (size_t i = 0; i < rewardCards.size(); ++i) {
        const Card& c = rewardCards[i];
        int cx = 56 + static_cast<int>(i) * 184;
        bool focused = (static_cast<int>(i) == rewardFocus);
        int cy = focused ? 122 : 128;
        unsigned int col = cardTypeColor(c.tipo);
        eng.drawOrnatePanel(cx, cy, 160, 194, focused ? Pal::YELLOW : col,
                            focused ? Pal::DARK_BLUE : Pal::PANEL_BG);
        if (focused) {
            eng.drawRect(cx - 1, cy - 1, 162, 196, Pal::XBOX_A_COL);
        }

        eng.drawText(cx + 10, cy + 10, "[" + Data::intToStr(static_cast<int>(i + 1)) + "]", Pal::WHITE, 1);
        eng.drawText(cx + 130, cy + 10, Data::intToStr(c.costo) + "E", Pal::YELLOW, 1);
        Sprites::drawCardArt(eng, c, cx + 75, cy + 26);

        drawTextWrapped(eng, cx + 10, cy + 44, 140, c.nome, c.potenziata ? Pal::GREEN : col);
        eng.drawText(cx + 10, cy + 68, Data::cardTypeLabel(c.tipo) + " - " + Data::cardRarityLabel(c.rarita), Pal::GRAY, 1);
        drawTextWrapped(eng, cx + 10, cy + 88, 140, c.descrizione, Pal::CREAM);
        drawTextWrapped(eng, cx + 10, cy + 148, 140, c.lore, Pal::GRAY);
    }

    eng.drawButton(220, 342, 200, 26, "(B) Salta Ricompensa", eng.mouseInRect(220, 342, 200, 26), true, Pal::GRAY);
}

// ============================================================
// FALO' DI MASTRO TORIN CON PAD
// ============================================================

void Game2D::openCampfire() {
    ++player.torinIncontri;
    campFocus = 0;
    state = GS_CAMPFIRE;
    syncMusic();
}

void Game2D::updateCampfire() {
    int maxOpts = (player.torinIncontri >= 2) ? 3 : 2;
    if (campFocus >= maxOpts) campFocus = 0;

    if (eng.navUp()) {
        campFocus = (campFocus + maxOpts - 1) % maxOpts;
        Audio::playSfx(SFX_CLICK);
    }
    if (eng.navDown()) {
        campFocus = (campFocus + 1) % maxOpts;
        Audio::playSfx(SFX_CLICK);
    }

    int healAmt = (player.pvMax * 30) / 100;
    int pick = -1;
    if (eng.navConfirm()) pick = campFocus;
    if (eng.wasKeyPressed('1') || (eng.wasMouseClicked() && eng.mouseInRect(80, 200, 480, 38))) pick = 0;
    if (eng.wasKeyPressed('2') || (eng.wasMouseClicked() && eng.mouseInRect(80, 250, 480, 38))) pick = 1;
    if (maxOpts == 3 && (eng.wasKeyPressed('3') || (eng.wasMouseClicked() && eng.mouseInRect(80, 300, 480, 38)))) pick = 2;

    for (int i = 0; i < maxOpts; ++i) {
        if (!eng.isPadMode() && eng.mouseInRect(80, 200 + i * 50, 480, 38)) campFocus = i;
    }

    if (pick == 0) {
        player.pv = std::min(player.pvMax, player.pv + healAmt);
        Audio::playSfx(SFX_HEAL);
        eng.setRumble(0.20f, 0.30f, 0.14f);
        snapMapFocus();
        state = GS_MAP;
        syncMusic();
    } else if (pick == 1) {
        deckScrollOffset = 0;
        listFocus = 0;
        Audio::playSfx(SFX_CLICK);
        state = GS_CAMPFIRE_FORGE;
    } else if (pick == 2 && maxOpts == 3) {
        player.pvMax += 4;
        player.pv += 4;
        Audio::playSfx(SFX_RELIC);
        eng.setRumble(0.35f, 0.50f, 0.18f);
        snapMapFocus();
        state = GS_MAP;
        syncMusic();
    }
}

void Game2D::renderCampfire() {
    Sprites::drawBackground(eng, BG_CAMP);
    drawTopHud(false);

    eng.drawOrnatePanel(44, 44, 552, 326, Pal::ORANGE, 0xCC120B0A);
    eng.drawTextCentered(320, 58, "FALO' DI MASTRO BRACIERO", Pal::ORANGE, 2);

    Sprites::drawNpcPortrait(eng, NPC_TORIN, 72, 96, 2);
    eng.drawUndertaleBox(156, 94, 412, 76, Pal::WHITE, Pal::BLACK);

    std::string speech = (player.torinIncontri <= 1)
        ? "Mastro Torin: \"Siediti vicino alle braci! Le pietre della Guglia gelano le ossa, ma il mio martello puo' temprare le tue carte.\""
        : "Mastro Torin: \"Sei arrivato fin qui! Ho preparato una tempra speciale per il tuo corpo, oltre alla forgia.\"";
    drawTextWrapped(eng, 168, 108, 388, speech, Pal::CREAM);

    int healAmt = (player.pvMax * 30) / 100;
    eng.drawButton(80, 200, 480, 38, (campFocus == 0 ? "(A) " : "") + std::string("Riposa vicino al fuoco (Cura ") + Data::intToStr(healAmt) + " PV)",
                   campFocus == 0, true, Pal::GREEN);
    eng.drawButton(80, 250, 480, 38, (campFocus == 1 ? "(A) " : "") + std::string("Forgia con Torin (Potenzia + una carta del mazzo)"),
                   campFocus == 1, true, Pal::YELLOW);

    if (player.torinIncontri >= 2) {
        eng.drawButton(80, 300, 480, 38, (campFocus == 2 ? "(A) " : "") + std::string("Dono di Torin (+4 PV Massimi permanenti)"),
                       campFocus == 2, true, Pal::ORANGE);
    }
}

void Game2D::updateCampfireForge() {
    std::vector<size_t> upg;
    for (size_t i = 0; i < player.mazzo.size(); ++i) {
        if (Data::canUpgrade(player.mazzo[i])) upg.push_back(i);
    }
    if (upg.empty() || eng.navCancel() || eng.wasKeyPressed('0')) {
        Audio::playSfx(SFX_CLICK);
        state = GS_CAMPFIRE;
        return;
    }

    int total = static_cast<int>(upg.size());
    if (listFocus >= total) listFocus = total - 1;
    if (listFocus < 0) listFocus = 0;

    if (eng.navDown()) {
        listFocus = (listFocus + 1) % total;
        Audio::playSfx(SFX_CLICK);
    }
    if (eng.navUp()) {
        listFocus = (listFocus + total - 1) % total;
        Audio::playSfx(SFX_CLICK);
    }
    if (listFocus < deckScrollOffset) deckScrollOffset = listFocus;
    if (listFocus >= deckScrollOffset + 8) deckScrollOffset = listFocus - 7;

    if (eng.navInspect()) {
        openCardInspector(player.mazzo[upg[static_cast<size_t>(listFocus)]], GS_CAMPFIRE_FORGE);
        return;
    }
    if (eng.navConfirm()) {
        Data::upgradeCard(player.mazzo[upg[static_cast<size_t>(listFocus)]]);
        Audio::playSfx(SFX_SHIELD);
        eng.setRumble(0.50f, 0.65f, 0.18f);
        snapMapFocus();
        state = GS_MAP;
        syncMusic();
        return;
    }

    for (int row = 0; row < 8; ++row) {
        int idx = deckScrollOffset + row;
        if (idx >= total) break;
        int by = 90 + row * 30;
        if (!eng.isPadMode() && eng.mouseInRect(44, by, 552, 26)) listFocus = idx;
        if (eng.wasKeyPressed('1' + row) || (eng.wasMouseClicked() && eng.mouseInRect(44, by, 552, 26))) {
            Data::upgradeCard(player.mazzo[upg[static_cast<size_t>(idx)]]);
            Audio::playSfx(SFX_SHIELD);
            snapMapFocus();
            state = GS_MAP;
            syncMusic();
            return;
        }
    }
}

void Game2D::renderCampfireForge() {
    Sprites::drawBackground(eng, BG_CAMP);
    drawTopHud(false);
    eng.drawOrnatePanel(24, 40, 592, 344, Pal::YELLOW, Pal::PANEL_BG);
    eng.drawTextCentered(320, 54, "FORGIA DI TORIN: POTENZIA UNA CARTA", Pal::YELLOW, 1);
    eng.drawTextCentered(320, 70, "Su/Giu: Scorri | (A) Forgia + | (X) Dettagli | (B) Indietro", Pal::LIGHT_GRAY, 1);

    std::vector<size_t> upg;
    for (size_t i = 0; i < player.mazzo.size(); ++i) {
        if (Data::canUpgrade(player.mazzo[i])) upg.push_back(i);
    }
    for (int row = 0; row < 8; ++row) {
        int idx = deckScrollOffset + row;
        if (idx >= static_cast<int>(upg.size())) break;
        const Card& orig = player.mazzo[upg[static_cast<size_t>(idx)]];
        Card prev = orig;
        Data::upgradeCard(prev);
        int by = 90 + row * 30;
        bool focused = (idx == listFocus);
        std::string lbl = (focused ? "(A) " : "") + orig.nome + " -> " + prev.nome + " (" + prev.descrizione + ")";
        eng.drawButton(44, by, 552, 26, lbl, focused, true, Pal::GREEN);
    }
}

// ============================================================
// MERCANTE VESPERA CON PAD
// ============================================================

void Game2D::openMerchant() {
    ++player.vesperaIncontri;
    shopCards.clear();
    std::vector<CardId> pool = Data::getRewardCardPool(player.classe);
    shuffleCardIds(pool);
    for (int i = 0; i < 3 && i < static_cast<int>(pool.size()); ++i) {
        ShopCardEntry e;
        e.card = Data::makeCard(pool[static_cast<size_t>(i)], (currentAct >= 2 && (std::rand() % 100) < 25));
        e.price = Data::getCardShopPrice(e.card);
        e.sold = false;
        shopCards.push_back(e);
    }
    shopPotion = Data::randomPotion();
    shopPotionSold = false;
    std::vector<RelicId> avail = Data::getCollectibleRelics(player);
    shopHasRelic = !avail.empty();
    if (shopHasRelic) {
        shopRelic = Data::makeRelic(avail[static_cast<size_t>(std::rand()) % avail.size()]);
    }
    shopRemoveUsed = false;
    shopRemovingCard = false;
    shopFocus = 0;

    if (currentAct == 1) shopMsg = "Vespera: \"L'oro non serve ai morti, viandante. Scegli bene!\"";
    else if (currentAct == 2) shopMsg = "Vespera: \"Sei giunto nella Citta' di Vetro! La mia merce migliora.\"";
    else shopMsg = "Vespera: \"Siamo vicini all'Orologiaio. Prendi tutto cio' che ti serve!\"";

    state = GS_MERCHANT;
    syncMusic();
}

void Game2D::updateMerchant() {
    if (shopRemovingCard) {
        if (eng.navCancel() || eng.wasKeyPressed('0')) {
            Audio::playSfx(SFX_CLICK);
            shopRemovingCard = false;
            return;
        }
        int total = static_cast<int>(player.mazzo.size());
        if (listFocus >= total) listFocus = total - 1;
        if (listFocus < 0) listFocus = 0;

        if (eng.navDown()) {
            listFocus = (listFocus + 1) % total;
            Audio::playSfx(SFX_CLICK);
        }
        if (eng.navUp()) {
            listFocus = (listFocus + total - 1) % total;
            Audio::playSfx(SFX_CLICK);
        }
        if (listFocus < deckScrollOffset) deckScrollOffset = listFocus;
        if (listFocus >= deckScrollOffset + 8) deckScrollOffset = listFocus - 7;

        if (eng.navInspect()) {
            openCardInspector(player.mazzo[static_cast<size_t>(listFocus)], GS_MERCHANT);
            return;
        }
        if (eng.navConfirm()) {
            player.oro -= 70;
            shopMsg = "Vespera brucia: " + player.mazzo[static_cast<size_t>(listFocus)].nome + "!";
            player.mazzo.erase(player.mazzo.begin() + listFocus);
            shopRemoveUsed = true;
            shopRemovingCard = false;
            Audio::playSfx(SFX_COIN);
            eng.setRumble(0.30f, 0.45f, 0.14f);
            return;
        }

        for (int row = 0; row < 8; ++row) {
            int idx = deckScrollOffset + row;
            if (idx >= total) break;
            int by = 90 + row * 30;
            if (!eng.isPadMode() && eng.mouseInRect(44, by, 552, 26)) listFocus = idx;
            if (eng.wasKeyPressed('1' + row) || (eng.wasMouseClicked() && eng.mouseInRect(44, by, 552, 26))) {
                player.oro -= 70;
                shopMsg = "Vespera brucia: " + player.mazzo[static_cast<size_t>(idx)].nome + "!";
                player.mazzo.erase(player.mazzo.begin() + idx);
                shopRemoveUsed = true;
                shopRemovingCard = false;
                Audio::playSfx(SFX_COIN);
                return;
            }
        }
        return;
    }

    // 7 righe nello shop: 0..2 carte, 3 pozione, 4 reliquia, 5 rimuovi carta, 6 esci
    if (eng.navCancel() || eng.wasKeyPressed('0') ||
        (eng.wasMouseClicked() && eng.mouseInRect(250, 348, 140, 26))) {
        Audio::playSfx(SFX_CLICK);
        snapMapFocus();
        state = GS_MAP;
        syncMusic();
        return;
    }

    if (eng.navDown()) {
        shopFocus = (shopFocus + 1) % 7;
        Audio::playSfx(SFX_CLICK);
    }
    if (eng.navUp()) {
        shopFocus = (shopFocus + 6) % 7;
        Audio::playSfx(SFX_CLICK);
    }

    if (eng.navInspect() && shopFocus >= 0 && shopFocus < static_cast<int>(shopCards.size())) {
        if (!shopCards[static_cast<size_t>(shopFocus)].sold) {
            openCardInspector(shopCards[static_cast<size_t>(shopFocus)].card, GS_MERCHANT);
            return;
        }
    }

    int activateSlot = -1;
    if (eng.navConfirm()) activateSlot = shopFocus;

    for (size_t i = 0; i < shopCards.size(); ++i) {
        int by = 132 + static_cast<int>(i) * 34;
        if (!eng.isPadMode() && eng.mouseInRect(40, by, 560, 28)) shopFocus = static_cast<int>(i);
        if (!shopCards[i].sold && eng.mouseInRect(40, by, 560, 28) && eng.wasRightClicked()) {
            openCardInspector(shopCards[i].card, GS_MERCHANT);
            return;
        }
        if (eng.wasKeyPressed('1' + static_cast<int>(i)) ||
            (eng.wasMouseClicked() && eng.mouseInRect(40, by, 560, 28))) {
            activateSlot = static_cast<int>(i);
        }
    }
    if (!eng.isPadMode() && eng.mouseInRect(40, 238, 560, 28)) shopFocus = 3;
    if (!eng.isPadMode() && eng.mouseInRect(40, 272, 560, 28)) shopFocus = 4;
    if (!eng.isPadMode() && eng.mouseInRect(40, 306, 560, 28)) shopFocus = 5;
    if (!eng.isPadMode() && eng.mouseInRect(250, 348, 140, 26)) shopFocus = 6;

    if (eng.wasKeyPressed('4') || (eng.wasMouseClicked() && eng.mouseInRect(40, 238, 560, 28))) activateSlot = 3;
    if (eng.wasKeyPressed('5') || (eng.wasMouseClicked() && eng.mouseInRect(40, 272, 560, 28))) activateSlot = 4;
    if (eng.wasKeyPressed('6') || (eng.wasMouseClicked() && eng.mouseInRect(40, 306, 560, 28))) activateSlot = 5;

    if (activateSlot >= 0 && activateSlot < 3 && activateSlot < static_cast<int>(shopCards.size())) {
        size_t i = static_cast<size_t>(activateSlot);
        if (!shopCards[i].sold) {
            if (player.oro < shopCards[i].price) shopMsg = "Vespera: \"Oro insufficiente!\"";
            else {
                player.oro -= shopCards[i].price;
                player.mazzo.push_back(shopCards[i].card);
                shopCards[i].sold = true;
                Audio::playSfx(SFX_COIN);
                eng.setRumble(0.20f, 0.30f, 0.10f);
                shopMsg = "Acquistata " + shopCards[i].card.nome + "!";
            }
        }
    } else if (activateSlot == 3 && !shopPotionSold) {
        int p = Data::getPotionShopPrice(shopPotion);
        if (player.oro < p) shopMsg = "Oro insufficiente!";
        else if (static_cast<int>(player.pozioni.size()) >= player.maxPozioni) shopMsg = "Cintura pozioni piena!";
        else {
            player.oro -= p;
            player.pozioni.push_back(shopPotion);
            shopPotionSold = true;
            Audio::playSfx(SFX_COIN);
            eng.setRumble(0.20f, 0.30f, 0.10f);
            shopMsg = "Acquistata " + shopPotion.nome + "!";
        }
    } else if (activateSlot == 4 && shopHasRelic) {
        if (player.oro < 135) shopMsg = "Oro insufficiente!";
        else {
            player.oro -= 135;
            player.reliquie.push_back(shopRelic);
            shopHasRelic = false;
            Audio::playSfx(SFX_RELIC);
            eng.setRumble(0.35f, 0.50f, 0.16f);
            shopMsg = "Acquistata reliquia " + shopRelic.nome + "!";
        }
    } else if (activateSlot == 5 && !shopRemoveUsed && player.mazzo.size() > 1) {
        if (player.oro < 70) shopMsg = "Servono 70 Oro!";
        else {
            deckScrollOffset = 0;
            listFocus = 0;
            shopRemovingCard = true;
        }
    } else if (activateSlot == 6) {
        Audio::playSfx(SFX_CLICK);
        snapMapFocus();
        state = GS_MAP;
        syncMusic();
    }
}

void Game2D::renderMerchant() {
    Sprites::drawBackground(eng, BG_SHOP);
    drawTopHud(false);

    if (shopRemovingCard) {
        eng.drawOrnatePanel(24, 40, 592, 344, Pal::RED, Pal::PANEL_BG);
        eng.drawTextCentered(320, 54, "RIMUOVI UNA CARTA DAL MAZZO (70 Oro)", Pal::RED, 1);
        eng.drawTextCentered(320, 70, "Su/Giu: Scorri | (A) Rimuovi | (X) Dettagli | (B) Annulla", Pal::LIGHT_GRAY, 1);
        for (int row = 0; row < 8; ++row) {
            int idx = deckScrollOffset + row;
            if (idx >= static_cast<int>(player.mazzo.size())) break;
            const Card& c = player.mazzo[static_cast<size_t>(idx)];
            int by = 90 + row * 30;
            bool focused = (idx == listFocus);
            std::string lbl = (focused ? "(A) " : "") + c.nome + " - " + c.descrizione;
            eng.drawButton(44, by, 552, 26, lbl, focused, true, Pal::WHITE);
        }
        return;
    }

    eng.drawOrnatePanel(20, 36, 600, 352, Pal::GOLD, 0xCC140E16);
    Sprites::drawNpcPortrait(eng, NPC_VESPERA, 40, 50, 2);
    eng.drawUndertaleBox(120, 48, 484, 68, Pal::WHITE, Pal::BLACK);
    eng.drawText(132, 56, "BOTTEGA DI VESPERA  |  (A) Acquista  (X) Info Carta  (B) Esci", Pal::GOLD, 1);
    drawTextWrapped(eng, 132, 74, 460, shopMsg, Pal::CREAM);

    for (size_t i = 0; i < shopCards.size(); ++i) {
        int by = 132 + static_cast<int>(i) * 34;
        bool focused = (shopFocus == static_cast<int>(i));
        std::string lbl = shopCards[i].sold
            ? "(Venduta)"
            : ((focused ? "(A) " : "") + shopCards[i].card.nome +
               " (" + Data::intToStr(shopCards[i].card.costo) + "E) - " + shopCards[i].card.descrizione +
               " [" + Data::intToStr(shopCards[i].price) + " Oro]");
        eng.drawButton(40, by, 560, 28, lbl, focused,
                       !shopCards[i].sold && player.oro >= shopCards[i].price, Pal::CYAN);
    }

    int pCost = Data::getPotionShopPrice(shopPotion);
    std::string l4 = shopPotionSold ? "(Pozione venduta)"
        : ((shopFocus == 3 ? "(A) " : "") + std::string("Pozione: ") + shopPotion.nome + " - " + shopPotion.descrizione + " [" + Data::intToStr(pCost) + " Oro]");
    eng.drawButton(40, 238, 560, 28, l4, shopFocus == 3,
                   !shopPotionSold && player.oro >= pCost, Pal::GREEN);

    std::string l5 = !shopHasRelic ? "(Nessuna reliquia disponibile)"
        : ((shopFocus == 4 ? "(A) " : "") + std::string("Reliquia: ") + shopRelic.nome + " - " + shopRelic.descrizione + " [135 Oro]");
    eng.drawButton(40, 272, 560, 28, l5, shopFocus == 4,
                   shopHasRelic && player.oro >= 135, Pal::GOLD);

    std::string l6 = shopRemoveUsed ? "(Rimozione gia' usata)"
        : ((shopFocus == 5 ? "(A) " : "") + std::string("Rimuovi una carta dal mazzo [70 Oro]"));
    eng.drawButton(40, 306, 560, 28, l6, shopFocus == 5,
                   !shopRemoveUsed && player.oro >= 70 && player.mazzo.size() > 1, Pal::RED);

    eng.drawButton(250, 348, 140, 26, "(B) Esci", shopFocus == 6, true, Pal::WHITE);
}

// ============================================================
// EVENTI VARI + FRATE KAEL CON PAD
// ============================================================

void Game2D::openRandomEvent() {
    if (player.kaelIncontri < currentAct) {
        currentEventId = 10 + currentAct;
        eventNpc = NPC_KAEL;
        ++player.kaelIncontri;
    } else {
        currentEventId = std::rand() % 5;
        eventNpc = (currentEventId == 4) ? NPC_TORIN : NPC_VESPERA;
    }
    eventStep = 0;
    eventFocus = 0;
    eventResultMsg.clear();
    state = GS_EVENT;
    syncMusic();
}

void Game2D::updateEvent() {
    if (eventStep == 1) {
        if (eng.navConfirm() || eng.navCancel() || eng.wasKeyPressed(VK_SPACE) || eng.wasMouseClicked()) {
            Audio::playSfx(SFX_CLICK);
            if (player.pv <= 0) state = GS_DEFEAT;
            else {
                snapMapFocus();
                state = GS_MAP;
                syncMusic();
            }
        }
        return;
    }

    if (eng.navUp()) {
        eventFocus = (eventFocus + 2) % 3;
        Audio::playSfx(SFX_CLICK);
    }
    if (eng.navDown()) {
        eventFocus = (eventFocus + 1) % 3;
        Audio::playSfx(SFX_CLICK);
    }

    for (int i = 0; i < 3; ++i) {
        if (!eng.isPadMode() && eng.mouseInRect(64, 210 + i * 46, 512, 36)) eventFocus = i;
    }

    int pick = 0;
    if (eng.navConfirm()) pick = eventFocus + 1;
    else if (eng.wasKeyPressed('1') || (eng.wasMouseClicked() && eng.mouseInRect(64, 210, 512, 36))) pick = 1;
    else if (eng.wasKeyPressed('2') || (eng.wasMouseClicked() && eng.mouseInRect(64, 256, 512, 36))) pick = 2;
    else if (eng.wasKeyPressed('3') || (eng.wasMouseClicked() && eng.mouseInRect(64, 302, 512, 36))) pick = 3;
    if (pick == 0) return;

    Audio::playSfx(SFX_CLICK);

    if (currentEventId == 11) {
        if (pick == 1) {
            player.pv = std::max(0, player.pv - 5);
            player.oro += 40;
            eventResultMsg = "Aiuti Frate Kael a liberarsi (-5 PV). Ti dona 40 Oro e una mappa delle Catacombe!";
        } else if (pick == 2) {
            if (static_cast<int>(player.pozioni.size()) < player.maxPozioni) {
                Potion p = Data::randomPotion();
                player.pozioni.push_back(p);
                eventResultMsg = "Ascolti i suoi racconti sull'Orologiaio. Kael ti regala: " + p.nome + "!";
            } else {
                player.oro += 25;
                eventResultMsg = "Kael condivide le sue provviste (+25 Oro).";
            }
        } else {
            eventResultMsg = "Prosegui in fretta lungo il corridoio.";
        }
    } else if (currentEventId == 12) {
        if (pick == 1) {
            std::vector<size_t> upg;
            for (size_t i = 0; i < player.mazzo.size(); ++i) if (Data::canUpgrade(player.mazzo[i])) upg.push_back(i);
            if (!upg.empty()) {
                size_t idx = upg[static_cast<size_t>(std::rand()) % upg.size()];
                Data::upgradeCard(player.mazzo[idx]);
                eventResultMsg = "Kael incide una runa del tempo su: " + player.mazzo[idx].nome + "!";
            } else {
                player.oro += 30;
                eventResultMsg = "Kael ti dona 30 Oro per il viaggio.";
            }
        } else if (pick == 2) {
            player.pvMax += 6;
            player.pv += 6;
            eventResultMsg = "Kael legge un inno di vetro: +6 PV Massimi permanenti!";
        } else {
            eventResultMsg = "Saluti lo scriba e continui la scalata.";
        }
    } else if (currentEventId == 13) {
        if (pick == 1) {
            Relic r = Data::randomArtifact(player, 3);
            player.reliquie.push_back(r);
            Audio::playSfx(SFX_RELIC);
            eventResultMsg = "Kael ti affida la sua ultima scoperta prima del Boss: " + r.nome + "!";
        } else if (pick == 2) {
            int before = player.pv;
            player.pv = std::min(player.pvMax, player.pv + 25);
            Audio::playSfx(SFX_HEAL);
            eventResultMsg = "Kael medica le tue ferite (+" + Data::intToStr(player.pv - before) + " PV)!";
        } else {
            eventResultMsg = "Avanzi verso il trono dell'Orologiaio.";
        }
    } else if (currentEventId == 0) {
        if (pick == 1) {
            player.pv = std::max(0, player.pv - 10);
            if (player.pv > 0) {
                std::vector<RelicId> avail = Data::getCollectibleRelics(player);
                if (!avail.empty()) {
                    Relic r = Data::makeRelic(avail[static_cast<size_t>(std::rand()) % avail.size()]);
                    player.reliquie.push_back(r);
                    Audio::playSfx(SFX_RELIC);
                    eventResultMsg = "-10 PV. L'Altare ti concede: " + r.nome + "!";
                } else {
                    player.oro += 50;
                    eventResultMsg = "-10 PV. Ottieni 50 Oro!";
                }
            } else {
                eventResultMsg = "L'altare ha preteso tutta la tua vita...";
            }
        } else if (pick == 2) {
            player.oro += 30;
            eventResultMsg = "Preghi davanti all'altare (+30 Oro).";
        } else {
            eventResultMsg = "Lasci la stanza in silenzio.";
        }
    } else if (currentEventId == 1) {
        if (pick == 1) {
            int before = player.pv;
            player.pv = std::min(player.pvMax, player.pv + 20);
            Audio::playSfx(SFX_HEAL);
            eventResultMsg = "L'acqua stellare ti cura di " + Data::intToStr(player.pv - before) + " PV!";
        } else if (pick == 2) {
            player.pvMax += 5; player.pv += 5;
            eventResultMsg = "La fonte tempra il tuo spirito (+5 PV Massimi)!";
        } else {
            eventResultMsg = "Non bevi dalla fonte.";
        }
    } else if (currentEventId == 2) {
        if (pick == 1 && player.mazzo.size() > 1) {
            size_t rem = 0;
            for (size_t i = 0; i < player.mazzo.size(); ++i) {
                if (player.mazzo[i].rarita == CR_BASE) { rem = i; break; }
            }
            std::string nm = player.mazzo[rem].nome;
            player.mazzo.erase(player.mazzo.begin() + static_cast<int>(rem));
            eventResultMsg = "Lo specchio dissolve una tua carta base (" + nm + "), rendendo il mazzo piu' snello!";
        } else if (pick == 2) {
            player.oro += 45;
            player.pv = std::max(0, player.pv - 6);
            eventResultMsg = "Frantumi lo specchio: +45 Oro, -6 PV!";
        } else {
            eventResultMsg = "Eviti il riflesso.";
        }
    } else if (currentEventId == 3) {
        if (pick == 1) {
            CardId rarePool[3] = {CID_FORGIA_ETERNA, CID_SFERA_CRONO, CID_DANZA_CREPUSCOLO};
            Card c = Data::makeCard(rarePool[static_cast<int>(player.classe)], false);
            player.mazzo.push_back(c);
            player.oro = std::max(0, player.oro - 35);
            Audio::playSfx(SFX_CARD);
            eventResultMsg = "Vespera ti cede una carta rara: " + c.nome + " (-35 Oro)!";
        } else if (pick == 2) {
            if (static_cast<int>(player.pozioni.size()) < player.maxPozioni) {
                Potion p = Data::randomPotion();
                player.pozioni.push_back(p);
                eventResultMsg = "Scambi un segreto con Vespera e ottieni: " + p.nome + "!";
            } else {
                player.oro += 20;
                eventResultMsg = "Vespera ti offre 20 Oro.";
            }
        } else {
            eventResultMsg = "Prosegui il cammino.";
        }
    } else {
        if (pick == 1) {
            std::vector<size_t> upg;
            for (size_t i = 0; i < player.mazzo.size(); ++i) if (Data::canUpgrade(player.mazzo[i])) upg.push_back(i);
            if (!upg.empty()) {
                size_t idx = upg[static_cast<size_t>(std::rand()) % upg.size()];
                Data::upgradeCard(player.mazzo[idx]);
                eventResultMsg = "Mastro Torin riforgia gratis: " + player.mazzo[idx].nome + "!";
            } else {
                eventResultMsg = "Le tue carte sono gia' perfette!";
            }
        } else if (pick == 2) {
            player.pv = std::min(player.pvMax, player.pv + 14);
            eventResultMsg = "Riposi alla piccola incudine (+14 PV)!";
        } else {
            eventResultMsg = "Saluti Torin e riparti.";
        }
    }
    eventStep = 1;
}

void Game2D::renderEvent() {
    Sprites::drawBackground(eng, currentActBg());
    drawTopHud(false);

    eng.drawOrnatePanel(36, 44, 568, 330, Pal::CYAN, 0xCC11101C);
    Sprites::drawNpcPortrait(eng, eventNpc, 64, 68, 2);

    std::string title = "EVENTO MISTERIOSO";
    if (eventNpc == NPC_KAEL) title = "FRATE KAEL, LO SCRIBA";
    else if (eventNpc == NPC_TORIN) title = "OFFICINA DI MASTRO TORIN";
    else if (currentEventId == 3) title = "INCONTRO CON VESPERA";

    eng.drawText(152, 66, title, Pal::CYAN, 2);

    if (eventStep == 1) {
        eng.drawUndertaleBox(152, 96, 416, 98, Pal::WHITE, Pal::BLACK);
        drawTextWrapped(eng, 166, 112, 388, eventResultMsg, Pal::CREAM);
        eng.drawButton(220, 260, 200, 32, "(A) Prosegui", true, true, Pal::YELLOW);
        return;
    }

    std::string prompt, o1, o2, o3;
    if (currentEventId == 11) {
        prompt = "Frate Kael e' bloccato tra le macerie delle Catacombe: \"L'Orologiaio non era malvagio, ma la Guglia sta divorando il tempo!\"";
        o1 = "Aiutalo a uscire (-5 PV, +40 Oro)";
        o2 = "Ascolta i suoi appunti (Ottieni Pozione casuale)";
        o3 = "Prosegui oltre";
    } else if (currentEventId == 12) {
        prompt = "Nella Citta' di Vetro ritrovi Kael davanti a una lapide runica: \"L'Architetto Cavo protegge la chiave del terzo regno.\"";
        o1 = "Fatti incidere una runa (Potenzia carta casuale)";
        o2 = "Ascolta l'inno di vetro (+6 PV Massimi)";
        o3 = "Saluta e avanza";
    } else if (currentEventId == 13) {
        prompt = "Alle soglie dell'Eclissi, Kael ti porge una pergamena tremante: \"Sei l'unica speranza per spezzare il pendolo!\"";
        o1 = "Accetta il suo Artefatto nascosto";
        o2 = "Fatti curare prima del Boss (+25 PV)";
        o3 = "Avanza da solo";
    } else if (currentEventId == 0) {
        prompt = "Un Altare cremisi pulsa d'energia antica nella penombra.";
        o1 = "Offri sangue (-10 PV -> Reliquia casuale)";
        o2 = "Prega in silenzio (+30 Oro)";
        o3 = "Ignora l'altare";
    } else if (currentEventId == 1) {
        prompt = "Una fonte d'acqua stellare sgorga tra le pietre spezzate.";
        o1 = "Bevi l'acqua (+20 PV)";
        o2 = "Medita (+5 PV Massimi)";
        o3 = "Prosegui";
    } else if (currentEventId == 2) {
        prompt = "Uno Specchio d'Ossidiana riflette le tue carte.";
        o1 = "Purifica il mazzo (Rimuovi una carta Base)";
        o2 = "Frantuma lo specchio (+45 Oro, -6 PV)";
        o3 = "Allontanati";
    } else if (currentEventId == 3) {
        prompt = "Vespera ti ferma in un passaggio segreto: \"Ho una carta rara solo per te, ma voglio 35 Oro.\"";
        o1 = "Compra carta Rara di classe (-35 Oro)";
        o2 = "Scambia informazioni (Pozione casuale)";
        o3 = "Declina l'offerta";
    } else {
        prompt = "Trovi Mastro Torin accanto a una forgia portatile ancora calda.";
        o1 = "Forgia gratuita (Potenzia una carta casuale)";
        o2 = "Riposa (+14 PV)";
        o3 = "Prosegui";
    }

    eng.drawUndertaleBox(152, 94, 416, 86, Pal::WHITE, Pal::BLACK);
    drawTextWrapped(eng, 166, 108, 388, prompt, Pal::CREAM);

    eng.drawButton(64, 210, 512, 36, (eventFocus == 0 ? "(A) " : "[1] ") + o1, eventFocus == 0, true, Pal::YELLOW);
    eng.drawButton(64, 256, 512, 36, (eventFocus == 1 ? "(A) " : "[2] ") + o2, eventFocus == 1, true, Pal::CYAN);
    eng.drawButton(64, 302, 512, 36, (eventFocus == 2 ? "(A) " : "[3] ") + o3, eventFocus == 2, true, Pal::GRAY);
}

// ============================================================
// VISUALIZZATORE MAZZO (CON LB/RB TAB IN COMBATTIMENTO) + INSPECTOR
// ============================================================

void Game2D::updateDeckView() {
    if (!deckViewPtr) {
        state = returnState;
        return;
    }
    if (eng.navCancel() || eng.wasPadPressed(PAD_VIEW) || eng.wasKeyPressed('0') || eng.wasKeyPressed('M') ||
        (eng.wasMouseClicked() && eng.mouseInRect(250, 356, 140, 24))) {
        Audio::playSfx(SFX_CLICK);
        state = returnState;
        return;
    }

    // In combattimento LB / RB alterna tra Mazzo Completo, Pila di Pesca e Pila Scarti!
    if (returnState == GS_COMBAT && (eng.wasPadPressed(PAD_LB) || eng.wasPadPressed(PAD_RB))) {
        int tab = 0;
        if (deckViewPtr == &drawPile) tab = 1;
        else if (deckViewPtr == &discardPile) tab = 2;
        tab = eng.wasPadPressed(PAD_RB) ? ((tab + 1) % 3) : ((tab + 2) % 3);
        if (tab == 0) { deckViewPtr = &player.mazzo; deckViewTitle = "MAZZO COMPLETO"; }
        else if (tab == 1) { deckViewPtr = &drawPile; deckViewTitle = "PILA DI PESCA"; }
        else { deckViewPtr = &discardPile; deckViewTitle = "PILA DEGLI SCARTI"; }
        deckScrollOffset = 0;
        listFocus = 0;
        Audio::playSfx(SFX_CLICK);
    }

    int total = static_cast<int>(deckViewPtr->size());
    if (total > 0) {
        if (listFocus >= total) listFocus = total - 1;
        if (listFocus < 0) listFocus = 0;

        if (eng.navDown()) {
            listFocus = (listFocus + 1) % total;
            Audio::playSfx(SFX_CLICK);
        }
        if (eng.navUp()) {
            listFocus = (listFocus + total - 1) % total;
            Audio::playSfx(SFX_CLICK);
        }
        if (listFocus < deckScrollOffset) deckScrollOffset = listFocus;
        if (listFocus >= deckScrollOffset + 10) deckScrollOffset = listFocus - 9;

        if (eng.navConfirm() || eng.navInspect()) {
            openCardInspector((*deckViewPtr)[static_cast<size_t>(listFocus)], GS_DECK_VIEW);
            return;
        }
    }

    for (int row = 0; row < 10; ++row) {
        int idx = deckScrollOffset + row;
        if (idx >= total) break;
        int by = 68 + row * 28;
        if (!eng.isPadMode() && eng.mouseInRect(28, by, 584, 24)) listFocus = idx;
        if (eng.wasMouseClicked() && eng.mouseInRect(28, by, 584, 24)) {
            openCardInspector((*deckViewPtr)[static_cast<size_t>(idx)], GS_DECK_VIEW);
            return;
        }
    }
}

void Game2D::renderDeckView() {
    Sprites::drawBackground(eng, (returnState == GS_TITLE) ? BG_TITLE : currentActBg());
    if (returnState != GS_TITLE) drawTopHud(returnState == GS_COMBAT);

    eng.drawOrnatePanel(14, 34, 612, 356, Pal::CYAN, 0xE010101C);
    int total = deckViewPtr ? static_cast<int>(deckViewPtr->size()) : 0;
    std::string hdr = deckViewTitle + " (" + Data::intToStr(total) + " carte)";
    if (returnState == GS_COMBAT) hdr += "  [LB/RB cambia pila]";
    eng.drawTextCentered(320, 44, hdr, Pal::CYAN, 1);

    if (deckViewPtr && total > 0) {
        for (int row = 0; row < 10; ++row) {
            int idx = deckScrollOffset + row;
            if (idx >= total) break;
            const Card& c = (*deckViewPtr)[static_cast<size_t>(idx)];
            int by = 68 + row * 28;
            bool focused = (idx == listFocus);
            unsigned int col = cardTypeColor(c.tipo);
            eng.drawUndertaleBox(28, by, 584, 24, focused ? Pal::YELLOW : col, focused ? Pal::DARK_BLUE : Pal::PANEL_BG);

            Sprites::drawCardArt(eng, c, 36, by + 7);
            std::string costStr = c.giocabile ? ("[" + Data::intToStr(c.costo) + "E]") : "[--]";
            eng.drawText(52, by + 8, costStr, Pal::YELLOW, 1);
            eng.drawText(84, by + 8, c.nome, c.potenziata ? Pal::GREEN : col, 1);
            eng.drawText(224, by + 8, c.descrizione, Pal::CREAM, 1);
            if (focused) eng.drawText(526, by + 8, "(A) Dettagli", Pal::YELLOW, 1);
        }
    } else {
        eng.drawTextCentered(320, 180, "(Pila vuota)", Pal::GRAY, 1);
    }

    eng.drawText(28, 364, "Su/Giu: Scorri | (A)/(X): Scheda Carta", Pal::LIGHT_GRAY, 1);
    eng.drawButton(460, 356, 152, 24, "(B) Chiudi", eng.mouseInRect(460, 356, 152, 24), true, Pal::WHITE);
}

void Game2D::updateCardInspect() {
    if (eng.navCancel() || eng.navConfirm() || eng.navInspect() ||
        eng.wasKeyPressed('0') || eng.wasKeyPressed(VK_SPACE) ||
        (eng.wasMouseClicked() && eng.mouseInRect(250, 354, 140, 26))) {
        Audio::playSfx(SFX_CLICK);
        state = inspectReturnState;
    }
}

void Game2D::renderCardInspect() {
    Sprites::drawBackground(eng, (inspectReturnState == GS_TITLE) ? BG_TITLE : currentActBg());
    if (inspectReturnState != GS_TITLE) drawTopHud(inspectReturnState == GS_COMBAT);

    eng.drawOrnatePanel(18, 38, 604, 350, Pal::GOLD, 0xEC0E0E18);
    eng.drawTextCentered(320, 48, "SCHEDA DETTAGLIATA DELLA CARTA", Pal::GOLD, 1);

    unsigned int col = cardTypeColor(inspectCard.tipo);
    eng.drawOrnatePanel(36, 68, 196, 272, col, Pal::PANEL_BG);
    eng.fillRect(40, 72, 188, 24, (inspectCard.tipo == CT_ATTACCO) ? Pal::DARK_RED : (inspectCard.tipo == CT_ABILITA ? Pal::DARK_BLUE : Pal::DARK_PURPLE));
    eng.drawText(48, 80, inspectCard.nome, inspectCard.potenziata ? Pal::GREEN : Pal::WHITE, 1);
    std::string costS = inspectCard.giocabile ? (Data::intToStr(inspectCard.costo) + "E") : "--";
    eng.drawText(202, 80, costS, Pal::YELLOW, 1);

    eng.drawUndertaleBox(64, 108, 140, 62, Pal::STONE, Pal::BLACK);
    Sprites::drawCardArt(eng, inspectCard, 124, 128);
    eng.drawTextCentered(134, 152, Data::cardTypeLabel(inspectCard.tipo) + " | " + Data::cardRarityLabel(inspectCard.rarita), Pal::LIGHT_GRAY, 1);

    drawTextWrapped(eng, 48, 184, 172, inspectCard.descrizione, Pal::CREAM);
    eng.drawLine(48, 256, 220, 256, Pal::DARK_GRAY);
    drawTextWrapped(eng, 48, 266, 172, "\"" + inspectCard.lore + "\"", Pal::GRAY);

    eng.drawOrnatePanel(248, 68, 356, 98, Pal::GREEN, Pal::BLACK);
    if (Data::canUpgrade(inspectCard)) {
        Card upg = inspectCard;
        Data::upgradeCard(upg);
        eng.drawText(260, 78, "ANTEPRIMA POTENZIAMENTO (+)", Pal::GREEN, 1);
        eng.drawText(260, 96, upg.nome + "  (Costo: " + Data::intToStr(upg.costo) + "E)", Pal::YELLOW, 1);
        drawTextWrapped(eng, 260, 114, 330, upg.descrizione, Pal::CREAM);
    } else if (inspectCard.potenziata) {
        eng.drawText(260, 82, "CARTA GIA' POTENZIATA (+)", Pal::GREEN, 1);
        eng.drawText(260, 104, "Ha raggiunto il massimo potere di forgia!", Pal::LIGHT_GRAY, 1);
    } else {
        eng.drawText(260, 82, "CARTA DI STATO", Pal::MAGENTA, 1);
        eng.drawText(260, 104, "Non puo' essere potenziata. Rimuovibile dal Mercante.", Pal::LIGHT_GRAY, 1);
    }

    eng.drawOrnatePanel(248, 176, 356, 164, Pal::CYAN, Pal::BLACK);
    eng.drawText(260, 186, "GUIDA AGLI EFFETTI E PAROLE CHIAVE:", Pal::CYAN, 1);

    int gy = 206;
    if (inspectCard.calore > 0 || inspectCard.id == CID_COLPO_FUSIONE || inspectCard.id == CID_SCUDO_INCANDESCENTE || inspectCard.id == CID_CUORE_VULCANICO) {
        Sprites::drawStatusIcon(eng, SI_HEAT, 260, gy);
        eng.drawText(276, gy + 2, "CALORE: a 3+, il prossimo Attacco consuma 3 Calore (+6/+10 danni).", Pal::ORANGE, 1);
        gy += 20;
    }
    if (inspectCard.eco > 0 || inspectCard.id == CID_DISTORSIONE) {
        Sprites::drawStatusIcon(eng, SI_ECHO, 260, gy);
        eng.drawText(276, gy + 2, "ECO: riduce di 1 il costo in Energia della prossima carta.", Pal::CYAN, 1);
        gy += 20;
    }
    if (inspectCard.gelo > 0) {
        Sprites::drawStatusIcon(eng, SI_ECHO, 260, gy);
        eng.drawText(276, gy + 2, "GELO: riduce ogni attacco del nemico di -1 danno per stack.", Pal::CYAN, 1);
        gy += 20;
    }
    if (inspectCard.cambiaLuna > 0 || inspectCard.id == CID_MORSO_ECLISSI || inspectCard.id == CID_BENEDIZIONE_NOTTE) {
        Sprites::drawStatusIcon(eng, SI_MOON_RED, 260, gy);
        eng.drawText(276, gy + 2, "LUNA: Crescente da' +2 Scudo; Luna Rossa da' +3 Danni.", Pal::MAGENTA, 1);
        gy += 20;
    }
    if (inspectCard.vulnerabile > 0) {
        Sprites::drawStatusIcon(eng, SI_VULNERABLE, 260, gy);
        eng.drawText(276, gy + 2, "VULNERABILE: il bersaglio subisce +50% danni dagli attacchi.", Pal::MAGENTA, 1);
        gy += 20;
    }
    if (inspectCard.debole > 0) {
        Sprites::drawStatusIcon(eng, SI_WEAK, 260, gy);
        eng.drawText(276, gy + 2, "DEBOLE: gli attacchi del bersaglio infliggono -25% danni.", Pal::YELLOW, 1);
        gy += 20;
    }
    if (inspectCard.veleno > 0) {
        Sprites::drawStatusIcon(eng, SI_POISON, 260, gy);
        eng.drawText(276, gy + 2, "VELENO: ignora Scudo a inizio turno nemico e cala di 1.", Pal::GREEN, 1);
        gy += 20;
    }
    if (inspectCard.esaurisci) {
        Sprites::drawStatusIcon(eng, SI_BOLT, 260, gy);
        eng.drawText(276, gy + 2, "ESAURISCI: viene rimossa per il resto di questo scontro.", Pal::LIGHT_GRAY, 1);
        gy += 20;
    }
    if (inspectCard.tipo == CT_POTERE) {
        Sprites::drawStatusIcon(eng, SI_GOLD, 260, gy);
        eng.drawText(276, gy + 2, "POTERE: resta attivo per tutto il combattimento.", Pal::GOLD, 1);
        gy += 20;
    }
    if (gy == 206) {
        eng.drawText(260, gy, "Carta base: interagisce con Forza (+danni) e Scudo.", Pal::LIGHT_GRAY, 1);
    }

    eng.drawButton(250, 354, 140, 26, "(B) Indietro", true, true, Pal::YELLOW);
}

// ============================================================
// VITTORIA / SCONFITTA
// ============================================================

void Game2D::updateEndScreen(bool) {
    if (eng.navConfirm() || eng.navCancel() || eng.wasKeyPressed(VK_SPACE) ||
        (eng.wasMouseClicked() && eng.mouseInRect(220, 326, 200, 30))) {
        Audio::playSfx(SFX_CLICK);
        state = GS_TITLE;
        syncMusic();
    }
}

void Game2D::renderEndScreen(bool victory) {
    Sprites::drawBackground(eng, victory ? BG_TITLE : currentActBg());
    eng.drawOrnatePanel(56, 36, 528, 336, victory ? Pal::GOLD : Pal::RED, 0xDF0E0D16);

    eng.drawTextCentered(320, 56,
                         victory ? "VITTORIA! L'OROLOGIAIO E' CADUTO!" : "SEI STATO SCONFITTO...",
                         victory ? Pal::GOLD : Pal::RED, 2);

    Sprites::drawHeroPortrait(eng, player.classe, 288, 92, 2);

    std::string epilogue = victory
        ? "Con l'ultimo rintocco dell'Orologiaio dell'Eclissi, i tre regni della Guglia tornano finalmente a scorrere nel tempo."
        : "La Guglia d'Eclissi ha reclamato la tua anima. Ma il pendolo continua a chiamare un nuovo sfidante...";
    drawTextWrapped(eng, 96, 174, 448, epilogue, Pal::CREAM);

    eng.drawTextCentered(320, 224, "Eroe: " + player.nome, Pal::CYAN, 1);
    eng.drawTextCentered(320, 242, "Atto Raggiunto: " + Data::intToStr(currentAct) + "/3  |  Stanze Superate: " + Data::intToStr(floorsClearedTotal), Pal::WHITE, 1);
    eng.drawTextCentered(320, 260, "Nemici Sconfitti: " + Data::intToStr(enemiesDefeated) + "  |  Carte Giocate: " + Data::intToStr(cardsPlayedTotal), Pal::WHITE, 1);
    eng.drawTextCentered(320, 278, "Artefatti/Reliquie: " + Data::intToStr(static_cast<int>(player.reliquie.size())) + "  |  Oro Finale: " + Data::intToStr(player.oro), Pal::GOLD, 1);

    eng.drawButton(220, 326, 200, 30, "(A) Menu Principale", true, true, Pal::YELLOW);
}
