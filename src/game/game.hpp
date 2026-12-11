#pragma once
// Raylib-free game state for chess and battle mode: every turn is recorded as a token, so a game
// can be sent over the network and replayed to exactly the same state (see Game::encode/replay).
#include <cstdint>
#include <functional>
#include <optional>
#include <utility>
#include <string>
#include <vector>

#include "battle/battle.hpp"
#include "chess/chess.hpp"

namespace game {

// An ability turn is kept in moves() as from == to with this flag.
constexpr uint8_t kAbilityFlag = 0x80;
inline bool isAbility(const chess::Move& m) { return m.flags & kAbilityFlag; }
// A forced pass (roguelike stages only) is kept in moves() as from == to == 0 with this flag.
constexpr uint8_t kPassFlag = 0x40;
inline bool isPass(const chess::Move& m) { return m.flags & kPassFlag; }

// Square of the piece a move captures (differs from `to` for en passant).
int capturedSquare(const chess::Move& m);
// The position after a capture whose attacker lost its battle: the attacker is gone, the
// defender keeps its square, and the turn passes.
chess::Position repelled(const chess::Position& p, const chess::Move& m);

using Status = chess::Status;

uint32_t seedFromCode(const std::string& code);  // FNV-1a of the room code
uint32_t battleSeed(uint32_t base, int ply);

// Roguelike relics that change the stage's rules. They apply to White (the player) only.
struct RogueRules {
    bool bloodlust = false;      // a white battle winner heals 30% of its max HP
    bool momentum = false;       // a white battle winner is empowered for its next battle
    bool lastStand = false;      // a lone white piece fights with +50% ATK and DEF
    bool fieldPromotion = false; // white pawns promote on rank 7
};

class Game {
public:
    void reset(bool battleGame, uint32_t seedBase);
    // A battle game from an arbitrary position with no check rules or castling; it ends when a side
    // has no pieces (or neither can move), and a side with no legal move passes.
    void resetRogue(const chess::Position& start, uint32_t seedBase);
    // The same with starting units (ids, mods, damage) and relic rules; replay() and rematches rebuild from these.
    void resetRogue(const chess::Position& start, const battle::Units& units, const RogueRules& rules, uint32_t seedBase);

    const chess::Position& pos() const { return pos_; }
    const std::vector<chess::Move>& legal() const { return legal_; }
    Status status() const { return status_; }
    int reps() const { return reps_; }
    bool kingDead() const { return kingDead_; }
    bool battleGame() const { return battleGame_; }
    bool rogue() const { return rogue_; }
    bool passed() const { return !moves_.empty() && isPass(moves_.back()); }  // the last ply was a forced pass
    uint32_t seedBase() const { return seedBase_; }
    const battle::Units& units() const { return units_; }
    int hpAt(int s) const;
    int maxHpAt(int s) const;  // the piece's max HP including its unit mods
    // Rogue ids (>= 0) of white units removed by capture or a lost battle, in order.
    const std::vector<int>& fallen() const { return fallen_; }
    int kills() const { return kills_; }  // black pieces white removed
    const std::vector<chess::Move>& moves() const { return moves_; }
    const std::vector<chess::Position>& history() const { return history_; }  // before each move
    int ply() const { return static_cast<int>(moves_.size()); }
    bool over() const;
    int winner() const;  // -1 none, else the winning chess::Side value
    // Threefold-repetition draw; recorded as a final "=" token. False when no claim is possible.
    bool claimRepetition();
    // `side` gives up; recorded as a final "Rw"/"Rb" token. Drops a pending battle. False once over, and in a stage.
    bool resign(int side);
    int resigned() const { return resigned_; }  // -1 none, else the side that resigned
    chess::Move find(const std::string& uci) const;  // from = -1 when not in legal()

    bool startsBattle(const chess::Move& m) const { return battleGame_ && (m.flags & chess::CAPTURE); }
    void play(const chess::Move& m);  // a non-battle move
    bool canUseAbility(int s, int which = 0) const;
    std::vector<battle::AbilityEffect> useAbility(int s, int which = 0);

    const battle::Battle* pending() const { return pending_ ? &*pending_ : nullptr; }
    int pendingCommands() const { return static_cast<int>(pendingCmds_.size()); }  // 0 when none is pending
    const chess::Move& pendingMove() const { return pendingMove_; }
    const battle::Battle& begin(const chess::Move& m);
    // Squares of the pieces that reinforce fighter (0 attacker, 1 defender) when the piece on `from`
    // captures the one on `cap`: at most kAssistSlots, most valuable first.
    std::vector<int> guards(int from, int cap, int fighter) const;
    std::vector<battle::Event> command(battle::Command c);  // no-op unless a battle is pending and not over
    battle::Command aiCommand();  // draws only from the battle's separate AI stream
    void finishBattle();
    void undo();  // one finished turn; no-op while a battle is pending

    std::string encode() const;  // space-separated tokens, incl. a pending battle
    // False at the first bad token; the valid prefix stays applied. With side >= 0, every action
    // from index `from` on (see actions()) must be made by that side, so a peer's record can't
    // move or fight for us.
    bool replay(const std::string& tokens, int from = 0, int side = -1);
    int actions() const;  // turns plus battle commands in the record
    std::string lastToken() const;

private:
    void refresh();
    void record(const chess::Move& m, const std::string& token);
    void advance(const chess::Move& m);
    void carryDamage(const chess::Move& m);
    void tallyRemoved(int s);
    bool owns(int s) const;
    int piecesOf(int side) const;
    bool applyToken(const std::string& t, const std::function<bool(int who)>& allowed);
    int actor() const;  // side making the next action: the fighter on turn, else the side to move

    chess::Position pos_ = chess::Position::start();
    std::vector<chess::Move> legal_;
    Status status_ = Status::Playing;
    int reps_ = 1;
    bool kingDead_ = false, battleGame_ = false;
    bool rogue_ = false, deadlock_ = false, passPending_ = false;
    chess::Position rogueStart_;  // so replay() can rebuild the same stage
    battle::Units rogueUnits_{};
    RogueRules rules_;
    std::vector<int> fallen_;
    int kills_ = 0;
    std::vector<std::pair<size_t, int>> tallyHistory_;  // fallen_.size() and kills_ before each move
    uint32_t seedBase_ = 0;
    battle::Units units_{};
    std::vector<chess::Move> moves_;
    std::vector<chess::Position> history_;
    std::vector<battle::Units> unitHistory_;
    std::vector<std::string> tokens_;  // parallel to moves_
    std::optional<battle::Battle> pending_;
    chess::Move pendingMove_;
    std::string pendingCmds_;
    bool claimed_ = false;
    int resigned_ = -1;
};

}  // namespace game
