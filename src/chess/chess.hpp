#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace chess {

// Pieces are signed: positive = white, negative = black.
enum PieceType : int8_t { EMPTY = 0, PAWN = 1, KNIGHT, BISHOP, ROOK, QUEEN, KING };
enum Side : uint8_t { White = 0, Black = 1 };

enum MoveFlag : uint8_t { CAPTURE = 1, EN_PASSANT = 2, CASTLE = 4, DOUBLE_PUSH = 8 };

struct Move {
    int8_t from = -1, to = -1;
    int8_t promo = EMPTY;  // piece type for promotions
    uint8_t flags = 0;
};

enum class Status { Playing, Check, Checkmate, Stalemate, Repetition };

// What makes two positions "the same" for repetition (FIDE art. 9.2): placement, side to move,
// castling rights, and the en-passant square only when an en-passant capture is actually legal.
struct PositionKey {
    std::array<int8_t, 64> sq;
    uint8_t side;
    uint8_t castling;
    int8_t ep;
    bool operator==(const PositionKey& o) const {
        return sq == o.sq && side == o.side && castling == o.castling && ep == o.ep;
    }
};

std::string toUci(const Move& m);

// Square index = rank * 8 + file; rank 0 is white's back rank, file 0 is the a-file.
inline int fileOf(int s) { return s & 7; }
inline int rankOf(int s) { return s >> 3; }
inline int typeOf(int8_t p) { return p < 0 ? -p : p; }
inline Side sideOf(int8_t p) { return p > 0 ? White : Black; }

struct Position {
    std::array<int8_t, 64> sq{};
    Side side = White;
    uint8_t castling = 0b1111;  // 1 = white O-O, 2 = white O-O-O, 4 = black O-O, 8 = black O-O-O
    int8_t ep = -1;             // en-passant target square, or -1
    // Roguelike stages: no check rules and no castling, so a king is just another piece that can be captured.
    bool noCheck = false;
    // Roguelike Field Promotion: white pawns promote on rank 7 (index 6) already.
    bool earlyPromoWhite = false;

    static Position start();
    static Position fromFen(const std::string& fen);

    std::vector<Move> legalMoves() const;
    // Moves that may leave the mover's own king attacked, and may capture the enemy king (battle mode).
    std::vector<Move> pseudoLegalMoves() const;
    Position apply(const Move& m) const;
    bool attacked(int square, Side by) const;
    // Every square holding a piece of `by` that attacks `square` (pins ignored).
    std::vector<int> attackers(int square, Side by) const;
    bool inCheck(Side c) const;
    int kingSquare(Side c) const;
    PositionKey key() const;
    // Finds the legal move written in UCI notation ("e2e4", "e7e8q"); from = -1 when there is none.
    Move parseUci(const std::string& uci) const;

private:
    void pseudoMoves(std::vector<Move>& out) const;
};

}  // namespace chess
