#include "game/game.hpp"

#include <algorithm>
#include <sstream>

namespace game {

using namespace chess;

int capturedSquare(const Move& m) { return m.flags & EN_PASSANT ? rankOf(m.from) * 8 + fileOf(m.to) : m.to; }

Position repelled(const Position& p, const Move& m) {
    Position r = p;
    r.sq[m.from] = EMPTY;
    switch (m.from) {  // a rook that dies on its home square takes its castling right with it
        case 7: r.castling &= ~1; break;
        case 0: r.castling &= ~2; break;
        case 63: r.castling &= ~4; break;
        case 56: r.castling &= ~8; break;
    }
    r.side = p.side == White ? Black : White;
    r.ep = -1;
    return r;
}

uint32_t seedFromCode(const std::string& code) {
    uint32_t h = 2166136261u;
    for (unsigned char c : code) h = (h ^ c) * 16777619u;
    return h;
}

uint32_t battleSeed(uint32_t base, int ply) {
    uint32_t z = (base ^ static_cast<uint32_t>(ply) * 0x9E3779B9u) + 0x9E3779B9u;
    z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
    z = (z ^ (z >> 13)) * 0xC2B2AE35u;
    return z ^ (z >> 16);
}

void Game::reset(bool battleGame, uint32_t seedBase) {
    battleGame_ = battleGame;
    seedBase_ = seedBase;
    pos_ = Position::start();
    history_.clear();
    moves_.clear();
    tokens_.clear();
    unitHistory_.clear();
    tallyHistory_.clear();
    fallen_.clear();
    kills_ = 0;
    rules_ = {};
    units_.fill({});
    pending_.reset();
    pendingCmds_.clear();
    claimed_ = false;
    resigned_ = -1;
    rogue_ = deadlock_ = passPending_ = false;
    refresh();
}

void Game::resetRogue(const Position& start, uint32_t seedBase) { resetRogue(start, battle::Units{}, RogueRules{}, seedBase); }

void Game::resetRogue(const Position& start, const battle::Units& units, const RogueRules& rules, uint32_t seedBase) {
    const Position given = start;  // the arguments may be our own stored copies
    const battle::Units givenUnits = units;
    const RogueRules givenRules = rules;
    reset(true, seedBase);
    pos_ = given;
    pos_.castling = 0;
    pos_.ep = -1;
    pos_.noCheck = true;
    pos_.earlyPromoWhite = givenRules.fieldPromotion;
    rogueStart_ = pos_;
    rogueUnits_ = units_ = givenUnits;
    rules_ = givenRules;
    rogue_ = true;
    refresh();
}

int Game::piecesOf(int side) const {
    int n = 0;
    for (int8_t p : pos_.sq) n += p != EMPTY && sideOf(p) == side;
    return n;
}

void Game::refresh() {
    if (rogue_) {
        deadlock_ = false;
        legal_ = pos_.pseudoLegalMoves();
        status_ = Status::Playing;
        kingDead_ = false;
        reps_ = 1;
        if (piecesOf(White) == 0 || piecesOf(Black) == 0) {
            legal_.clear();
            return;
        }
        if (!legal_.empty()) return;
        Position other = pos_;
        other.side = pos_.side == White ? Black : White;
        other.ep = -1;
        if (other.pseudoLegalMoves().empty()) {  // checked before passing, so a pass can't loop
            deadlock_ = true;
            return;
        }
        Move marker;
        marker.from = marker.to = 0;
        marker.flags = kPassFlag;
        record(marker, "--");
        passPending_ = true;
        pos_ = other;
        refresh();
        return;
    }
    legal_ = battleGame_ ? pos_.pseudoLegalMoves() : pos_.legalMoves();
    const bool check = pos_.inCheck(pos_.side);
    // In a battle game an attacked king can still fight, so no position is checkmate.
    status_ = legal_.empty() ? (check && !battleGame_ ? Status::Checkmate : Status::Stalemate)
                             : (check ? Status::Check : Status::Playing);
    kingDead_ = pos_.kingSquare(White) < 0 || pos_.kingSquare(Black) < 0;
    const PositionKey key = pos_.key();
    reps_ = 1;
    // Using an ability changes the pieces' state, so (like a capture would) it resets the count.
    for (size_t i = history_.size(); i-- > 0 && !isAbility(moves_[i]);) reps_ += history_[i].key() == key;
    // FIDE 9.6.1: the fifth occurrence ends the game without a claim.
    if (!over() && reps_ >= 5) status_ = Status::Repetition;
}

bool Game::over() const {
    if (rogue_) return deadlock_ || piecesOf(White) == 0 || piecesOf(Black) == 0;
    return resigned_ >= 0 || kingDead_ || status_ == Status::Checkmate || status_ == Status::Stalemate || status_ == Status::Repetition;
}

int Game::winner() const {
    if (rogue_) {
        if (!over()) return -1;
        const int w = piecesOf(White), b = piecesOf(Black);
        return b > w ? Black : White;  // ties (a deadlock) go to the player
    }
    if (resigned_ >= 0) return resigned_ == White ? Black : White;
    if (kingDead_) return pos_.kingSquare(White) < 0 ? Black : White;
    if (status_ == Status::Checkmate) return pos_.side == White ? Black : White;
    return -1;
}

int Game::maxHpAt(int s) const { return battle::maxHp(typeOf(pos_.sq[s]), units_[s].mods); }
int Game::hpAt(int s) const { return maxHpAt(s) - units_[s].dmg; }

Move Game::find(const std::string& uci) const {
    for (const Move& m : legal_)
        if (toUci(m) == uci) return m;
    return Move{};
}

void Game::record(const Move& m, const std::string& token) {
    passPending_ = false;
    history_.push_back(pos_);
    unitHistory_.push_back(units_);
    tallyHistory_.push_back({fallen_.size(), kills_});
    moves_.push_back(m);
    tokens_.push_back(token);
}

void Game::advance(const Move& m) {
    carryDamage(m);
    pos_ = pos_.apply(m);
    refresh();
}

// A piece on s (still on the board) is leaving it for good.
void Game::tallyRemoved(int s) {
    if (sideOf(pos_.sq[s]) == Black) ++kills_;
    else if (units_[s].id >= 0) fallen_.push_back(units_[s].id);
}

// Battle state travels with the piece; a captured piece's is dropped, a promoted pawn starts fresh
// (except in a roguelike stage, where it is the same owned piece).
void Game::carryDamage(const Move& m) {
    if (m.flags & CAPTURE) tallyRemoved(capturedSquare(m));
    units_[capturedSquare(m)] = {};
    units_[m.to] = m.promo != EMPTY && !rogue_ ? battle::Unit{} : units_[m.from];
    if (m.to != m.from) units_[m.from] = {};
    if (m.flags & CASTLE) {
        const int rank = rankOf(m.from) * 8;
        const bool kingSide = fileOf(m.to) == 6;
        const int rookFrom = rank + (kingSide ? 7 : 0), rookTo = rank + (kingSide ? 5 : 3);
        units_[rookTo] = units_[rookFrom];
        units_[rookFrom] = {};
    }
}

void Game::play(const Move& m) {
    record(m, toUci(m));
    advance(m);
}

bool Game::owns(int s) const { return s >= 0 && s < 64 && pos_.sq[s] != EMPTY && sideOf(pos_.sq[s]) == pos_.side; }

bool Game::canUseAbility(int s, int which) const {
    return battleGame_ && (which == 0 || which == 1) && !pending_ && owns(s) && !over() &&
           battle::abilityUseful(pos_.sq, units_, s, ply(), which);
}

std::vector<battle::AbilityEffect> Game::useAbility(int s, int which) {
    Move marker;
    marker.from = marker.to = static_cast<int8_t>(s);
    marker.flags = kAbilityFlag;
    record(marker, std::string{static_cast<char>('a' + fileOf(s)), static_cast<char>('1' + rankOf(s)), '!',
                               static_cast<char>('0' + which)});
    auto effects = battle::useAbility(pos_.sq, units_, s, ply() - 1, which);
    pos_.side = pos_.side == White ? Black : White;
    pos_.ep = -1;
    refresh();
    return effects;
}

const battle::Battle& Game::begin(const Move& m) {
    const int cap = capturedSquare(m);
    const int8_t a = pos_.sq[m.from];
    battle::Mods mods[2] = {units_[m.from].mods, units_[cap].mods};
    const int squares[2] = {m.from, cap};
    int whitePieces = 0;
    for (int8_t p : pos_.sq) whitePieces += p > 0;
    for (int i = 0; i < 2; ++i) {
        mods[i].phoenix = mods[i].phoenix && !units_[squares[i]].phoenixUsed;
        if (rules_.lastStand && whitePieces == 1 && pos_.sq[squares[i]] > 0) {
            mods[i].atkPct += 50;
            mods[i].defPct += 50;
        }
    }
    pending_.emplace(typeOf(a), a > 0, hpAt(m.from), typeOf(pos_.sq[cap]), hpAt(cap), battleSeed(seedBase_, ply()), mods[0], mods[1]);
    pendingMove_ = m;
    pendingCmds_.clear();
    // Buffs and curses from abilities used on the board.
    for (int i = 0; i < 2; ++i) {
        const battle::Unit& u = units_[i == 0 ? m.from : cap];
        pending_->prepare(i, u.buffs & battle::kBulwark ? 2 : u.buffs & battle::kShield ? 1 : 0, u.buffs & battle::kEmpower);
        pending_->curse(i, u.curses);
    }
    // Reinforcements (D-0030): the pieces guarding the contested square give one-shot assists.
    if (!rogue_)
        for (int i = 0; i < 2; ++i) {
            const std::vector<int> g = guards(m.from, cap, i);
            for (size_t k = 0; k < g.size(); ++k) pending_->reinforce(i, static_cast<int>(k), typeOf(pos_.sq[g[k]]));
        }
    return *pending_;
}

std::vector<int> Game::guards(int from, int cap, int fighter) const {
    Position board = pos_;
    board.sq[from] = EMPTY;  // the attacker leaves its square, so a piece lined up behind it joins in
    std::vector<int> found = board.attackers(cap, sideOf(pos_.sq[fighter == 0 ? from : cap]));
    constexpr int kRank[7] = {9, 4, 3, 2, 1, 0, 5};  // most valuable first: queen, rook, bishop, knight, pawn, king
    std::sort(found.begin(), found.end(), [&](int x, int y) {
        const int rx = kRank[typeOf(board.sq[x])], ry = kRank[typeOf(board.sq[y])];
        return rx != ry ? rx < ry : x < y;
    });
    if (found.size() > static_cast<size_t>(battle::kAssistSlots)) found.resize(battle::kAssistSlots);
    return found;
}

std::vector<battle::Event> Game::command(battle::Command c) {
    if (!pending_ || pending_->over()) return {};
    pendingCmds_ += static_cast<char>('0' + static_cast<int>(c));
    return pending_->act(c);
}

battle::Command Game::aiCommand() { return pending_->aiChoice(); }

void Game::finishBattle() {
    if (!pending_ || !pending_->over()) return;
    const battle::Battle& f = *pending_;
    const Move m = pendingMove_;
    const bool attackerWon = f.winner() == 0;
    const int left = f.fighter(f.winner()).hp;
    const bool whiteWon = f.fighter(f.winner()).white;
    const bool phoenixSpent = f.phoenixUsed(f.winner());
    const std::string token = toUci(m) + ":" + pendingCmds_;
    pending_.reset();
    pendingCmds_.clear();
    record(m, token);
    const int cap = capturedSquare(m);
    units_[m.from].buffs = units_[m.from].curses = 0;  // a battle uses up both pieces' buffs and curses
    units_[cap].buffs = units_[cap].curses = 0;
    const int winnerSq = attackerWon ? m.from : cap;
    units_[winnerSq].dmg = maxHpAt(winnerSq) - left;
    units_[winnerSq].phoenixUsed = units_[winnerSq].phoenixUsed || phoenixSpent;
    if (rules_.bloodlust && whiteWon)
        units_[winnerSq].dmg = std::max(0, units_[winnerSq].dmg - maxHpAt(winnerSq) * 30 / 100);
    if (rules_.momentum && whiteWon) units_[winnerSq].buffs |= battle::kEmpower;  // record() already snapshotted, so undo restores
    if (attackerWon) {
        advance(m);
        return;
    }
    tallyRemoved(m.from);
    units_[m.from] = {};
    pos_ = repelled(pos_, m);
    refresh();
}

void Game::undo() {
    if (pending_ || moves_.empty() || resigned_ >= 0) return;  // a resignation is final
    claimed_ = false;
    bool wasPass;
    do {  // a forced pass is not a turn of its own: undoing it also takes back the move that caused it
        wasPass = isPass(moves_.back());
        pos_ = history_.back();
        history_.pop_back();
        units_ = unitHistory_.back();
        unitHistory_.pop_back();
        fallen_.resize(tallyHistory_.back().first);
        kills_ = tallyHistory_.back().second;
        tallyHistory_.pop_back();
        moves_.pop_back();
        tokens_.pop_back();
    } while (wasPass && !moves_.empty());
    passPending_ = false;
    refresh();
}

std::string Game::encode() const {
    std::string out;
    for (const std::string& t : tokens_) out += (out.empty() ? "" : " ") + t;
    if (pending_) out += (out.empty() ? "" : " ") + toUci(pendingMove_) + ":" + pendingCmds_;
    if (claimed_) out += out.empty() ? "=" : " =";
    if (resigned_ >= 0) out += std::string(out.empty() ? "" : " ") + (resigned_ == White ? "Rw" : "Rb");
    return out;
}

bool Game::claimRepetition() {
    if (pending_ || over() || reps_ < 3) return false;
    claimed_ = true;
    status_ = Status::Repetition;
    return true;
}

bool Game::resign(int side) {
    if (rogue_ || over() || (side != White && side != Black)) return false;
    pending_.reset();  // a pending battle followed by a final token can't be written in the record
    pendingCmds_.clear();
    resigned_ = side;
    return true;
}

int Game::actions() const {
    int n = static_cast<int>(tokens_.size()) + claimed_ + (resigned_ >= 0);
    for (const std::string& t : tokens_) {
        if (t == "--") --n;  // passes are automatic, never an action by a player
        const size_t colon = t.find(':');
        if (colon != std::string::npos) n += static_cast<int>(t.size() - colon - 1);
    }
    if (pending_) n += 1 + static_cast<int>(pendingCmds_.size());
    return n;
}

int Game::actor() const {
    if (pending_) return pending_->fighter(pending_->turn()).white ? White : Black;
    return pos_.side;
}

std::string Game::lastToken() const { return tokens_.empty() ? "" : tokens_.back(); }

bool Game::applyToken(const std::string& t, const std::function<bool(int who)>& allowed) {
    if (t == "--") {  // the pass was already made automatically when the previous turn was applied
        if (!passPending_) return false;
        passPending_ = false;
        return true;
    }
    if (passPending_) return false;
    if (pending_ || over()) return false;  // a battle still in progress (or the game's end) must be last
    if (t == "=") return allowed(actor()) && claimRepetition();
    if (t == "Rw" || t == "Rb") {  // either side may resign, even off turn
        const int who = t[1] == 'w' ? White : Black;
        return allowed(who) && resign(who);
    }
    if (!allowed(actor())) return false;
    const size_t colon = t.find(':'), bang = t.find('!');
    if (colon != std::string::npos) {
        if (!battleGame_ || bang != std::string::npos) return false;
        const Move m = find(t.substr(0, colon));
        const std::string cmds = t.substr(colon + 1);
        if (m.from < 0 || !startsBattle(m)) return false;
        for (char c : cmds)
            if (c < '0' || c >= '0' + battle::kCommandCount) return false;  // checked first so a bad token leaves no half-begun battle
        begin(m);
        for (char c : cmds) {
            if (pending_->over()) {  // more commands than the battle has turns
                pending_.reset();
                pendingCmds_.clear();
                return false;
            }
            if (!allowed(actor())) return false;  // the battle stays pending with the commands so far
            command(static_cast<battle::Command>(c - '0'));
        }
        if (pending_->over()) finishBattle();
        return true;
    }
    if (bang != std::string::npos) {
        if (t.size() != 4 || bang != 2 || t[0] < 'a' || t[0] > 'h' || t[1] < '1' || t[1] > '8' || (t[3] != '0' && t[3] != '1'))
            return false;
        const int s = (t[1] - '1') * 8 + (t[0] - 'a'), which = t[3] - '0';
        if (!canUseAbility(s, which)) return false;
        useAbility(s, which);
        return true;
    }
    const Move m = find(t);
    if (m.from < 0 || startsBattle(m)) return false;
    play(m);
    return true;
}

bool Game::replay(const std::string& tokens, int from, int side) {
    if (rogue_) resetRogue(rogueStart_, rogueUnits_, rules_, seedBase_);
    else reset(battleGame_, seedBase_);
    int n = 0;
    const auto allowed = [&](int who) { return n++ < from || side < 0 || who == side; };
    std::istringstream in(tokens);
    std::string t;
    while (in >> t)
        if (!applyToken(t, allowed)) return false;
    return true;
}

}  // namespace game
