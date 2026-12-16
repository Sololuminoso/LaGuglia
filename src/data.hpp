#ifndef DATA_HPP
#define DATA_HPP

#include "types.hpp"
#include <string>
#include <vector>

namespace Data {

void setupPlayerClass(Player& p, HeroClass hc);
std::string className(HeroClass hc);
std::string classArchetypeTitle(HeroClass hc);
std::string classSubtitle(HeroClass hc);
std::string classLore(HeroClass hc);

Card makeCard(CardId id, bool upgraded = false);
void upgradeCard(Card& c);
bool canUpgrade(const Card& c);
std::vector<CardId> getRewardCardPool(HeroClass hc);
int getCardShopPrice(const Card& c);

Relic makeRelic(RelicId id);
std::vector<RelicId> getCollectibleRelics(const Player& p);
Relic randomArtifact(const Player& p, int act);

Potion makePotion(PotionId id);
Potion randomPotion();
int getPotionShopPrice(const Potion& p);

Enemy makeEnemy(EnemyKind kind);
void rollEnemyIntent(Enemy& e);

std::vector<EnemyKind> pickEncounter(int act, int floor, bool isMiniboss, bool isBoss);
std::string actStoryIntro(int act);
std::string actName(int act);

std::string cardTypeLabel(CardType t);
std::string cardRarityLabel(CardRarity r);
std::string intToStr(int v);

} // namespace Data

#endif
