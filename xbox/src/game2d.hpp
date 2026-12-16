#ifndef GAME2D_XBOX_HPP
#define GAME2D_XBOX_HPP

#include "engine2d.hpp"
#include "sprites.hpp"
#include "types.hpp"
#include <string>
#include <vector>

enum GameState {
    GS_TITLE = 0,
    GS_STORY,
    GS_MAP,
    GS_COMBAT,
    GS_POTIONS,
    GS_REWARD,
    GS_TREASURE,
    GS_CAMPFIRE,
    GS_CAMPFIRE_FORGE,
    GS_MERCHANT,
    GS_EVENT,
    GS_DECK_VIEW,
    GS_CARD_INSPECT,
    GS_VICTORY,
    GS_DEFEAT
};

struct ShopCardEntry {
    Card card;
    int price;
    bool sold;
};

class Game2D {
public:
    Game2D();
    void run();

    bool initGame();
    bool stepFrame();
    void shutdownGame();

private:
    Engine2D eng;
    GameState state;
    GameState returnState;

    Player player;
    int currentAct;
    ActMap actMap;

    // Cursori di navigazione Controller Xbox
    int titleFocus;
    int mapFocusCol;
    int handFocus;
    int potionFocus;
    int rewardFocus;
    int campFocus;
    int shopFocus;
    int eventFocus;
    int listFocus;

    // Statistiche
    int enemiesDefeated;
    int cardsPlayedTotal;
    int floorsClearedTotal;

    // Combattimento
    std::vector<Enemy> enemies;
    std::vector<Card> drawPile;
    std::vector<Card> hand;
    std::vector<Card> discardPile;
    std::vector<Card> exhaustPile;
    int energy;
    int turnNumber;
    int selectedTarget;
    bool isMinibossFight;
    bool isBossFight;
    float heroFlashTimer;
    float heroLunge;
    std::string combatLog;
    std::vector<FloatingText> floatTexts;

    // Ricompense & Tesoro
    std::vector<Card> rewardCards;
    int rewardGold;
    std::string rewardExtraMsg;
    bool treasureOpened;
    bool treasureFromBoss;
    bool treasureFromMiniboss;
    Relic treasureArtifact;
    int treasureGold;
    std::string treasurePotionMsg;

    // Mercante (Vespera)
    std::vector<ShopCardEntry> shopCards;
    Potion shopPotion;
    bool shopPotionSold;
    Relic shopRelic;
    bool shopHasRelic;
    bool shopRemoveUsed;
    bool shopRemovingCard;
    std::string shopMsg;

    // Evento & Personaggi ricorrenti
    int currentEventId;
    int eventStep;
    NpcId eventNpc;
    std::string eventResultMsg;

    // Deck view & Card Inspector
    int deckScrollOffset;
    std::string deckViewTitle;
    const std::vector<Card>* deckViewPtr;
    std::vector<Card> previewDeckBuf;
    Card inspectCard;
    GameState inspectReturnState;

    // Tooltip
    std::string activeTooltip;

    void startNewRun(HeroClass hc);
    void enterAct(int act);
    void syncMusic();
    void snapMapFocus();
    BgStyle currentActBg() const;

    void enterRoom(RoomType rt);
    void startCombat(const std::vector<EnemyKind>& kinds, bool miniboss, bool boss);
    void startPlayerTurn();
    void playCard(int handIdx);
    void executeEnemyTurn();
    void endCombatVictory();
    void usePotion(int idx);
    void spawnFloat(float x, float y, const std::string& txt, unsigned int col);

    void openTreasure(bool fromMiniboss, bool fromBoss);
    void openCampfire();
    void openMerchant();
    void openRandomEvent();
    void openDeckView(const std::vector<Card>* ptr, const std::string& title, GameState backTo);
    void openCardInspector(const Card& c, GameState backTo);

    void update(float dt);
    void render();

    void drawTopHud(bool showCombatInfo);
    void drawTooltipIfAny();

    void updateTitle();
    void renderTitle();
    void updateStory();
    void renderStory();
    void updateMap();
    void renderMap();
    void updateCombat(float dt);
    void renderCombat();
    void updatePotions();
    void renderPotions();
    void updateReward();
    void renderReward();
    void updateTreasure();
    void renderTreasure();
    void updateCampfire();
    void renderCampfire();
    void updateCampfireForge();
    void renderCampfireForge();
    void updateMerchant();
    void renderMerchant();
    void updateEvent();
    void renderEvent();
    void updateDeckView();
    void renderDeckView();
    void updateCardInspect();
    void renderCardInspect();
    void updateEndScreen(bool victory);
    void renderEndScreen(bool victory);
};

#endif
