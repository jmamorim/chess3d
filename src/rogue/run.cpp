#include "rogue/run.hpp"

#include <algorithm>
#include <sstream>

#include "battle/battle.hpp"
#include "chess/chess.hpp"

namespace rogue {

namespace {

constexpr ItemInfo kItems[kItemCount + 1] = {
    {"Healing Potion", 3, "used on purchase: fully heals one piece you pick"},
    {"Iron Helm", 4, "+25% max HP"},
    {"Whetstone", 4, "+3 ATK"},
    {"Swift Boots", 4, "+3 SPD"},
    {"Vampiric Fang", 5, "heals 25% of the damage it deals in battle"},
    {"Thorn Mail", 5, "reflects 20% of the damage it takes"},
    {"Ember Blade", 5, "its hits have a 30% chance to Burn 2"},
    {"Guardian Charm", 5, "starts every battle guarded"},
    {"Royal Signet", 5, "starts every battle with 50 ultimate charge"},
    {"Scholar's Tome", 5, "board ability cooldowns -1 turn"},
    {"Regen Charm", 5, "heals 25% of max HP after each cleared stage"},
    {"Phoenix Feather", 6, "once per stage, survives a lethal blow at 1 HP"},
    {"Lucky Coin", 4, "+15% crit chance"},
    {"Serrated Edge", 5, "its hits have a 30% chance to Bleed 2"},
    {"War Hammer", 6, "its hits have a 15% chance to Stun 1"},
    {"Executioner's Axe", 5, "+50% damage to targets below 30% HP"},
    {"Quicksilver", 4, "starts every battle Hasted for 2 turns"},
    {"Troll Blood", 5, "starts every battle with Regen for 3 turns"},
    {"Berserker Mask", 5, "+50% ATK, -25% max HP"},
    {"Tower Shield", 5, "+40% DEF, -3 SPD"},
    {"None", 0, ""},
};

constexpr RelicInfo kRelics[kRelicCount] = {
    {"Golden Idol", 8, "+2 gold per cleared stage"},
    {"Scavenger", 8, "+1 gold per enemy piece killed"},
    {"Field Medic", 10, "after each cleared stage, 2 random wounded survivors heal fully"},
    {"Reserve Barracks", 10, "+1 deploy cap"},
    {"Quartermaster", 8, "+3 bench slots"},
    {"Merchant's Ledger", 8, "shops offer 1 extra piece, and the first reroll is free"},
    {"War Drum", 12, "all your pieces start battles empowered (+60% first hit)"},
    {"Bloodlust", 10, "a piece of yours that wins a battle heals 30% of its max HP"},
    {"Vanguard", 8, "your pawns have +50% max HP"},
    {"Cavalry Banner", 8, "your knights get +3 ATK and +2 SPD"},
    {"Overcharge", 10, "your pieces start battles with 30 ultimate charge"},
    {"Field Promotion", 10, "your pawns promote on rank 7"},
    {"Last Stand", 10, "while you have one piece left on the board, it gets +50% ATK and DEF"},
    {"Lucky Clover", 10, "all your pieces +10% crit chance"},
    {"Glass Army", 12, "all your pieces +30% ATK, -20% max HP"},
    {"Momentum", 10, "a piece of yours that wins a battle is empowered for its next battle"},
    {"Siege Engineers", 8, "your rooks +4 ATK, +2 DEF"},
    {"Cathedral Bells", 8, "your bishops +30% max HP and start battles with Regen for 2 turns"},
    {"Royal Guard", 10, "your queens and kings +25% max HP and start battles guarded"},
    {"Compound Interest", 8, "interest is capped at +6 instead of +3"},
    {"Treasure Map", 8, "elite stages (every 5th) pay +10 gold"},
    {"Tactician's Manual", 10, "your board ability cooldowns -1 turn"},
};

// Indexed by chess::PieceType - 1: pawn, knight, bishop, rook, queen, king.
constexpr PieceInfo kPieces[6] = {
    {"Pawn", 2, {50, 25, 10}, 1},
    {"Knight", 4, {20, 25, 25}, 3},
    {"Bishop", 4, {20, 25, 25}, 3},
    {"Rook", 6, {10, 15, 15}, 5},
    {"Queen", 10, {0, 5, 15}, 9},
    {"King", 8, {0, 5, 10}, 4},
};

constexpr int kStartGold = 6;
constexpr int kMaxBoard = 16;
constexpr int kShopPieces = 3, kShopItems = 3, kShopRelics = 3;
constexpr int kEnemyFirstSquare = 48;
constexpr int kSerialVersion = 2;
constexpr int kMaxSerialCount = 4096;  // sanity bound on counts read from a save

// Losing max HP (item removed) must not kill a piece outright.
void clampDmg(const Run& r, OwnedPiece& p) { p.dmg = std::min(p.dmg, maxHp(r, p) - 1); }

OwnedPiece& addPiece(Run& r, int type, int square) {
    OwnedPiece p;
    p.id = r.nextId++;
    p.type = type;
    p.square = square;
    r.pieces.push_back(p);
    return r.pieces.back();
}

int pickWeighted(Rng& rng, const int* weights, int n) {
    int total = 0;
    for (int i = 0; i < n; ++i) total += weights[i];
    int roll = rng.range(total);
    for (int i = 0; i < n; ++i) {
        if (roll < weights[i]) return i;
        roll -= weights[i];
    }
    return n - 1;
}

void fillShop(Run& r) {
    Shop& s = r.shop;
    s.pieces.clear();
    s.items.clear();
    s.relics.clear();
    int band = stageBand(r.stage);
    int odds[6];
    for (int i = 0; i < 6; ++i) odds[i] = kPieces[i].odds[band];
    int pieceCount = kShopPieces + (hasRelic(r, RelicId::MerchantsLedger) ? 1 : 0);
    for (int i = 0; i < pieceCount; ++i) s.pieces.push_back({pickWeighted(r.rng, odds, 6) + 1, false});
    for (int i = 0; i < kShopItems; ++i) s.items.push_back({static_cast<ItemId>(r.rng.range(kItemCount)), false});
    std::vector<RelicId> pool;
    for (int i = 0; i < kRelicCount; ++i)
        if (!hasRelic(r, static_cast<RelicId>(i))) pool.push_back(static_cast<RelicId>(i));
    for (int i = 0; i < kShopRelics && !pool.empty(); ++i) {
        int k = r.rng.range(static_cast<int>(pool.size()));
        s.relics.push_back({pool[k], false});
        pool.erase(pool.begin() + k);
    }
}

bool queenAllowed(int stage, int queens) { return stage >= 8 && (queens < 1 || stage >= 15); }

}  // namespace

const ItemInfo& itemInfo(ItemId id) {
    int i = static_cast<int>(id);
    return kItems[i >= 0 && i <= kItemCount ? i : kItemCount];
}
const RelicInfo& relicInfo(RelicId id) { return kRelics[static_cast<int>(id)]; }
const PieceInfo& pieceInfo(int type) { return kPieces[type >= chess::PAWN && type <= chess::KING ? type - 1 : 0]; }
int stageBand(int stage) { return stage <= 4 ? 0 : stage <= 9 ? 1 : 2; }

uint64_t Rng::next() {  // splitmix64
    uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}
int Rng::range(int n) { return n <= 1 ? 0 : static_cast<int>(next() % static_cast<uint64_t>(n)); }

Run newRun(uint64_t seed) {
    Run r;
    r.rng.state = seed;
    r.gold = kStartGold;
    addPiece(r, chess::PAWN, 11);
    addPiece(r, chess::PAWN, 12);
    addPiece(r, chess::KNIGHT, 6);
    rollShop(r);
    return r;
}

bool hasRelic(const Run& r, RelicId id) { return std::find(r.relics.begin(), r.relics.end(), id) != r.relics.end(); }

OwnedPiece* findPiece(Run& r, int pieceId) {
    for (auto& p : r.pieces)
        if (p.id == pieceId) return &p;
    return nullptr;
}
const OwnedPiece* findPiece(const Run& r, int pieceId) {
    for (const auto& p : r.pieces)
        if (p.id == pieceId) return &p;
    return nullptr;
}

int boardCount(const Run& r) {
    return static_cast<int>(std::count_if(r.pieces.begin(), r.pieces.end(), [](const OwnedPiece& p) { return p.square >= 0; }));
}
int benchCount(const Run& r) { return static_cast<int>(r.pieces.size()) - boardCount(r); }

int deployCap(const Run& r) {
    int cap = 4 + (r.stage - 1) / 2 + (hasRelic(r, RelicId::ReserveBarracks) ? 1 : 0);
    return std::min(cap, kMaxBoard);
}
int benchSlots(const Run& r) { return 6 + (hasRelic(r, RelicId::Quartermaster) ? 3 : 0); }

battle::Mods enemyMods(ItemId item) {
    battle::Mods m;
    switch (item) {
        case ItemId::IronHelm: m.hpPct = 25; break;
        case ItemId::Whetstone: m.atk = 3; break;
        case ItemId::SwiftBoots: m.spd = 3; break;
        case ItemId::VampiricFang: m.lifestealPct = 25; break;
        case ItemId::ThornMail: m.thornsPct = 20; break;
        case ItemId::EmberBlade: m.burnChancePct = 30; break;
        case ItemId::GuardianCharm: m.startGuard = true; break;
        case ItemId::RoyalSignet: m.startCharge = 50; break;
        case ItemId::ScholarsTome: m.cooldownCut = 1; break;
        case ItemId::PhoenixFeather: m.phoenix = true; break;
        case ItemId::LuckyCoin: m.critPct = 15; break;
        case ItemId::SerratedEdge: m.bleedChancePct = 30; break;
        case ItemId::WarHammer: m.stunChancePct = 15; break;
        case ItemId::ExecutionersAxe: m.executePct = 50; break;
        case ItemId::Quicksilver: m.startHaste = 2; break;
        case ItemId::TrollBlood: m.startRegen = 3; break;
        case ItemId::BerserkerMask: m.atkPct += 50; m.hpPct -= 25; break;
        case ItemId::TowerShield: m.defPct += 40; m.spd -= 3; break;
        default: break;
    }
    return m;
}

battle::Mods modsFor(const Run& r, const OwnedPiece& p) {
    battle::Mods m = enemyMods(p.item);
    if (p.type == chess::PAWN && hasRelic(r, RelicId::Vanguard)) m.hpPct += 50;
    if (p.type == chess::KNIGHT && hasRelic(r, RelicId::CavalryBanner)) {
        m.atk += 3;
        m.spd += 2;
    }
    if (p.type == chess::ROOK && hasRelic(r, RelicId::SiegeEngineers)) {
        m.atk += 4;
        m.def += 2;
    }
    if (p.type == chess::BISHOP && hasRelic(r, RelicId::CathedralBells)) {
        m.hpPct += 30;
        m.startRegen = std::max(m.startRegen, 2);
    }
    if ((p.type == chess::QUEEN || p.type == chess::KING) && hasRelic(r, RelicId::RoyalGuard)) {
        m.hpPct += 25;
        m.startGuard = true;
    }
    if (hasRelic(r, RelicId::LuckyClover)) m.critPct += 10;
    if (hasRelic(r, RelicId::GlassArmy)) {
        m.atkPct += 30;
        m.hpPct -= 20;
    }
    if (hasRelic(r, RelicId::TacticiansManual)) m.cooldownCut += 1;
    if (hasRelic(r, RelicId::WarDrum)) m.startEmpowered = true;
    if (hasRelic(r, RelicId::Overcharge)) m.startCharge += 30;
    m.startCharge = std::min(m.startCharge, battle::kUltimateCharge);
    return m;
}

game::RogueRules rulesFor(const Run& r) {
    game::RogueRules rules;
    rules.bloodlust = hasRelic(r, RelicId::Bloodlust);
    rules.momentum = hasRelic(r, RelicId::Momentum);
    rules.lastStand = hasRelic(r, RelicId::LastStand);
    rules.fieldPromotion = hasRelic(r, RelicId::FieldPromotion);
    return rules;
}

chess::Position stagePosition(const Run& r, const std::vector<WaveUnit>& wave, battle::Units& out) {
    chess::Position pos;
    pos.sq.fill(chess::EMPTY);
    pos.side = chess::White;
    pos.castling = 0;
    pos.ep = -1;
    pos.noCheck = true;
    out.fill({});
    for (const OwnedPiece& p : r.pieces) {
        if (p.square < 0 || p.square > 63) continue;
        pos.sq[p.square] = static_cast<int8_t>(p.type);
        battle::Unit& u = out[p.square];
        u.dmg = p.dmg;
        u.id = p.id;
        u.mods = modsFor(r, p);
    }
    for (const WaveUnit& w : wave) {
        if (w.square < 0 || w.square > 63) continue;
        pos.sq[w.square] = static_cast<int8_t>(-w.type);
        out[w.square].mods = enemyMods(w.item);
    }
    return pos;
}

int maxHp(const Run& r, const OwnedPiece& p) { return battle::maxHp(p.type, modsFor(r, p)); }
int hp(const Run& r, const OwnedPiece& p) { return maxHp(r, p) - p.dmg; }
void heal(const Run& r, OwnedPiece& p, int amount) {
    (void)r;
    p.dmg = std::max(0, p.dmg - std::max(0, amount));
}

int interest(const Run& r) { return std::min(hasRelic(r, RelicId::CompoundInterest) ? 6 : 3, r.gold / 5); }
int stageReward(const Run& r) {
    return 5 + r.stage / 2 + interest(r) + (hasRelic(r, RelicId::GoldenIdol) ? 2 : 0) +
           (r.stage % 5 == 0 && hasRelic(r, RelicId::TreasureMap) ? 10 : 0);
}
int scavengerGold(const Run& r, int kills) { return hasRelic(r, RelicId::Scavenger) ? std::max(0, kills) : 0; }

void rollShop(Run& r) {
    fillShop(r);
    r.shop.rerolls = 0;
}

int rerollCost(const Run& r) {
    if (r.shop.rerolls == 0 && hasRelic(r, RelicId::MerchantsLedger)) return 0;
    return 1 + r.shop.rerolls;
}

bool reroll(Run& r) {
    int cost = rerollCost(r);
    if (r.gold < cost) return false;
    r.gold -= cost;
    fillShop(r);
    ++r.shop.rerolls;
    return true;
}

bool buyPiece(Run& r, int i) {
    if (i < 0 || i >= static_cast<int>(r.shop.pieces.size())) return false;
    PieceOffer& o = r.shop.pieces[i];
    int price = pieceInfo(o.type).price;
    if (o.sold || r.gold < price || benchCount(r) >= benchSlots(r)) return false;
    r.gold -= price;
    o.sold = true;
    addPiece(r, o.type, -1);
    return true;
}

bool buyItem(Run& r, int i) {
    if (i < 0 || i >= static_cast<int>(r.shop.items.size())) return false;
    ItemOffer& o = r.shop.items[i];
    if (o.sold || o.item == ItemId::HealingPotion || r.gold < itemInfo(o.item).price) return false;
    r.gold -= itemInfo(o.item).price;
    o.sold = true;
    r.stash.push_back(o.item);
    return true;
}

bool buyPotion(Run& r, int i, int targetPieceId) {
    if (i < 0 || i >= static_cast<int>(r.shop.items.size())) return false;
    ItemOffer& o = r.shop.items[i];
    OwnedPiece* p = findPiece(r, targetPieceId);
    if (!p || o.sold || o.item != ItemId::HealingPotion || r.gold < itemInfo(o.item).price) return false;
    r.gold -= itemInfo(o.item).price;
    o.sold = true;
    p->dmg = 0;
    return true;
}

bool buyRelic(Run& r, int i) {
    if (i < 0 || i >= static_cast<int>(r.shop.relics.size())) return false;
    RelicOffer& o = r.shop.relics[i];
    if (o.sold || hasRelic(r, o.relic) || r.gold < relicInfo(o.relic).price) return false;
    r.gold -= relicInfo(o.relic).price;
    o.sold = true;
    r.relics.push_back(o.relic);
    return true;
}

bool attachItem(Run& r, int stashIndex, int pieceId) {
    OwnedPiece* p = findPiece(r, pieceId);
    if (!p || stashIndex < 0 || stashIndex >= static_cast<int>(r.stash.size())) return false;
    ItemId incoming = r.stash[stashIndex];
    r.stash.erase(r.stash.begin() + stashIndex);
    if (p->item != ItemId::None) r.stash.push_back(p->item);
    p->item = incoming;
    clampDmg(r, *p);
    return true;
}

bool moveItem(Run& r, int fromPieceId, int toPieceId) {
    OwnedPiece* from = findPiece(r, fromPieceId);
    OwnedPiece* to = findPiece(r, toPieceId);
    if (!from || !to || from == to || from->item == ItemId::None || r.gold < 1) return false;
    r.gold -= 1;
    if (to->item != ItemId::None) r.stash.push_back(to->item);
    to->item = from->item;
    from->item = ItemId::None;
    clampDmg(r, *from);
    clampDmg(r, *to);
    return true;
}

bool sellPiece(Run& r, int pieceId) {
    auto it = std::find_if(r.pieces.begin(), r.pieces.end(), [&](const OwnedPiece& p) { return p.id == pieceId; });
    if (it == r.pieces.end()) return false;
    r.gold += pieceInfo(it->type).price / 2;
    if (it->item != ItemId::None) r.stash.push_back(it->item);
    r.pieces.erase(it);
    return true;
}

bool place(Run& r, int pieceId, int square) {
    OwnedPiece* p = findPiece(r, pieceId);
    if (!p || square < 0 || square >= kMaxBoard || p->square == square) return false;
    OwnedPiece* other = nullptr;
    for (auto& q : r.pieces)
        if (q.square == square) other = &q;
    if (other) {
        other->square = p->square;  // a bench piece swapping in sends the occupant to the bench
        p->square = square;
        return true;
    }
    if (p->square < 0 && boardCount(r) >= deployCap(r)) return false;
    p->square = square;
    return true;
}

bool toBench(Run& r, int pieceId) {
    OwnedPiece* p = findPiece(r, pieceId);
    if (!p || p->square < 0 || benchCount(r) >= benchSlots(r)) return false;
    p->square = -1;
    return true;
}

std::vector<WaveUnit> makeWave(Run& r) {
    const int stage = r.stage;
    int budget = 3 + 2 * stage;
    std::vector<int> types;
    int queens = 0;

    auto allowed = [&](int type) {
        if (type == chess::KING) return stage >= 5;
        if (type == chess::QUEEN) return queenAllowed(stage, queens);
        return true;
    };
    auto take = [&](int type) { if (type == chess::QUEEN) ++queens; };

    while (budget > 0 && static_cast<int>(types.size()) < kMaxBoard) {
        std::vector<int> options;
        for (int t = chess::PAWN; t <= chess::KING; ++t)
            if (allowed(t) && pieceInfo(t).waveValue <= budget) options.push_back(t);
        int t = options[r.rng.range(static_cast<int>(options.size()))];  // pawn (1) always fits
        types.push_back(t);
        take(t);
        budget -= pieceInfo(t).waveValue;
    }

    // Full board with budget left: upgrade pawns so late waves get stronger, not just wider.
    while (budget > 0) {
        std::vector<int> pawns;
        for (int i = 0; i < static_cast<int>(types.size()); ++i)
            if (types[i] == chess::PAWN) pawns.push_back(i);
        std::vector<int> options;
        for (int t = chess::KNIGHT; t <= chess::KING; ++t)
            if (allowed(t) && pieceInfo(t).waveValue - 1 <= budget) options.push_back(t);
        if (pawns.empty() || options.empty()) break;
        int idx = pawns[r.rng.range(static_cast<int>(pawns.size()))];
        int t = options[r.rng.range(static_cast<int>(options.size()))];
        types[idx] = t;
        take(t);
        budget -= pieceInfo(t).waveValue - 1;
    }

    // Pawns lead on rank 7, the rest sit on rank 8; overflow takes whichever row has room.
    std::vector<int> front, back;
    for (int i = 0; i < 8; ++i) { front.push_back(kEnemyFirstSquare + i); back.push_back(kEnemyFirstSquare + 8 + i); }
    auto shuffle = [&](std::vector<int>& v) {
        for (int i = static_cast<int>(v.size()) - 1; i > 0; --i) std::swap(v[i], v[r.rng.range(i + 1)]);
    };
    shuffle(front);
    shuffle(back);
    auto pop = [](std::vector<int>& v) { int s = v.back(); v.pop_back(); return s; };

    const bool elite = stage % 5 == 0;
    std::vector<WaveUnit> wave;
    for (int t : types) {
        std::vector<int>& first = t == chess::PAWN ? front : back;
        std::vector<int>& second = t == chess::PAWN ? back : front;
        int sq = pop(first.empty() ? second : first);
        ItemId item = ItemId::None;
        if (elite) item = static_cast<ItemId>(1 + r.rng.range(kItemCount - 1));  // never the potion
        wave.push_back({t, sq, item});
    }
    return wave;
}

bool onPieceDied(Run& r, int pieceId) {
    auto it = std::find_if(r.pieces.begin(), r.pieces.end(), [&](const OwnedPiece& p) { return p.id == pieceId; });
    if (it == r.pieces.end()) return false;
    if (it->item != ItemId::None) r.stash.push_back(it->item);
    r.pieces.erase(it);
    ++r.stats.piecesLost;
    return true;
}

void onStageCleared(Run& r, int kills) {
    int reward = stageReward(r) + scavengerGold(r, kills);
    r.gold += reward;
    r.stats.goldEarned += reward;
    ++r.stats.stagesCleared;
    ++r.stats.battlesWon;

    for (auto& p : r.pieces)
        if (p.item == ItemId::RegenCharm) heal(r, p, std::max(1, maxHp(r, p) / 4));

    if (hasRelic(r, RelicId::FieldMedic)) {
        std::vector<int> wounded;
        for (int i = 0; i < static_cast<int>(r.pieces.size()); ++i)
            if (r.pieces[i].dmg > 0) wounded.push_back(i);
        for (int n = 0; n < 2 && !wounded.empty(); ++n) {
            int k = r.rng.range(static_cast<int>(wounded.size()));
            r.pieces[wounded[k]].dmg = 0;
            wounded.erase(wounded.begin() + k);
        }
    }

    ++r.stage;
    rollShop(r);
}

void applyStageResult(Run& r, const game::Game& g) {
    for (int s = 0; s < 64; ++s) {
        const int8_t piece = g.pos().sq[s];
        const int id = g.units()[s].id;
        if (piece <= 0 || id < 0) continue;
        OwnedPiece* p = findPiece(r, id);
        if (!p) continue;
        p->type = piece;
        p->dmg = g.units()[s].dmg;
        clampDmg(r, *p);
    }
    for (int id : g.fallen()) onPieceDied(r, id);
}

int duelsWon(const game::Game& g) {
    int won = 0;
    for (size_t i = 0; i < g.moves().size(); ++i) {
        const chess::Move& m = g.moves()[i];
        if (game::isAbility(m) || game::isPass(m) || !(m.flags & chess::CAPTURE)) continue;
        const chess::Side mover = g.history()[i].side;
        const chess::Position& after = i + 1 < g.history().size() ? g.history()[i + 1] : g.pos();
        const bool attackerWon = after.sq[m.to] != chess::EMPTY && chess::sideOf(after.sq[m.to]) == mover;
        if ((mover == chess::White) == attackerWon) ++won;
    }
    return won;
}

std::string serialize(const Run& r) {
    std::ostringstream o;
    o << kSerialVersion << ' ' << r.stage << ' ' << r.gold << ' ' << r.rng.state << ' ' << r.nextId << ' '
      << r.stats.stagesCleared << ' ' << r.stats.battlesWon << ' ' << r.stats.piecesLost << ' ' << r.stats.goldEarned;
    o << ' ' << r.pieces.size();
    for (const auto& p : r.pieces)
        o << ' ' << p.id << ' ' << p.type << ' ' << p.dmg << ' ' << static_cast<int>(p.item) << ' ' << p.square;
    o << ' ' << r.stash.size();
    for (ItemId i : r.stash) o << ' ' << static_cast<int>(i);
    o << ' ' << r.relics.size();
    for (RelicId i : r.relics) o << ' ' << static_cast<int>(i);
    o << ' ' << r.shop.rerolls << ' ' << r.shop.pieces.size();
    for (const auto& x : r.shop.pieces) o << ' ' << x.type << ' ' << x.sold;
    o << ' ' << r.shop.items.size();
    for (const auto& x : r.shop.items) o << ' ' << static_cast<int>(x.item) << ' ' << x.sold;
    o << ' ' << r.shop.relics.size();
    for (const auto& x : r.shop.relics) o << ' ' << static_cast<int>(x.relic) << ' ' << x.sold;
    return o.str();
}

namespace {

struct Reader {
    std::istringstream in;
    bool ok = true;
    explicit Reader(const std::string& s) : in(s) {}
    long long num(long long lo, long long hi) {
        long long v = 0;
        if (!ok || !(in >> v) || v < lo || v > hi) { ok = false; return lo; }
        return v;
    }
    int i(long long lo, long long hi) { return static_cast<int>(num(lo, hi)); }
    uint64_t u64() {
        uint64_t v = 0;
        std::string tok;
        if (!ok || !(in >> tok) || tok.empty() || tok.size() > 20 || tok.find_first_not_of("0123456789") != std::string::npos) {
            ok = false;
            return 0;
        }
        for (char c : tok) {
            uint64_t d = static_cast<uint64_t>(c - '0');
            if (v > (UINT64_MAX - d) / 10) { ok = false; return 0; }
            v = v * 10 + d;
        }
        return v;
    }
};

}  // namespace

bool deserialize(const std::string& s, Run& out) {
    Reader rd(s);
    constexpr long long kBig = 1000000000;
    Run r;
    if (rd.i(0, kBig) != kSerialVersion) return false;
    r.stage = rd.i(1, kBig);
    r.gold = rd.i(0, kBig);
    r.rng.state = rd.u64();
    r.nextId = rd.i(1, kBig);
    r.stats.stagesCleared = rd.i(0, kBig);
    r.stats.battlesWon = rd.i(0, kBig);
    r.stats.piecesLost = rd.i(0, kBig);
    r.stats.goldEarned = rd.i(0, kBig);
    int n = rd.i(0, kMaxSerialCount);
    for (int k = 0; k < n && rd.ok; ++k) {
        OwnedPiece p;
        p.id = rd.i(1, kBig);
        p.type = rd.i(chess::PAWN, chess::KING);
        p.dmg = rd.i(0, kBig);
        p.item = static_cast<ItemId>(rd.i(0, kItemCount));
        p.square = rd.i(-1, kMaxBoard - 1);
        r.pieces.push_back(p);
    }
    n = rd.i(0, kMaxSerialCount);
    for (int k = 0; k < n && rd.ok; ++k) r.stash.push_back(static_cast<ItemId>(rd.i(0, kItemCount - 1)));
    n = rd.i(0, kRelicCount);
    for (int k = 0; k < n && rd.ok; ++k) r.relics.push_back(static_cast<RelicId>(rd.i(0, kRelicCount - 1)));
    r.shop.rerolls = rd.i(0, kBig);
    n = rd.i(0, kMaxSerialCount);
    for (int k = 0; k < n && rd.ok; ++k) {
        int t = rd.i(chess::PAWN, chess::KING);
        r.shop.pieces.push_back({t, rd.i(0, 1) != 0});
    }
    n = rd.i(0, kMaxSerialCount);
    for (int k = 0; k < n && rd.ok; ++k) {
        ItemId it = static_cast<ItemId>(rd.i(0, kItemCount - 1));
        r.shop.items.push_back({it, rd.i(0, 1) != 0});
    }
    n = rd.i(0, kMaxSerialCount);
    for (int k = 0; k < n && rd.ok; ++k) {
        RelicId id = static_cast<RelicId>(rd.i(0, kRelicCount - 1));
        r.shop.relics.push_back({id, rd.i(0, 1) != 0});
    }
    std::string extra;
    if (!rd.ok || (rd.in >> extra)) return false;
    out = std::move(r);
    return true;
}

std::string serializeSave(const Run& r, SavePhase phase) {
    return std::string(phase == SavePhase::Shop ? "shop" : "deploy") + "\n" + serialize(r);
}

bool deserializeSave(const std::string& s, SavePhase& phase, Run& out) {
    const size_t nl = s.find('\n');
    if (nl == std::string::npos) return false;
    const std::string token = s.substr(0, nl);
    if (token != "shop" && token != "deploy") return false;
    if (!deserialize(s.substr(nl + 1), out)) return false;
    phase = token == "shop" ? SavePhase::Shop : SavePhase::Deploy;
    return true;
}

bool beats(const RunStats& s, const BestRun& best) {
    return s.stagesCleared > best.stages || (s.stagesCleared == best.stages && s.battlesWon > best.battles);
}

std::string serializeBest(const BestRun& b) { return std::to_string(b.stages) + " " + std::to_string(b.battles); }

bool deserializeBest(const std::string& s, BestRun& out) {
    std::istringstream in(s);
    long long stages = 0, battles = 0;
    std::string extra;
    constexpr long long kBig = 1000000000;
    if (!(in >> stages >> battles) || (in >> extra) || stages < 0 || battles < 0 || stages > kBig || battles > kBig) return false;
    out = {static_cast<int>(stages), static_cast<int>(battles)};
    return true;
}

}  // namespace rogue
