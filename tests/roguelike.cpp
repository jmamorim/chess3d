// Roguelike run rules: economy, shop, deployment, waves, healing and save format.
#include <algorithm>
#include <random>
#include <set>

#include "battle/battle.hpp"
#include "chess/chess.hpp"
#include "check.hpp"
#include "rogue/run.hpp"

using namespace rogue;

static int countType(const std::vector<WaveUnit>& w, int type) {
    return static_cast<int>(std::count_if(w.begin(), w.end(), [&](const WaveUnit& u) { return u.type == type; }));
}
static int waveCost(const std::vector<WaveUnit>& w) {
    int c = 0;
    for (const auto& u : w) c += pieceInfo(u.type).waveValue;
    return c;
}

int main() {
    // newRun
    {
        Run r = newRun(7);
        expect(r.pieces.size() == 3 && r.gold == 6 && r.stage == 1 && r.relics.empty(), "newRun: 3 pieces, 6 gold, stage 1");
        int pawns = 0, knights = 0, onBoard = 0;
        std::set<int> sq;
        for (auto& p : r.pieces) {
            pawns += p.type == chess::PAWN;
            knights += p.type == chess::KNIGHT;
            onBoard += p.square >= 0 && p.square < 16;
            sq.insert(p.square);
        }
        expect(pawns == 2 && knights == 1 && onBoard == 3 && sq.size() == 3, "newRun: 2 pawns + knight on distinct back-rank squares");
        expect(r.shop.pieces.size() == 3 && r.shop.items.size() == 3 && r.shop.relics.size() == 3, "newRun: shop rolled");
    }

    // deployCap / benchSlots
    {
        Run r = newRun(1);
        expect(deployCap(r) == 4 && benchSlots(r) == 6, "stage 1: cap 4, bench 6");
        r.stage = 2; expect(deployCap(r) == 4, "stage 2 cap 4");
        r.stage = 3; expect(deployCap(r) == 5, "stage 3 cap 5");
        r.stage = 100; expect(deployCap(r) == 16, "cap maxes at 16");
        r.relics = {RelicId::ReserveBarracks, RelicId::Quartermaster};
        expect(deployCap(r) == 16 && benchSlots(r) == 9, "relics: cap still <= 16, bench 9");
        r.stage = 1; expect(deployCap(r) == 5, "Reserve Barracks +1");
    }

    // maxHp
    {
        Run r = newRun(1);
        OwnedPiece p; p.type = chess::PAWN;
        int base = battle::maxHp(chess::PAWN);
        expect(maxHp(r, p) == base, "maxHp base");
        p.item = ItemId::IronHelm;
        expect(maxHp(r, p) == base * 125 / 100, "Iron Helm +25%");
        r.relics = {RelicId::Vanguard};
        expect(maxHp(r, p) == base * 175 / 100, "Iron Helm + Vanguard stack on pawns");
        p.type = chess::KNIGHT; p.item = ItemId::None;
        expect(maxHp(r, p) == battle::maxHp(chess::KNIGHT), "Vanguard ignores knights");
    }

    // stageReward
    {
        Run r = newRun(1);
        r.gold = 0; r.stage = 1; expect(stageReward(r) == 5, "reward stage 1, no gold");
        r.stage = 7; expect(stageReward(r) == 8, "reward adds stage/2");
        r.gold = 10; expect(stageReward(r) == 10, "interest 2 at 10 gold");
        r.gold = 500; expect(stageReward(r) == 11, "interest capped at 3");
        r.relics = {RelicId::GoldenIdol}; expect(stageReward(r) == 13, "Golden Idol +2");
        r.relics = {RelicId::CompoundInterest};
        r.gold = 500; expect(interest(r) == 6, "Compound Interest caps at 6");
        r.gold = 12; expect(interest(r) == 2, "Compound Interest keeps the 1 per 5 gold rate");
        r.relics = {RelicId::TreasureMap};
        r.gold = 0;
        r.stage = 5; expect(stageReward(r) == 5 + 2 + 10, "Treasure Map pays +10 on stage 5");
        r.stage = 10; expect(stageReward(r) == 5 + 5 + 10, "Treasure Map pays +10 on stage 10");
        r.stage = 4; expect(stageReward(r) == 5 + 2, "Treasure Map pays nothing on a normal stage");
        r.stage = 6; expect(stageReward(r) == 5 + 3, "Treasure Map pays nothing the stage after an elite");
        r.stage = 5;
        expect(!makeWave(r).empty() && makeWave(r)[0].item != ItemId::None, "stage 5 is elite: wave pieces carry items");
        r.stage = 4;
        expect(makeWave(r)[0].item == ItemId::None, "stage 4 is not elite");
        expect(scavengerGold(r, 4) == 0, "no Scavenger, no kill gold");
        r.relics.push_back(RelicId::Scavenger); expect(scavengerGold(r, 4) == 4, "Scavenger 1 per kill");
    }

    // shop odds respect bands
    {
        Run r = newRun(99);
        bool badEarly = false;
        for (int i = 0; i < 2000; ++i) {
            r.stage = 1 + i % 4;
            rollShop(r);
            for (auto& o : r.shop.pieces) badEarly |= o.type == chess::KING || o.type == chess::QUEEN;
        }
        expect(!badEarly, "no king/queen offers in stages 1-4");
        bool sawKing = false, sawQueen = false;
        r.stage = 12;
        for (int i = 0; i < 500; ++i) {
            rollShop(r);
            for (auto& o : r.shop.pieces) { sawKing |= o.type == chess::KING; sawQueen |= o.type == chess::QUEEN; }
        }
        expect(sawKing && sawQueen, "kings and queens appear at stage 10+");
        r.relics = {RelicId::MerchantsLedger};
        rollShop(r);
        expect(r.shop.pieces.size() == 4, "Ledger offers a 4th piece");
        r.relics.clear();
        for (int i = 0; i < kRelicCount - 2; ++i) r.relics.push_back(static_cast<RelicId>(i));
        rollShop(r);
        bool owned = false;
        for (auto& o : r.shop.relics) owned |= hasRelic(r, o.relic);
        expect(!owned && r.shop.relics.size() == 2, "relic offers exclude owned and shrink when the pool runs out");
    }

    // reroll
    {
        Run r = newRun(3);
        r.gold = 10;
        expect(rerollCost(r) == 1, "first reroll costs 1");
        expect(reroll(r) && r.gold == 9, "reroll pays 1");
        expect(rerollCost(r) == 2 && reroll(r) && r.gold == 7, "second reroll costs 2");
        r.gold = 2;
        expect(rerollCost(r) == 3 && !reroll(r) && r.gold == 2, "reroll fails without gold");
        r.relics = {RelicId::MerchantsLedger};
        rollShop(r);
        r.gold = 5;
        expect(rerollCost(r) == 0 && reroll(r) && r.gold == 5, "Ledger: first reroll free");
        expect(rerollCost(r) == 2, "Ledger: later rerolls still scale");
        rollShop(r);
        expect(r.shop.rerolls == 0, "new shop resets reroll count");
    }

    // buy
    {
        Run r = newRun(5);
        r.shop.pieces = {{chess::ROOK, false}, {chess::PAWN, false}};
        r.shop.items = {{ItemId::IronHelm, false}, {ItemId::HealingPotion, false}};
        r.shop.relics = {{RelicId::Vanguard, false}};
        r.gold = 1;
        expect(!buyPiece(r, 0) && !buyItem(r, 0) && !buyRelic(r, 0), "buying fails without gold");
        r.gold = 100;
        expect(buyPiece(r, 1) && r.gold == 98 && r.pieces.size() == 4 && r.pieces.back().square == -1, "piece goes to bench");
        expect(!buyPiece(r, 1), "sold offer cannot be bought again");
        expect(buyItem(r, 0) && r.stash.size() == 1 && r.gold == 94, "item goes to stash");
        expect(!buyItem(r, 1), "potion is not stashable");
        OwnedPiece* k = findPiece(r, r.pieces[2].id);
        k->dmg = 5;
        expect(!buyPotion(r, 1, 9999), "potion needs a real target");
        expect(buyPotion(r, 1, k->id) && k->dmg == 0 && r.gold == 91, "potion fully heals the target");
        expect(buyRelic(r, 0) && hasRelic(r, RelicId::Vanguard) && r.gold == 83, "relic bought");
        r.shop.relics[0].sold = false;
        expect(!buyRelic(r, 0), "already-owned relic cannot be bought");
        expect(!buyPiece(r, 5) && !buyItem(r, -1), "bad offer index fails");
        // bench full
        r.shop.pieces = {{chess::PAWN, false}};
        while (benchCount(r) < benchSlots(r)) r.pieces.push_back(OwnedPiece{r.nextId++, chess::PAWN, 0, ItemId::None, -1});
        int g = r.gold;
        expect(!buyPiece(r, 0) && r.gold == g && !r.shop.pieces[0].sold, "full bench blocks buying, gold untouched");
    }

    // attach / move / sell
    {
        Run r = newRun(5);
        int a = r.pieces[0].id, b = r.pieces[1].id;
        r.stash = {ItemId::IronHelm, ItemId::Whetstone};
        r.gold = 3;
        expect(attachItem(r, 0, a) && r.gold == 3 && findPiece(r, a)->item == ItemId::IronHelm && r.stash.size() == 1, "attach from stash is free");
        expect(attachItem(r, 0, a) && findPiece(r, a)->item == ItemId::Whetstone && r.stash.size() == 1 && r.stash[0] == ItemId::IronHelm,
               "displaced item returns to stash");
        expect(!attachItem(r, 5, a) && !attachItem(r, 0, 999), "attach validates indices");
        expect(moveItem(r, a, b) && r.gold == 2 && findPiece(r, b)->item == ItemId::Whetstone && findPiece(r, a)->item == ItemId::None,
               "moving between pieces costs 1");
        expect(!moveItem(r, a, b), "moving from an empty piece fails");
        r.gold = 0;
        expect(!moveItem(r, b, a) && findPiece(r, b)->item == ItemId::Whetstone, "move needs 1 gold");
        // removing Iron Helm from a wounded piece leaves it alive
        OwnedPiece* p = findPiece(r, a);
        p->item = ItemId::IronHelm;
        p->dmg = maxHp(r, *p) - 1;
        r.stash = {ItemId::Whetstone};
        attachItem(r, 0, a);
        expect(hp(r, *findPiece(r, a)) >= 1, "losing Iron Helm cannot kill a wounded piece");
        // sell
        Run s = newRun(5);
        s.pieces.push_back(OwnedPiece{s.nextId++, chess::QUEEN, 0, ItemId::ThornMail, -1});
        int qid = s.pieces.back().id, g = s.gold;
        expect(sellPiece(s, qid) && s.gold == g + 5 && s.stash.size() == 1 && s.stash[0] == ItemId::ThornMail && s.pieces.size() == 3, "sell: half price, item to stash");
        expect(!sellPiece(s, qid), "selling twice fails");
        int pid = s.pieces[0].id; g = s.gold;
        sellPiece(s, pid);
        expect(s.gold == g + 1, "pawn sells for 1 (rounded down)");
    }

    // place / toBench
    {
        Run r = newRun(5);  // stage 1: cap 4, three on the board
        r.pieces.push_back(OwnedPiece{r.nextId++, chess::BISHOP, 0, ItemId::None, -1});
        r.pieces.push_back(OwnedPiece{r.nextId++, chess::ROOK, 0, ItemId::None, -1});
        int bishop = r.pieces[3].id, rook = r.pieces[4].id, pawn = r.pieces[0].id;
        expect(!place(r, bishop, 16) && !place(r, bishop, -1) && !place(r, 999, 0), "place validates square and piece");
        expect(place(r, bishop, 0) && boardCount(r) == 4, "bench piece onto an empty square");
        expect(!place(r, rook, 1) && findPiece(r, rook)->square == -1, "deploy cap blocks a fifth piece");
        int sq = findPiece(r, bishop)->square;
        expect(place(r, rook, sq) && findPiece(r, rook)->square == sq && findPiece(r, bishop)->square == -1 && boardCount(r) == 4,
               "swap with a bench piece when at cap");
        int psq = findPiece(r, pawn)->square, rsq = findPiece(r, rook)->square;
        expect(place(r, pawn, rsq) && findPiece(r, pawn)->square == rsq && findPiece(r, rook)->square == psq, "board-board swap");
        expect(toBench(r, pawn) && findPiece(r, pawn)->square == -1 && boardCount(r) == 3, "toBench");
        expect(toBench(r, pawn) == false, "already benched");
        r.relics = {RelicId::Quartermaster};
        r.pieces.clear();
        for (int i = 0; i < 10; ++i) r.pieces.push_back(OwnedPiece{r.nextId++, chess::PAWN, 0, ItemId::None, i < 4 ? i : -1});
        // 6 on bench, 9 slots: fine; fill to 9 then benching fails
        while (benchCount(r) < 9) r.pieces.push_back(OwnedPiece{r.nextId++, chess::PAWN, 0, ItemId::None, -1});
        expect(!toBench(r, r.pieces[0].id), "bench capacity respected");
    }

    // makeWave
    {
        Run r = newRun(11);
        r.stage = 1;
        auto w = makeWave(r);
        expect(waveCost(w) == 5 && !w.empty(), "stage 1 wave spends exactly the budget of 5");
        bool itemsAny = false;
        for (auto& u : w) itemsAny |= u.item != ItemId::None;
        expect(!itemsAny, "non-elite wave has no items");

        bool badSquare = false, dup = false, kingEarly = false, queenEarly = false, overBudget = false, over16 = false, underSpent = false;
        for (int stage = 1; stage <= 60; ++stage) {
            for (int rep = 0; rep < 30; ++rep) {
                r.stage = stage;
                auto wv = makeWave(r);
                std::set<int> seen;
                for (auto& u : wv) {
                    badSquare |= u.square < 48 || u.square > 63;
                    dup |= !seen.insert(u.square).second;
                }
                int budget = 3 + 2 * stage;
                over16 |= wv.size() > 16;
                overBudget |= waveCost(wv) > budget;
                kingEarly |= stage < 5 && countType(wv, chess::KING) > 0;
                queenEarly |= (stage < 8 || stage < 15) && countType(wv, chess::QUEEN) > (stage < 8 ? 0 : 1);
                if (waveCost(wv) < budget) {
                    // allowed only when no pawn is left to upgrade, or no upgrade fits
                    underSpent |= countType(wv, chess::PAWN) > 0 && wv.size() < 16;
                }
            }
        }
        expect(!badSquare && !dup, "wave squares are distinct and within 48..63");
        expect(!over16 && !overBudget, "waves never exceed 16 pieces or the budget");
        expect(!kingEarly, "no kings before stage 5");
        expect(!queenEarly, "no queens before stage 8, at most 1 before stage 15");
        expect(!underSpent, "budget is spent unless the board is full of strong pieces");

        r.stage = 60;
        auto big = makeWave(r);
        expect(big.size() == 16 && waveCost(big) > 3 * 16, "late waves fill 16 squares and upgrade pawns");
        r.stage = 4;
        bool king = false;
        for (int i = 0; i < 200 && !king; ++i) { r.stage = 5; king |= countType(makeWave(r), chess::KING) > 0; }
        expect(king, "kings do appear from stage 5");
        bool queen = false, twoQ = false;
        for (int i = 0; i < 300; ++i) { r.stage = 8; auto q = makeWave(r); queen |= countType(q, chess::QUEEN) > 0; twoQ |= countType(q, chess::QUEEN) > 1; }
        expect(queen && !twoQ, "queens appear at stage 8, never two");
        bool manyQ = false;
        for (int i = 0; i < 100; ++i) { r.stage = 40; manyQ |= countType(makeWave(r), chess::QUEEN) > 1; }
        expect(manyQ, "multiple queens allowed from stage 15");

        // elite
        r.stage = 5;
        auto e = makeWave(r);
        bool allItems = true, potion = false;
        for (auto& u : e) { allItems &= u.item != ItemId::None; potion |= u.item == ItemId::HealingPotion; }
        expect(allItems && !potion, "elite stage: every enemy holds an item, never a potion");
        r.stage = 6;
        potion = false;
        for (auto& u : makeWave(r)) potion |= u.item != ItemId::None;
        expect(!potion, "stage 6 is not elite");
        r.stage = 10;
        for (auto& u : makeWave(r)) allItems &= u.item != ItemId::None;
        expect(allItems, "stage 10 is elite");

        // determinism
        Run a = newRun(1234), b = newRun(1234);
        a.stage = b.stage = 9;
        auto wa = makeWave(a), wb = makeWave(b);
        bool same = wa.size() == wb.size();
        for (size_t i = 0; same && i < wa.size(); ++i) same = wa[i].type == wb[i].type && wa[i].square == wb[i].square && wa[i].item == wb[i].item;
        expect(same && a.rng.state == b.rng.state, "same seed, same wave");
        Run c = newRun(1235); c.stage = 9;
        auto wc = makeWave(c);
        bool differ = wc.size() != wa.size();
        for (size_t i = 0; !differ && i < wa.size(); ++i) differ = wc[i].type != wa[i].type || wc[i].square != wa[i].square;
        expect(differ, "different seed, different wave");
    }

    // death
    {
        Run r = newRun(2);
        int id = r.pieces[0].id;
        r.pieces[0].item = ItemId::PhoenixFeather;
        expect(onPieceDied(r, id) && r.pieces.size() == 2 && r.stash.size() == 1 && r.stash[0] == ItemId::PhoenixFeather && r.stats.piecesLost == 1,
               "death removes the piece, returns its item, counts the loss");
        expect(!onPieceDied(r, id) && r.stats.piecesLost == 1, "unknown piece is ignored");
    }

    // stage cleared, healing
    {
        Run r = newRun(2);
        r.relics = {RelicId::Scavenger};
        r.gold = 10; r.stage = 4;
        int expected = 5 + 2 + 2 + 3;
        onStageCleared(r, 3);
        expect(r.gold == 10 + expected && r.stats.goldEarned == expected, "stage cleared pays reward + Scavenger");
        expect(r.stage == 5 && r.stats.stagesCleared == 1 && r.stats.battlesWon == 1, "stage advances, stats counted");
        expect(r.shop.pieces.size() == 3 && r.shop.rerolls == 0, "new shop after a stage");
    }
    {
        Run r = newRun(2);
        OwnedPiece& p = r.pieces[2];  // knight
        p.item = ItemId::RegenCharm;
        int mx = maxHp(r, p);
        p.dmg = mx - 1;
        onStageCleared(r, 0);
        expect(r.pieces[2].dmg == mx - 1 - mx / 4, "Regen Charm heals 25% of max HP");
        r.pieces[2].dmg = 1;
        onStageCleared(r, 0);
        expect(r.pieces[2].dmg == 0, "Regen Charm never overheals");
        expect(r.pieces[0].dmg == 0, "unwounded pieces stay unwounded");
    }
    {
        Run r = newRun(2);
        r.relics = {RelicId::FieldMedic};
        for (auto& p : r.pieces) p.dmg = 3;
        onStageCleared(r, 0);
        int healed = 0;
        for (auto& p : r.pieces) healed += p.dmg == 0;
        expect(healed == 2, "Field Medic fully heals exactly 2 of 3 wounded pieces");
        onStageCleared(r, 0);
        healed = 0;
        for (auto& p : r.pieces) healed += p.dmg == 0;
        expect(healed == 3, "Field Medic with one wounded left heals it");
        Run q = newRun(2);
        q.relics = {RelicId::FieldMedic};
        onStageCleared(q, 0);
        expect(q.pieces[0].dmg == 0, "Field Medic with nobody wounded is a no-op");
        OwnedPiece h = q.pieces[0];
        h.dmg = 2;
        heal(q, h, 100);
        expect(h.dmg == 0, "heal clamps at full HP");
        heal(q, h, -5);
        expect(h.dmg == 0, "negative heal ignored");
    }

    // serialize
    {
        Run r = newRun(77);
        r.relics = {RelicId::Vanguard, RelicId::GoldenIdol};
        r.stage = 6; r.gold = 31;
        r.pieces[0].item = ItemId::EmberBlade; r.pieces[1].dmg = 2;
        r.stash = {ItemId::SwiftBoots};
        r.stats = {4, 4, 2, 90};
        rollShop(r);
        r.shop.pieces[0].sold = true;
        reroll(r);
        r.rng.state = 0xFFFFFFFFFFFFFFFFULL;
        std::string s = serialize(r);
        Run o;
        expect(deserialize(s, o) && serialize(o) == s, "round-trip is exact");
        {
            Run nr = newRun(5);
            nr.relics = {RelicId::TacticiansManual, RelicId::Momentum};
            nr.pieces[0].item = ItemId::TowerShield;
            nr.stash = {ItemId::LuckyCoin};
            nr.shop.items[0].item = ItemId::TowerShield;
            nr.shop.relics[0].relic = RelicId::TacticiansManual;
            Run back;
            expect(deserialize(serialize(nr), back) && serialize(back) == serialize(nr) && back.pieces[0].item == ItemId::TowerShield &&
                       back.relics[1] == RelicId::Momentum && back.shop.relics[0].relic == RelicId::TacticiansManual,
                   "round-trip keeps the newest items and relics");
            std::string old = serialize(nr);
            old[0] = '1';
            Run keep = newRun(1);
            expect(!deserialize(old, keep) && !deserialize("1" + serialize(nr).substr(1), keep), "a version-1 save is rejected");
            SavePhase ph;
            expect(!deserializeSave("shop\n" + old, ph, keep), "a version-1 save file is rejected");
        }
        expect(o.rng.state == r.rng.state && o.shop.rerolls == r.shop.rerolls && o.pieces.size() == r.pieces.size() && o.stage == 6, "round-trip keeps rng, shop, pieces");
        Run before = newRun(1);
        std::string keep = serialize(before);
        expect(!deserialize("", before) && !deserialize("garbage", before) && !deserialize("2 1 6", before) && serialize(before) == keep,
               "garbage and wrong version rejected, target untouched");
        std::string bad = s;
        bad[0] = '9';
        expect(!deserialize(bad, before), "wrong version rejected");
        expect(!deserialize(s.substr(0, s.size() / 2), before), "truncated save rejected");
        expect(!deserialize(s + " 5", before), "trailing data rejected");
        expect(!deserialize("2 1 0 5 1 0 0 0 0 1 1 9 0 0 0", before), "invalid piece type rejected");
    }

    // modsFor / enemyMods / rulesFor / stagePosition
    {
        Run r = newRun(3);
        r.pieces.clear();
        const auto make = [&](int type, ItemId item) {
            OwnedPiece p;
            p.id = 50;
            p.type = type;
            p.item = item;
            p.square = 5;
            return p;
        };
        battle::Mods m = modsFor(r, make(chess::BISHOP, ItemId::None));
        expect(m.hpPct == 0 && m.atk == 0 && m.spd == 0 && !m.startGuard && !m.phoenix && m.startCharge == 0 && !m.startEmpowered, "no item, no mods");
        expect(modsFor(r, make(chess::BISHOP, ItemId::IronHelm)).hpPct == 25, "Iron Helm: +25% HP");
        expect(modsFor(r, make(chess::BISHOP, ItemId::Whetstone)).atk == 3, "Whetstone: +3 ATK");
        expect(modsFor(r, make(chess::BISHOP, ItemId::SwiftBoots)).spd == 3, "Swift Boots: +3 SPD");
        expect(modsFor(r, make(chess::BISHOP, ItemId::VampiricFang)).lifestealPct == 25, "Vampiric Fang: 25% lifesteal");
        expect(modsFor(r, make(chess::BISHOP, ItemId::ThornMail)).thornsPct == 20, "Thorn Mail: 20% thorns");
        expect(modsFor(r, make(chess::BISHOP, ItemId::EmberBlade)).burnChancePct == 30, "Ember Blade: 30% burn");
        expect(modsFor(r, make(chess::BISHOP, ItemId::GuardianCharm)).startGuard, "Guardian Charm: start guarded");
        expect(modsFor(r, make(chess::BISHOP, ItemId::RoyalSignet)).startCharge == 50, "Royal Signet: 50 charge");
        expect(modsFor(r, make(chess::BISHOP, ItemId::ScholarsTome)).cooldownCut == 1, "Scholar's Tome: cooldown -1");
        expect(modsFor(r, make(chess::BISHOP, ItemId::PhoenixFeather)).phoenix, "Phoenix Feather: phoenix");
        expect(modsFor(r, make(chess::BISHOP, ItemId::HealingPotion)).hpPct == 0 && modsFor(r, make(chess::BISHOP, ItemId::RegenCharm)).startCharge == 0,
               "potion and Regen Charm change nothing in battle");

        r.relics = {RelicId::Vanguard};
        expect(modsFor(r, make(chess::PAWN, ItemId::IronHelm)).hpPct == 75 && modsFor(r, make(chess::KNIGHT, ItemId::None)).hpPct == 0,
               "Vanguard: pawns +50% HP, stacking with Iron Helm");
        r.relics = {RelicId::CavalryBanner};
        m = modsFor(r, make(chess::KNIGHT, ItemId::Whetstone));
        expect(m.atk == 6 && m.spd == 2 && modsFor(r, make(chess::ROOK, ItemId::None)).atk == 0, "Cavalry Banner: knights +3 ATK, +2 SPD");
        r.relics = {RelicId::WarDrum};
        expect(modsFor(r, make(chess::ROOK, ItemId::None)).startEmpowered, "War Drum: start empowered");
        r.relics = {RelicId::Overcharge};
        expect(modsFor(r, make(chess::ROOK, ItemId::None)).startCharge == 30 && modsFor(r, make(chess::ROOK, ItemId::RoyalSignet)).startCharge == 80,
               "Overcharge adds to Royal Signet");
        r.relics = {RelicId::Vanguard};
        const OwnedPiece helm = make(chess::PAWN, ItemId::IronHelm);
        expect(maxHp(r, helm) == battle::maxHp(chess::PAWN, modsFor(r, helm)) && maxHp(r, helm) == 70, "rogue::maxHp agrees with the battle mods");

        // Variety items and relics.
        r.relics.clear();
        expect(modsFor(r, make(chess::BISHOP, ItemId::LuckyCoin)).critPct == 15, "Lucky Coin: +15% crit");
        expect(modsFor(r, make(chess::BISHOP, ItemId::SerratedEdge)).bleedChancePct == 30, "Serrated Edge: 30% bleed");
        expect(modsFor(r, make(chess::BISHOP, ItemId::WarHammer)).stunChancePct == 15, "War Hammer: 15% stun");
        expect(modsFor(r, make(chess::BISHOP, ItemId::ExecutionersAxe)).executePct == 50, "Executioner's Axe: +50% execute");
        expect(modsFor(r, make(chess::BISHOP, ItemId::Quicksilver)).startHaste == 2, "Quicksilver: start haste 2");
        expect(modsFor(r, make(chess::BISHOP, ItemId::TrollBlood)).startRegen == 3, "Troll Blood: start regen 3");
        m = modsFor(r, make(chess::BISHOP, ItemId::BerserkerMask));
        expect(m.atkPct == 50 && m.hpPct == -25, "Berserker Mask: +50% ATK, -25% max HP");
        m = modsFor(r, make(chess::BISHOP, ItemId::TowerShield));
        expect(m.defPct == 40 && m.spd == -3, "Tower Shield: +40% DEF, -3 SPD");
        r.relics = {RelicId::GlassArmy};
        m = modsFor(r, make(chess::BISHOP, ItemId::BerserkerMask));
        expect(m.atkPct == 80 && m.hpPct == -45, "Glass Army stacks with Berserker Mask");
        expect(maxHp(r, make(chess::BISHOP, ItemId::BerserkerMask)) >= 1, "stacked penalties keep max HP positive");
        r.relics = {RelicId::LuckyClover};
        expect(modsFor(r, make(chess::ROOK, ItemId::LuckyCoin)).critPct == 25, "Lucky Clover stacks with Lucky Coin");
        r.relics = {RelicId::SiegeEngineers};
        m = modsFor(r, make(chess::ROOK, ItemId::None));
        expect(m.atk == 4 && m.def == 2 && modsFor(r, make(chess::BISHOP, ItemId::None)).atk == 0 && modsFor(r, make(chess::QUEEN, ItemId::None)).def == 0,
               "Siege Engineers: rooks only");
        r.relics = {RelicId::RoyalGuard};
        expect(modsFor(r, make(chess::QUEEN, ItemId::None)).startGuard && modsFor(r, make(chess::KING, ItemId::None)).hpPct == 25 &&
                   !modsFor(r, make(chess::ROOK, ItemId::None)).startGuard && modsFor(r, make(chess::PAWN, ItemId::None)).hpPct == 0,
               "Royal Guard: queens and kings only");
        r.relics = {RelicId::CathedralBells};
        m = modsFor(r, make(chess::BISHOP, ItemId::TrollBlood));
        expect(m.hpPct == 30 && m.startRegen == 3 && modsFor(r, make(chess::BISHOP, ItemId::None)).startRegen == 2 &&
                   modsFor(r, make(chess::KNIGHT, ItemId::None)).startRegen == 0,
               "Cathedral Bells: bishops +30% HP, regen 2 (max with Troll Blood)");
        r.relics = {RelicId::TacticiansManual};
        expect(modsFor(r, make(chess::KNIGHT, ItemId::ScholarsTome)).cooldownCut == 2 && modsFor(r, make(chess::KNIGHT, ItemId::None)).cooldownCut == 1,
               "Tactician's Manual stacks with Scholar's Tome");
        r.relics = {RelicId::Momentum};
        expect(rulesFor(r).momentum && !rulesFor(r).bloodlust, "rulesFor: Momentum");

        r.relics = {RelicId::Bloodlust, RelicId::FieldPromotion};
        game::RogueRules rules = rulesFor(r);
        expect(rules.bloodlust && rules.fieldPromotion && !rules.lastStand, "rulesFor reads the three rule relics");
        r.relics = {RelicId::LastStand};
        expect(rulesFor(r).lastStand && !rulesFor(r).bloodlust, "rulesFor: Last Stand");

        // Stage position.
        r.relics.clear();
        r.pieces.clear();
        OwnedPiece a = make(chess::KNIGHT, ItemId::Whetstone);
        a.id = 11;
        a.square = 1;
        a.dmg = 4;
        OwnedPiece bench = make(chess::ROOK, ItemId::None);
        bench.id = 12;
        bench.square = -1;
        r.pieces = {a, bench};
        const std::vector<WaveUnit> wave = {{chess::PAWN, 52, ItemId::ThornMail}, {chess::QUEEN, 60, ItemId::None}};
        battle::Units units;
        const chess::Position pos = stagePosition(r, wave, units);
        int pieces = 0;
        for (int8_t p : pos.sq) pieces += p != chess::EMPTY;
        expect(pieces == 3 && pos.sq[1] == chess::KNIGHT && pos.sq[52] == -chess::PAWN && pos.sq[60] == -chess::QUEEN, "stagePosition: squares and colours, bench stays off");
        expect(pos.side == chess::White && pos.castling == 0 && pos.ep == -1 && pos.noCheck, "stagePosition: white to move, no castling, no check rules");
        expect(units[1].id == 11 && units[1].dmg == 4 && units[1].mods.atk == 3 && units[52].id == -1 && units[52].mods.thornsPct == 20 && units[60].mods.thornsPct == 0,
               "stagePosition: units carry id, damage and mods");
    }

    // applyStageResult and duelsWon: a stage played through the real Game, then copied back onto the run.
    {
        const auto owned = [](int id, int type, int square, ItemId item = ItemId::None) {
            OwnedPiece p;
            p.id = id;
            p.type = type;
            p.square = square;
            p.item = item;
            return p;
        };
        const auto fight = [](game::Game& g, const chess::Move& m, uint32_t seed) {
            std::mt19937 rng(seed);
            g.begin(m);
            for (int i = 0; i < 500 && !g.pending()->over(); ++i) g.command(static_cast<battle::Command>(rng() % 5));
            g.finishBattle();
        };
        const auto moveOf = [](const game::Game& g, int from, int to, int promo = chess::EMPTY) {
            for (const chess::Move& m : g.legal())
                if (m.from == from && m.to == to && m.promo == promo) return m;
            return chess::Move{};
        };
        const auto start = [](Run& r, const std::vector<WaveUnit>& wave, game::Game& g, uint32_t seed) {
            battle::Units units;
            const chess::Position pos = stagePosition(r, wave, units);
            g.resetRogue(pos, units, rulesFor(r), seed);
        };

        // A promoted pawn stays promoted, and the stage's moves never change a deploy square.
        {
            Run r = newRun(3);
            r.pieces = {owned(21, chess::PAWN, 12), owned(22, chess::KNIGHT, 1)};
            r.pieces[0].dmg = 2;
            game::Game g;
            start(r, {{chess::ROOK, 63, ItemId::None}}, g, 4);
            // A deploy square on rank 7 is not allowed, so walk the pawn up with the stage's own moves.
            bool walked = true;
            for (const auto [from, to] : {std::pair{12, 20}, {63, 62}, {20, 28}, {62, 61}, {28, 36}, {61, 60}, {36, 44}, {60, 59}, {44, 52}, {59, 58}}) {
                const chess::Move m = moveOf(g, from, to);
                walked = walked && m.from >= 0 && !g.startsBattle(m);
                if (m.from >= 0) g.play(m);
            }
            const chess::Move promo = moveOf(g, 52, 60, chess::QUEEN);
            expect(walked && promo.from >= 0, "setup: pawn reaches rank 7 with a promotion available");
            g.play(promo);
            applyStageResult(r, g);
            const OwnedPiece* pawn = findPiece(r, 21);
            expect(pawn && pawn->type == chess::QUEEN && pawn->dmg == 2, "applyStageResult: promotion kept, damage carried");
            expect(pawn && pawn->square == 12 && findPiece(r, 22)->square == 1, "applyStageResult: deploy squares unchanged");
            expect(r.stats.piecesLost == 0 && r.pieces.size() == 2, "applyStageResult: nothing fell");
        }

        // Damage from a won duel is copied back.
        {
            int checked = 0;
            for (uint32_t seed = 1; seed < 60 && !checked; ++seed) {
                Run r = newRun(3);
                r.pieces = {owned(31, chess::ROOK, 0), owned(32, chess::PAWN, 15)};
                game::Game g;
                start(r, {{chess::PAWN, 48, ItemId::None}, {chess::KNIGHT, 63, ItemId::None}}, g, seed);
                fight(g, moveOf(g, 0, 48), seed);
                if (g.pos().sq[48] != chess::ROOK || g.units()[48].dmg == 0) continue;
                const int dmg = g.units()[48].dmg;
                applyStageResult(r, g);
                expect(findPiece(r, 31) && findPiece(r, 31)->dmg == dmg && findPiece(r, 32)->dmg == 0, "applyStageResult: duel damage copied back");
                expect(duelsWon(g) == 1 && g.kills() == 1, "duelsWon counts a won attack");
                ++checked;
            }
            expect(checked == 1, "setup: found a seed where the rook wins wounded");
        }

        // A fallen piece is removed, its item returns to the stash, and the loss is counted.
        {
            int checked = 0;
            for (uint32_t seed = 1; seed < 60 && !checked; ++seed) {
                Run r = newRun(3);
                r.pieces = {owned(41, chess::PAWN, 8, ItemId::Whetstone), owned(42, chess::ROOK, 4)};
                r.stash.clear();
                game::Game g;
                start(r, {{chess::QUEEN, 17, ItemId::None}}, g, seed);
                fight(g, moveOf(g, 8, 17), seed);
                if (g.pos().sq[17] != -chess::QUEEN) continue;
                expect(g.fallen().size() == 1 && g.fallen()[0] == 41 && duelsWon(g) == 0, "setup: the pawn fell to the queen");
                applyStageResult(r, g);
                expect(findPiece(r, 41) == nullptr && findPiece(r, 42) != nullptr && r.pieces.size() == 1, "applyStageResult: the fallen piece is removed");
                expect(r.stash.size() == 1 && r.stash[0] == ItemId::Whetstone && r.stats.piecesLost == 1, "applyStageResult: item to the stash, loss counted");
                ++checked;
            }
            expect(checked == 1, "setup: found a seed where the pawn loses");
        }
    }

    // Save wrapper and best-run text.
    {
        Run r = newRun(9);
        r.gold = 17;
        for (SavePhase phase : {SavePhase::Shop, SavePhase::Deploy}) {
            Run back;
            SavePhase got = phase == SavePhase::Shop ? SavePhase::Deploy : SavePhase::Shop;
            expect(deserializeSave(serializeSave(r, phase), got, back) && got == phase && serialize(back) == serialize(r), "save round-trips its phase and run");
        }
        Run keep = newRun(1);
        SavePhase ph = SavePhase::Shop;
        const std::string good = serialize(r);
        expect(!deserializeSave("", ph, keep) && !deserializeSave(good, ph, keep) && !deserializeSave("shop", ph, keep) &&
                   !deserializeSave("market\n" + good, ph, keep) && !deserializeSave("shop\ngarbage", ph, keep) &&
                   !deserializeSave("deploy\n" + good.substr(0, good.size() / 2), ph, keep),
               "corrupt saves are refused");
        expect(keep.gold == 6 && ph == SavePhase::Shop, "a refused save leaves the outputs alone");

        BestRun best;
        expect(deserializeBest(serializeBest({5, 8}), best) && best.stages == 5 && best.battles == 8, "best round-trips");
        BestRun untouched{1, 1};
        expect(!deserializeBest("", untouched) && !deserializeBest("3", untouched) && !deserializeBest("3 x", untouched) &&
                   !deserializeBest("-1 2", untouched) && !deserializeBest("1 2 3", untouched) && untouched.stages == 1,
               "corrupt best is refused");
        RunStats s;
        s.stagesCleared = 5;
        s.battlesWon = 9;
        expect(beats(s, {4, 99}) && beats(s, {5, 8}) && !beats(s, {5, 9}) && !beats(s, {6, 0}), "beats: stages first, then battles");
    }

    return failures == 0 ? 0 : 1;
}
