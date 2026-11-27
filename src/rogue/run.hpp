#pragma once
// Roguelike run state and rules (docs/roguelike.md). Pure data: no rendering, no battle hookup.
#include <cstdint>
#include <string>
#include <vector>

#include "battle/battle.hpp"
#include "chess/chess.hpp"
#include "game/game.hpp"

namespace rogue {

enum class ItemId : uint8_t {
    HealingPotion, IronHelm, Whetstone, SwiftBoots, VampiricFang, ThornMail, EmberBlade,
    GuardianCharm, RoyalSignet, ScholarsTome, RegenCharm, PhoenixFeather,
    LuckyCoin, SerratedEdge, WarHammer, ExecutionersAxe, Quicksilver, TrollBlood, BerserkerMask, TowerShield, None
};
inline constexpr int kItemCount = 20;  // real items, excluding None

enum class RelicId : uint8_t {
    GoldenIdol, Scavenger, FieldMedic, ReserveBarracks, Quartermaster, MerchantsLedger, WarDrum,
    Bloodlust, Vanguard, CavalryBanner, Overcharge, FieldPromotion, LastStand,
    LuckyClover, GlassArmy, Momentum, SiegeEngineers, CathedralBells, RoyalGuard, CompoundInterest, TreasureMap,
    TacticiansManual
};
inline constexpr int kRelicCount = 22;

struct ItemInfo { const char* name; int price; const char* effect; };
struct RelicInfo { const char* name; int price; const char* effect; };
// Piece types are chess::PieceType values (PAWN=1 .. KING=6).
struct PieceInfo { const char* name; int price; int odds[3]; int waveValue; };

const ItemInfo& itemInfo(ItemId id);
const RelicInfo& relicInfo(RelicId id);
const PieceInfo& pieceInfo(int type);
int stageBand(int stage);  // 0: stages 1-4, 1: 5-9, 2: 10+

// Deterministic across compilers: no std distributions.
struct Rng {
    uint64_t state = 1;
    uint64_t next();
    int range(int n);  // 0..n-1, n >= 1
};

struct OwnedPiece {
    int id = 0;
    int type = 0;
    int dmg = 0;  // damage taken; hp = maxHp - dmg
    ItemId item = ItemId::None;
    int square = -1;  // 0..15 on the board (a1 = 0), -1 = bench
};

struct PieceOffer { int type = 0; bool sold = false; };
struct ItemOffer { ItemId item = ItemId::None; bool sold = false; };
struct RelicOffer { RelicId relic = RelicId::GoldenIdol; bool sold = false; };

struct Shop {
    std::vector<PieceOffer> pieces;
    std::vector<ItemOffer> items;
    std::vector<RelicOffer> relics;
    int rerolls = 0;
};

struct RunStats { int stagesCleared = 0, battlesWon = 0, piecesLost = 0, goldEarned = 0; };

struct Run {
    int stage = 1;  // the next stage to play
    int gold = 0;
    std::vector<OwnedPiece> pieces;
    std::vector<ItemId> stash;
    std::vector<RelicId> relics;
    Rng rng;
    int nextId = 1;
    RunStats stats;
    Shop shop;
};

struct WaveUnit { int type; int square; ItemId item; };

Run newRun(uint64_t seed);
bool hasRelic(const Run& r, RelicId id);
OwnedPiece* findPiece(Run& r, int pieceId);
const OwnedPiece* findPiece(const Run& r, int pieceId);
int boardCount(const Run& r);
int benchCount(const Run& r);
int deployCap(const Run& r);
int benchSlots(const Run& r);
// What the piece's item and the run's relics do in battle; maxHp() below agrees with it.
battle::Mods modsFor(const Run& r, const OwnedPiece& p);
battle::Mods enemyMods(ItemId item);  // wave pieces carry an item but no relics
game::RogueRules rulesFor(const Run& r);
// The stage to play: board pieces as White on their squares, the wave as Black, White to move. `out`
// receives each piece's unit (rogue id, mods, damage).
chess::Position stagePosition(const Run& r, const std::vector<WaveUnit>& wave, battle::Units& out);
int maxHp(const Run& r, const OwnedPiece& p);
int hp(const Run& r, const OwnedPiece& p);
void heal(const Run& r, OwnedPiece& p, int amount);  // never above maxHp

int interest(const Run& r);
int stageReward(const Run& r);
int scavengerGold(const Run& r, int kills);

void rollShop(Run& r);  // fresh shop, rerolls = 0
int rerollCost(const Run& r);
bool reroll(Run& r);
bool buyPiece(Run& r, int offerIndex);  // goes to the bench
bool buyItem(Run& r, int offerIndex);   // goes to the stash; potions use buyPotion
bool buyPotion(Run& r, int offerIndex, int targetPieceId);
bool buyRelic(Run& r, int offerIndex);

bool attachItem(Run& r, int stashIndex, int pieceId);  // free; displaced item returns to the stash
bool moveItem(Run& r, int fromPieceId, int toPieceId);  // costs 1 gold
bool sellPiece(Run& r, int pieceId);
bool place(Run& r, int pieceId, int square);  // swaps if occupied
bool toBench(Run& r, int pieceId);

std::vector<WaveUnit> makeWave(Run& r);  // enemy squares 48..63; advances the run rng
bool onPieceDied(Run& r, int pieceId);
void onStageCleared(Run& r, int kills);

// Copies a finished stage back onto the run: white survivors keep their damage and type (a promoted
// pawn stays promoted), fallen units are removed with their items returned. Deploy squares stay.
void applyStageResult(Run& r, const game::Game& g);
int duelsWon(const game::Game& g);  // battles White won in the stage, from the game record

std::string serialize(const Run& r);
bool deserialize(const std::string& s, Run& out);  // out untouched on failure

// What a save holds: the screen to resume on, then the run.
enum class SavePhase { Shop, Deploy };
std::string serializeSave(const Run& r, SavePhase phase);
bool deserializeSave(const std::string& s, SavePhase& phase, Run& out);  // outputs untouched on failure

struct BestRun { int stages = 0, battles = 0; };
bool beats(const RunStats& s, const BestRun& best);
std::string serializeBest(const BestRun& b);
bool deserializeBest(const std::string& s, BestRun& out);  // out untouched on failure

}  // namespace rogue
