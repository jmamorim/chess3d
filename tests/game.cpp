// Game state: turns are recorded as tokens and replay to exactly the same state.
#include <cstdio>
#include <random>
#include <sstream>
#include <utility>

#include "game/game.hpp"
#include "check.hpp"

using namespace game;

namespace {

bool samePos(const chess::Position& a, const chess::Position& b) {
    return a.sq == b.sq && a.side == b.side && a.castling == b.castling && a.ep == b.ep;
}

bool sameUnits(const battle::Units& a, const battle::Units& b) {
    for (int i = 0; i < 64; ++i) {
        const battle::Unit &x = a[i], &y = b[i];
        if (x.dmg != y.dmg || x.readyAt != y.readyAt || x.buffs != y.buffs || x.readyAt2 != y.readyAt2 || x.curses != y.curses)
            return false;
    }
    return true;
}

bool sameState(const Game& a, const Game& b) {
    return samePos(a.pos(), b.pos()) && sameUnits(a.units(), b.units()) && a.status() == b.status() && a.reps() == b.reps() &&
           a.kingDead() == b.kingDead() && a.ply() == b.ply() && a.resigned() == b.resigned();
}

// One random turn: an ability if one is usable (sometimes), otherwise a random move; captures are fought out.
void takeTurn(Game& g, std::mt19937& rng) {
    if (g.battleGame() && rng() % 4 == 0) {
        std::vector<std::pair<int, int>> usable;
        for (int s = 0; s < 64; ++s)
            for (int w = 0; w < 2; ++w)
                if (g.canUseAbility(s, w)) usable.push_back({s, w});
        if (!usable.empty()) {
            const auto [s, w] = usable[rng() % usable.size()];
            g.useAbility(s, w);
            return;
        }
    }
    const chess::Move m = g.legal()[rng() % g.legal().size()];
    if (!g.startsBattle(m)) {
        g.play(m);
        return;
    }
    g.begin(m);
    for (int i = 0; i < 500 && !g.pending()->over(); ++i) g.command(static_cast<battle::Command>(rng() % battle::kCommandCount));
    g.finishBattle();
}

std::vector<std::string> split(const std::string& s) {
    std::istringstream in(s);
    std::vector<std::string> out;
    for (std::string t; in >> t;) out.push_back(t);
    return out;
}

std::string join(const std::vector<std::string>& t, size_t n) {
    std::string out;
    for (size_t i = 0; i < n; ++i) out += (i ? " " : "") + t[i];
    return out;
}

}  // namespace

int main() {
    // Red if a token (move) is encoded or parsed differently from how play() applies it.
    {
        std::mt19937 rng(7);
        Game g;
        g.reset(false, 1);
        for (int i = 0; i < 30 && !g.over(); ++i) takeTurn(g, rng);
        Game r;
        r.reset(false, 1);
        expect(r.replay(g.encode()) && sameState(g, r) && g.ply() > 10, "plain game replays to the same state");
        expect(g.pos().key() == r.pos().key(), "plain replay has the same position key");
    }

    // Red if any per-turn state (unit fields, carried damage, rook/promotion handling, dice seeding) is not reproduced by replay.
    bool allReplay = true, sawBattle = false, sawAbility = false;
    for (uint32_t seed = 1; seed <= 12; ++seed) {
        std::mt19937 rng(seed);
        Game g;
        g.reset(true, seed * 977);
        std::vector<Game> snaps;
        for (int t = 0; t < 60 && !g.over(); ++t) {
            takeTurn(g, rng);
            snaps.push_back(g);
        }
        const std::string full = g.encode();
        for (const chess::Move& m : g.moves()) sawAbility |= isAbility(m);
        sawBattle |= full.find(':') != std::string::npos;
        Game r;
        r.reset(true, seed * 977);
        allReplay &= r.replay(full) && sameState(g, r) && r.encode() == full;

        // Prefix property: the first k tokens give the state after turn k.
        const std::vector<std::string> toks = split(full);
        for (size_t k : {size_t(1), toks.size() / 3, toks.size() / 2, toks.size() - 1}) {
            if (k == 0 || k > snaps.size()) continue;
            Game p;
            p.reset(true, seed * 977);
            allReplay &= p.replay(join(toks, k)) && sameState(snaps[k - 1], p);
        }
    }
    expect(allReplay, "battle playouts (and their token prefixes) replay to identical state");
    expect(sawBattle && sawAbility, "playouts include battles and abilities");

    // Red if the pending battle's commands are not part of encode(), or replay finishes/drops an unfinished battle.
    {
        bool done = false;
        for (uint32_t seed = 1; seed <= 40 && !done; ++seed) {
            std::mt19937 rng(seed);
            Game g;
            g.reset(true, seed);
            for (int t = 0; t < 80 && !done && !g.over(); ++t) {
                const chess::Move m = g.legal()[rng() % g.legal().size()];
                if (!g.startsBattle(m)) {
                    g.play(m);
                    continue;
                }
                g.begin(m);
                g.command(static_cast<battle::Command>(rng() % battle::kCommandCount));
                g.command(static_cast<battle::Command>(rng() % battle::kCommandCount));
                if (g.pending()->over()) {
                    g.finishBattle();
                    continue;
                }
                Game r;
                r.reset(true, seed);
                const bool ok = r.replay(g.encode());
                const battle::Battle *a = g.pending(), *b = r.pending();
                expect(ok && b && a->fighter(0).hp == b->fighter(0).hp && a->fighter(1).hp == b->fighter(1).hp && a->turn() == b->turn() &&
                           r.pendingMove().from == g.pendingMove().from && r.encode() == g.encode(),
                       "a pending battle replays with the same HP and turn");
                expect(!r.replay(g.encode() + " e2e4"), "a pending battle must be the last token");
                done = true;
            }
        }
        expect(done, "found a battle to leave pending");
    }

    // Red if useAbility ignores `which` (strike replays as the support ability, or vice versa).
    {
        bool done = false;
        for (uint32_t seed = 1; seed <= 200 && !done; ++seed) {
            std::mt19937 rng(seed);
            Game g;
            g.reset(true, seed);
            for (int t = 0; t < 40 && !done && !g.over(); ++t) {
                for (int s = 0; s < 64 && !done; ++s) {
                    if (!g.canUseAbility(s, 0) || !g.canUseAbility(s, 1)) continue;
                    Game support = g, strike = g;
                    support.useAbility(s, 0);
                    strike.useAbility(s, 1);
                    Game r;
                    r.reset(true, seed);
                    const bool ok = r.replay(strike.encode());
                    expect(ok && sameUnits(r.units(), strike.units()) && strike.lastToken().back() == '1', "a strike replays as the strike");
                    expect(r.units()[s].readyAt2 != support.units()[s].readyAt2 && r.units()[s].readyAt == strike.units()[s].readyAt,
                           "strike and support leave different cooldowns");
                    done = true;
                }
                if (!done) takeTurn(g, rng);
            }
        }
        expect(done, "found a square with both abilities usable");
    }

    // Red if replay accepts or silently skips a bad token, or discards the valid prefix.
    {
        Game g;
        g.reset(false, 3);
        expect(!g.replay("e2e4 e7e5 zz99 d2d4") && g.ply() == 2, "an unparseable token stops replay and keeps the prefix");
        expect(!g.replay("e2e4 e2e4") && g.ply() == 1, "an illegal move stops replay");
        expect(!g.replay("e2e4: ") && !g.replay("e2e4:") && g.ply() == 0, "battle tokens are invalid in a plain game");
        expect(!g.replay("e2!0") && g.ply() == 0, "ability tokens are invalid in a plain game");
        Game b;
        b.reset(true, 3);
        expect(!b.replay("e2e4 e7e5 e2!7") && b.ply() == 2, "a bad ability token stops replay");
        expect(!b.replay("e2e4 d7d5 e4d5") && b.ply() == 2, "a capture without ':' is invalid in a battle game");
        expect(!b.replay("e2e4 d7d5 e4d5:9") && b.ply() == 2 && !b.pending(), "a bad command digit leaves no battle pending");
        expect(b.replay("") && b.ply() == 0, "an empty record replays to the start");
    }

    // Red if reinforcements pick the wrong guards (D-0030), or assist digits fail to replay.
    {
        Game g;
        g.reset(true, 5);
        // 1. e4 d5 2. Qf3 a6 3. c4 a5 4. Nc3 a4: the queen (behind e4), the c4 pawn and the c3 knight guard d5.
        expect(g.replay("e2e4 d7d5 d1f3 a7a6 c2c4 a6a5 b1c3 a5a4"), "reinforcement setup replays");
        const int e4 = 28, d5 = 35, f3 = 21, c3 = 18, d8 = 59;
        expect(g.guards(e4, d5, 0) == std::vector<int>{f3, c3}, "the two most valuable guards join, the queen through the attacker's square");
        expect(g.guards(e4, d5, 1) == std::vector<int>{d8}, "the defender's queen guards d5");
        chess::Move m{};
        for (const chess::Move& c : g.legal())
            if (c.from == e4 && c.to == d5) m = c;
        const battle::Battle& b = g.begin(m);
        expect(b.fighter(0).ally[0] == chess::QUEEN && b.fighter(0).ally[1] == chess::KNIGHT && b.fighter(1).ally[0] == chess::QUEEN &&
                   b.fighter(1).ally[1] == 0,
               "the battle gets one assist per guard");
        g.command(battle::Command::Assist1);
        for (int i = 0; i < 500 && !g.pending()->over(); ++i) g.command(g.aiCommand());
        g.finishBattle();
        Game r;
        r.reset(true, 5);
        expect(g.encode().find(":5") != std::string::npos && r.replay(g.encode()) && sameState(g, r), "an assist digit replays to the same state");
        expect(!r.replay("e2e4 d7d5 e4d5:7") && !r.pending(), "a digit past the assists is refused");
    }

    // Red if undo misses a part of the state a turn changes (units, position, token list).
    {
        bool ok = true;
        for (uint32_t seed = 1; seed <= 10; ++seed) {
            std::mt19937 rng(seed);
            Game g;
            g.reset(true, seed);
            for (int t = 0; t < 50 && !g.over(); ++t) {
                Game c = g;
                takeTurn(c, rng);
                c.undo();
                ok &= sameState(c, g) && c.encode() == g.encode();
                takeTurn(g, rng);
            }
        }
        expect(ok, "undo restores position and units to before the last turn");
    }

    // Red if a lost attack changes the defender's square, drops its damage, or leaves the attacker standing.
    {
        bool done = false;
        for (uint32_t seed = 1; seed <= 300 && !done; ++seed) {
            std::mt19937 rng(seed);
            Game g;
            g.reset(true, seed);
            for (int t = 0; t < 60 && !done && !g.over(); ++t) {
                const chess::Move m = g.legal()[rng() % g.legal().size()];
                if (!g.startsBattle(m)) {
                    g.play(m);
                    continue;
                }
                const chess::Position before = g.pos();
                const int cap = capturedSquare(m);
                g.begin(m);
                for (int i = 0; i < 500 && !g.pending()->over(); ++i) g.command(static_cast<battle::Command>(rng() % battle::kCommandCount));
                const bool defenderWon = g.pending()->winner() == 1;
                const int left = g.pending()->fighter(1).hp;
                g.finishBattle();
                if (!defenderWon) continue;
                expect(samePos(g.pos(), repelled(before, m)) && g.pos().sq[cap] == before.sq[cap] && g.pos().sq[m.from] == chess::EMPTY &&
                           g.pos().side != before.side,
                       "a lost attack removes the attacker, the defender keeps its square, the turn passes");
                expect(g.hpAt(cap) == left && g.units()[m.from].dmg == 0, "the defender keeps its damage");
                done = true;
            }
        }
        expect(done, "found a battle the defender wins");
    }

    // Red if battleSeed ignores an input or seedFromCode is not FNV-1a.
    {
        expect(battleSeed(1, 0) != battleSeed(1, 1) && battleSeed(1, 5) != battleSeed(2, 5) && battleSeed(9, 3) == battleSeed(9, 3),
               "battleSeed differs per ply and base, and is deterministic");
        expect(seedFromCode("ABCD") == seedFromCode("ABCD") && seedFromCode("ABCD") != seedFromCode("ABCE"), "seedFromCode is deterministic");
        expect(seedFromCode("") == 2166136261u && seedFromCode("a") == 0xE40C292Cu, "seedFromCode is FNV-1a");
    }

    // Red if aiChoice draws from the dice stream: asking the AI would then change the battle.
    {
        bool same = true;
        int fought = 0;
        for (uint32_t seed = 1; seed <= 20; ++seed) {
            std::mt19937 rng(seed);
            Game a;
            a.reset(true, seed);
            bool seen = false;
            for (int t = 0; t < 60 && !seen && !a.over(); ++t) {
                const chess::Move m = a.legal()[rng() % a.legal().size()];
                if (!a.startsBattle(m)) {
                    a.play(m);
                    continue;
                }
                Game b = a;
                a.begin(m);
                b.begin(m);
                std::vector<battle::Command> cmds;
                for (int i = 0; i < 300; ++i) cmds.push_back(static_cast<battle::Command>(rng() % battle::kCommandCount));
                for (size_t i = 0; i < cmds.size() && !a.pending()->over(); ++i) {
                    b.aiCommand();
                    a.command(cmds[i]);
                    b.command(cmds[i]);
                }
                same &= a.pending()->fighter(0).hp == b.pending()->fighter(0).hp && a.pending()->fighter(1).hp == b.pending()->fighter(1).hp &&
                        a.encode() == b.encode();
                seen = true;
                ++fought;
            }
        }
        expect(fought >= 10 && same, "aiCommand() does not change a battle's outcome");
    }

    // Red if a draw claim is not part of the record, or a claim/turn is accepted when it shouldn't be.
    {
        const std::string shuffle = "g1f3 g8f6 f3g1 f6g8 g1f3 g8f6 f3g1 f6g8";
        Game g;
        g.reset(false, 3);
        expect(!g.replay("g1f3 g8f6 f3g1 f6g8 =") && g.status() != Status::Repetition, "no claim before the third occurrence");
        expect(g.replay(shuffle + " =") && g.over() && g.encode() == shuffle + " =", "a claim replays and is encoded");
        expect(!g.replay(shuffle + " = e2e4") && g.over(), "nothing is played after the game ends");
        g.undo();
        expect(!g.over() && g.encode() == shuffle.substr(0, shuffle.size() - 5), "undo takes back the claim with the last move");
    }

    // Red if a resignation is not part of the record, is refused off turn, or leaves the game going.
    {
        Game g;
        g.reset(false, 3);
        expect(g.replay("e2e4 Rw") && g.over() && g.winner() == chess::Black && g.encode() == "e2e4 Rw" && g.actions() == 2,
               "a resignation off turn replays, ends the game and is encoded");
        expect(!g.replay("e2e4 Rb e7e5") && g.over(), "nothing is played after a resignation");
        expect(!g.replay("e2e4 Rw", 1, chess::Black), "a peer can't resign for the other side");
        expect(g.replay("e2e4 Rb", 1, chess::Black) && g.winner() == chess::White, "a peer resigns for its own side");
        g.undo();
        expect(g.over() && g.ply() == 1, "a resignation can't be undone");
        Game b;
        b.reset(true, 3);
        expect(b.replay("e2e4 d7d5 e4d5:0") && b.resign(chess::Black) && !b.pending() && b.encode() == "e2e4 d7d5 Rb" && b.ply() == 2,
               "resigning drops a pending battle from the record");
        Game r;
        r.resetRogue(chess::Position::start(), 3);
        expect(!r.resign(chess::White) && !r.over(), "a roguelike stage can't be resigned");
    }

    // Red if a peer's record could add turns or battle commands for the other side.
    {
        Game g;
        g.reset(false, 3);
        expect(!g.replay("e2e4 e7e5 d2d4", 2, chess::Black) && g.ply() == 2, "a new turn by the wrong side is refused");
        expect(g.replay("e2e4 e7e5 d2d4", 2, chess::White) && g.ply() == 3, "a new turn by the right side is taken");
        Game b;
        b.reset(true, 3);
        expect(b.replay("e2e4 d7d5 e4d5:") && b.actions() == 3, "a battle start counts as one action");
        expect(!b.replay("e2e4 d7d5 e4d5:0", 3, chess::Black) && b.pending() && b.pendingCommands() == 0,
               "a command for the other side's fighter is refused");
        expect(b.replay("e2e4 d7d5 e4d5:0", 3, chess::White) && b.pendingCommands() == 1 && b.actions() == 4,
               "a command for the sender's own fighter is taken");
    }

    // Roguelike stages. Red if rogue mode keeps any king, check, repetition or stalemate rule.
    {
        using chess::Position;
        const auto put = [](Position& p, int s, int piece) { p.sq[s] = static_cast<int8_t>(piece); };
        const auto fight = [](Game& g, const chess::Move& m, uint32_t seed) {
            std::mt19937 rng(seed);
            g.begin(m);
            for (int i = 0; i < 500 && !g.pending()->over(); ++i) g.command(static_cast<battle::Command>(rng() % battle::kCommandCount));
            g.finishBattle();
        };
        const auto moveOf = [](const Game& g, int from, int to) {
            for (const chess::Move& m : g.legal())
                if (m.from == from && m.to == to) return m;
            return chess::Move{};
        };

        Position blank;
        blank.castling = 0b1111;  // resetRogue must drop this
        expect(!Position::start().noCheck && !Position::fromFen("8/8/8/8/8/8/8/K6k w - - 0 1").noCheck, "noCheck defaults to off");

        // No kings at all: the game is on, not over.
        Position kingless = blank;
        put(kingless, 0, chess::ROOK);
        put(kingless, 63, -chess::ROOK);
        Game g;
        g.resetRogue(kingless, 5);
        expect(g.rogue() && !g.over() && g.winner() == -1 && g.status() == Status::Playing && !g.legal().empty(), "kingless start is playable");
        g.reset(true, 5);
        expect(!g.rogue() && g.pos().sq == Position::start().sq, "reset leaves rogue mode");

        // A king attacked by a rook is not in check, and castling-looking placement gives no castling move.
        Position castly = blank;
        put(castly, 4, chess::KING);
        put(castly, 0, chess::ROOK);
        put(castly, 7, chess::ROOK);
        put(castly, 60, -chess::KING);
        put(castly, 56, -chess::ROOK);
        g.resetRogue(castly, 5);
        bool castle = false;
        for (const chess::Move& m : g.legal()) castle |= m.flags & chess::CASTLE;
        expect(!castle && g.pos().castling == 0 && g.pos().ep == -1 && g.pos().noCheck, "no castling in a stage");
        Position pinnedLike = castly;
        pinnedLike.noCheck = true;
        expect(!pinnedLike.inCheck(chess::Black) && !pinnedLike.inCheck(chess::White), "noCheck: no check");
        pinnedLike.castling = 0b1111;
        bool anyCastle = false;
        for (const chess::Move& m : pinnedLike.legalMoves()) anyCastle |= m.flags & chess::CASTLE;
        expect(!anyCastle, "noCheck legalMoves has no castling even with rights");

        // Several kings per side: capturing one ends nothing.
        Position kings = blank;
        put(kings, 4, chess::KING);
        put(kings, 0, chess::ROOK);
        put(kings, 56, -chess::KING);
        put(kings, 63, -chess::KING);
        bool won = false;
        for (uint32_t seed = 1; seed < 60 && !won; ++seed) {
            g.resetRogue(kings, seed);
            const chess::Move m = moveOf(g, 0, 56);
            expect(m.from >= 0 && g.startsBattle(m), "rook can attack a king");
            fight(g, m, seed);
            won = g.pos().sq[56] == chess::ROOK;
        }
        expect(won && !g.over() && g.winner() == -1 && g.pos().sq[63] == -chess::KING, "capturing one of two kings does not end the game");

        // Capturing the last enemy piece ends it, and the right side wins whoever won the battle.
        Position lastOne = blank;
        put(lastOne, 0, chess::ROOK);
        put(lastOne, 48, -chess::PAWN);
        for (uint32_t seed = 1; seed < 20; ++seed) {
            g.resetRogue(lastOne, seed);
            fight(g, moveOf(g, 0, 48), seed);
            const bool attackerWon = g.pos().sq[48] == chess::ROOK;
            expect(g.over() && g.winner() == (attackerWon ? chess::White : chess::Black), "no pieces left ends the game for the other side");
        }

        // A side with no legal move passes; ply advances and the pass is undone with the move before it.
        Position blocked = blank;
        put(blocked, 8, chess::PAWN);
        put(blocked, 16, -chess::PAWN);
        put(blocked, 63, -chess::KNIGHT);
        g.resetRogue(blocked, 5);
        expect(g.ply() == 1 && g.passed() && g.pos().side == chess::Black && !g.over() && g.lastToken() == "--", "white passes at once");
        g.play(moveOf(g, 63, 46));
        expect(g.ply() == 3 && g.passed() && g.pos().side == chess::Black, "white passes again after black moves");
        const std::string record = g.encode();
        Game r;
        r.resetRogue(blocked, 5);
        expect(r.replay(record) && sameState(g, r) && r.encode() == record, "a record with passes replays");
        expect(!r.replay("-- --") && !r.replay("h8g6"), "a pass token with no pass pending, or a record that skips one, is refused");
        g.undo();
        expect(g.ply() == 1 && g.passed() && g.pos().side == chess::Black, "undo takes back the move and the pass after it");

        // Neither side can move: the side with more pieces wins, a tie goes to white.
        Position stuck = blank;
        put(stuck, 8, chess::PAWN);
        put(stuck, 16, -chess::PAWN);
        g.resetRogue(stuck, 5);
        expect(g.over() && g.winner() == chess::White && g.ply() == 0, "deadlock tie goes to white, without passing");
        put(stuck, 24, -chess::PAWN);
        g.resetRogue(stuck, 5);
        expect(g.over() && g.winner() == chess::Black, "deadlock goes to the side with more pieces");

        // Repetition is no rule here.
        Position shuffle = blank;
        put(shuffle, 0, chess::KNIGHT);
        put(shuffle, 63, -chess::KNIGHT);
        g.resetRogue(shuffle, 5);
        for (int i = 0; i < 6; ++i)
            for (const auto [from, to] : {std::pair{0, 17}, {63, 46}, {17, 0}, {46, 63}}) g.play(moveOf(g, from, to));
        expect(g.reps() == 1 && g.status() == Status::Playing && !g.over(), "no repetition ending in a stage");
    }

    // Roguelike unit mods, relic rules and tallies.
    {
        using chess::Position;
        const auto put = [](Position& p, int s, int piece) { p.sq[s] = static_cast<int8_t>(piece); };
        const auto fight = [](Game& g, const chess::Move& m, uint32_t seed) {
            std::mt19937 rng(seed);
            g.begin(m);
            for (int i = 0; i < 500 && !g.pending()->over(); ++i) g.command(static_cast<battle::Command>(rng() % battle::kCommandCount));
            g.finishBattle();
        };
        const auto moveOf = [](const Game& g, int from, int to) {
            for (const chess::Move& m : g.legal())
                if (m.from == from && m.to == to) return m;
            return chess::Move{};
        };
        Position blank;
        blank.sq.fill(chess::EMPTY);

        // maxHpAt and units travelling with their piece.
        {
            Position p = blank;
            put(p, 1, chess::KNIGHT);
            put(p, 63, -chess::ROOK);
            battle::Units u{};
            u[1].id = 9;
            u[1].dmg = 5;
            u[1].mods.hpPct = 50;
            u[1].mods.atk = 3;
            Game g;
            g.resetRogue(p, u, RogueRules{}, 5);
            expect(g.maxHpAt(1) == 90 && g.hpAt(1) == 85 && g.maxHpAt(63) == 80, "maxHpAt includes the unit's hpPct");
            g.play(moveOf(g, 1, 18));
            expect(g.units()[18].id == 9 && g.units()[18].mods.hpPct == 50 && g.units()[18].dmg == 5 && g.units()[1].id == -1,
                   "id, mods and damage travel with the piece");
            const std::string record = g.encode();
            Game r;
            r.resetRogue(p, u, RogueRules{}, 5);
            expect(r.replay(record) && r.units()[18].id == 9, "replay rebuilds from the stored start units");
        }

        // cooldownCut shortens the wait after an ability, never below one own turn.
        {
            Position p = blank;
            put(p, 8, chess::PAWN);
            put(p, 63, -chess::ROOK);
            battle::Units u{};
            u[8].mods.cooldownCut = 2;
            Game cut, plain;
            cut.resetRogue(p, u, RogueRules{}, 5);
            plain.resetRogue(p, 5);
            cut.useAbility(8);
            plain.useAbility(8);
            expect(battle::abilityWait(cut.units()[8], cut.ply()) == 2 && battle::abilityWait(plain.units()[8], plain.ply()) == 4,
                   "cooldownCut shortens the ability wait");
            expect(battle::abilityReadyAt(0, 0, 99) == 4, "the cooldown never drops below 1 own turn");
        }

        // fallen ids and kills, and undo.
        {
            Position p = blank;
            put(p, 8, chess::PAWN);
            put(p, 17, -chess::QUEEN);
            battle::Units u{};
            u[8].id = 7;
            u[8].dmg = 39;
            Game g;
            g.resetRogue(p, u, RogueRules{}, 5);
            fight(g, moveOf(g, 8, 17), 1);
            expect(g.fallen() == std::vector<int>{7} && g.kills() == 0 && g.pos().sq[17] == -chess::QUEEN, "a lost battle records the fallen id");
            g.undo();
            expect(g.fallen().empty() && g.kills() == 0, "undo takes the fallen id back");

            Position q = blank;
            put(q, 0, chess::QUEEN);
            put(q, 8, -chess::PAWN);
            battle::Units v{};
            v[0].id = 2;
            v[8].dmg = 39;
            g.resetRogue(q, v, RogueRules{}, 5);
            fight(g, moveOf(g, 0, 8), 1);
            expect(g.fallen().empty() && g.kills() == 1 && g.pos().sq[8] == chess::QUEEN, "a won battle counts a kill");
            g.undo();
            expect(g.kills() == 0, "undo takes the kill back");

            Position c = blank;
            put(c, 0, chess::ROOK);
            put(c, 8, -chess::PAWN);
            put(c, 40, -chess::ROOK);
            battle::Units w{};
            g.resetRogue(c, w, RogueRules{}, 5);
            expect(g.kills() == 0, "a fresh stage starts with no tallies");
        }

        // Bloodlust heals the white winner by 30% of its max HP.
        {
            Position p = blank;
            put(p, 0, chess::QUEEN);
            put(p, 8, -chess::PAWN);
            battle::Units u{};
            u[0].dmg = 60;
            u[8].dmg = 39;
            Game off, on;
            RogueRules rules;
            rules.bloodlust = true;
            off.resetRogue(p, u, RogueRules{}, 5);
            on.resetRogue(p, u, rules, 5);
            fight(off, moveOf(off, 0, 8), 3);
            fight(on, moveOf(on, 0, 8), 3);
            const int d0 = off.units()[8].dmg, d1 = on.units()[8].dmg;
            expect(off.pos().sq[8] == chess::QUEEN && on.pos().sq[8] == chess::QUEEN && d0 > 0 && d1 == std::max(0, d0 - 28),
                   "bloodlust heals 30% of max HP after a white win");
        }

        // Momentum: the white winner is empowered for its next battle; undo takes it back; off without the relic.
        {
            Position p = blank;
            put(p, 0, chess::QUEEN);
            put(p, 8, -chess::PAWN);
            Game off, on;
            RogueRules rules;
            rules.momentum = true;
            off.resetRogue(p, battle::Units{}, RogueRules{}, 5);
            on.resetRogue(p, battle::Units{}, rules, 5);
            fight(off, moveOf(off, 0, 8), 3);
            fight(on, moveOf(on, 0, 8), 3);
            expect(on.pos().sq[8] == chess::QUEEN && (on.units()[8].buffs & battle::kEmpower), "momentum empowers the white winner on its new square");
            expect(!(off.units()[8].buffs & battle::kEmpower), "no empower without momentum");
            on.undo();
            expect(on.pos().sq[0] == chess::QUEEN && !(on.units()[0].buffs & battle::kEmpower) && !(on.units()[8].buffs & battle::kEmpower),
                   "undo drops the momentum buff");
        }

        // Last Stand: a lone white piece gets +50% ATK/DEF, whether it attacks or defends; two pieces do not.
        {
            RogueRules rules;
            rules.lastStand = true;
            Position p = blank;
            put(p, 0, chess::ROOK);
            put(p, 8, -chess::PAWN);
            Game g;
            g.resetRogue(p, battle::Units{}, rules, 5);
            const battle::Battle& b = g.begin(moveOf(g, 0, 8));
            expect(b.fighter(0).mods.atkPct == 50 && b.fighter(0).mods.defPct == 50 && b.fighter(1).mods.atkPct == 0, "last stand buffs a lone attacker");
            Position d = blank;
            put(d, 0, chess::ROOK);
            put(d, 8, -chess::ROOK);
            d.side = chess::Black;
            g.resetRogue(d, battle::Units{}, rules, 5);
            const battle::Battle& b2 = g.begin(moveOf(g, 8, 0));
            expect(b2.fighter(1).mods.atkPct == 50 && b2.fighter(0).mods.atkPct == 0, "last stand buffs a lone defender, not the black attacker");
            Position two = p;
            put(two, 1, chess::PAWN);
            g.resetRogue(two, battle::Units{}, rules, 5);
            expect(g.begin(moveOf(g, 0, 8)).fighter(0).mods.atkPct == 0, "no last stand with two white pieces");
            g.resetRogue(p, battle::Units{}, RogueRules{}, 5);
            expect(g.begin(moveOf(g, 0, 8)).fighter(0).mods.atkPct == 0, "no last stand without the relic");
        }

        // Field Promotion: a white pawn promotes on rank 7 and, in a stage, stays the same owned piece.
        {
            Position p = blank;
            put(p, 40, chess::PAWN);
            put(p, 63, -chess::ROOK);
            battle::Units u{};
            u[40].id = 4;
            u[40].mods.thornsPct = 20;
            u[40].dmg = 3;
            RogueRules rules;
            rules.fieldPromotion = true;
            Game g;
            g.resetRogue(p, u, rules, 5);
            chess::Move up;
            for (const chess::Move& m : g.legal())
                if (m.from == 40 && m.to == 48 && m.promo == chess::QUEEN) up = m;
            expect(up.from == 40, "field promotion offers promotions on rank 7");
            g.play(up);
            expect(g.pos().sq[48] == chess::QUEEN && g.units()[48].id == 4 && g.units()[48].mods.thornsPct == 20 && g.units()[48].dmg == 3,
                   "a promoted pawn keeps id, mods and damage in a stage");
            g.resetRogue(p, u, RogueRules{}, 5);
            expect(moveOf(g, 40, 48).promo == chess::EMPTY, "no early promotion without the relic");
        }
    }

    return failures == 0 ? 0 : 1;
}
