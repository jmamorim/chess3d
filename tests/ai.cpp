// Engine sanity checks: evaluation symmetry and a few positions with one clearly right move.
#include <cstdio>

#include "ai/ai.hpp"
#include "check.hpp"

using namespace chess;

namespace {

// Same position with the colours swapped and the board flipped; its evaluation must match.
Position mirrored(const Position& p) {
    Position m = p;
    for (int s = 0; s < 64; ++s) m.sq[(7 - rankOf(s)) * 8 + fileOf(s)] = static_cast<int8_t>(-p.sq[s]);
    m.side = p.side == White ? Black : White;
    m.castling = static_cast<uint8_t>(((p.castling & 3) << 2) | (p.castling >> 2));
    m.ep = p.ep < 0 ? -1 : static_cast<int8_t>((7 - rankOf(p.ep)) * 8 + fileOf(p.ep));
    return m;
}

Move think(const char* fen, int depth, int marginCp = 0) {
    Searcher s;
    s.start(Position::fromFen(fen), {}, SearchLimits{depth, 10000, marginCp});
    while (!s.step(10)) {}
    return s.best();
}

bool is(const Move& m, int from, int to) { return m.from == from && m.to == to; }

}  // namespace

int main() {
    expect(evaluate(Position::start()) == 0, "start position evaluates to 0");
    const Position middle = Position::fromFen("r1bq1rk1/pp2bppp/2n1pn2/3p4/2PP4/2N1PN2/PP2BPPP/R2QKB1R w KQ - 0 8");
    expect(evaluate(middle) == evaluate(mirrored(middle)), "evaluation is colour-symmetric");

    // Ra1-a8 is mate on the back rank.
    expect(is(think("6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1", 3), 0, 56), "finds mate in one");
    // Qd1xd5 wins an undefended queen.
    expect(is(think("4k3/8/8/3q4/8/8/8/3QK3 w - - 0 1", 3), 3, 35), "takes a hanging queen");
    // Same back-rank mate for black: Ra8-a1.
    expect(is(think("r5k1/8/8/8/8/8/5PPP/6K1 b - - 0 1", 3), 56, 0), "finds mate in one as black");

    // The easier levels' margin still never skips a mate or a free queen, but does vary the moves.
    bool alwaysMates = true, alwaysTakes = true;
    for (int i = 0; i < 20; ++i) {
        alwaysMates &= is(think("6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1", 3, 150), 0, 56);
        alwaysTakes &= is(think("4k3/8/8/3q4/8/8/8/3QK3 w - - 0 1", 3, 150), 3, 35);
    }
    // At depth 1 the losing Qxd5 (exd5) is searched first, before the moves that beat it.
    bool neverBlunders = true;
    for (int i = 0; i < 100; ++i) neverBlunders &= !is(think("6k1/8/4p3/3p4/8/8/8/3QK3 w - - 0 1", 1, 150), 3, 35);
    expect(neverBlunders, "with a margin it never picks a move scored before the bar rose");
    expect(alwaysMates, "with a margin it still plays mate in one");
    expect(alwaysTakes, "with a margin it still takes a hanging queen");
    {
        const char* start = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
        bool varied = false;
        const Move first = think(start, 3, 60);
        for (int i = 0; i < 20 && !varied; ++i) varied = !is(think(start, 3, 60), first.from, first.to);
        expect(varied, "with a margin it varies its moves");
    }

    // A time budget is respected even with no depth cap.
    {
        Searcher s;
        const auto t0 = std::chrono::steady_clock::now();
        s.start(middle, {}, SearchLimits{64, 200});
        while (!s.step(10)) {}
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        std::printf("      200 ms budget: %lld ms, depth %d\n", static_cast<long long>(ms), s.depth());
        expect(ms < 400 && s.depth() >= 2, "stops near its time budget");
    }

    // Stage positions (no check rules): kings are ordinary pieces worth taking, and the search still moves.
    {
        const auto search = [](const Position& p) {
            Searcher s;
            s.start(p, {}, SearchLimits{4, 10000});
            while (!s.step(10)) {}
            return s.best();
        };
        const auto legalIn = [](const Position& p, const Move& m) {
            for (const Move& l : p.legalMoves())
                if (l.from == m.from && l.to == m.to && l.promo == m.promo) return true;
            return false;
        };
        Position kings;
        kings.castling = 0;
        kings.noCheck = true;
        kings.sq[4] = KING;
        kings.sq[60] = -KING;
        kings.sq[0] = ROOK;
        kings.sq[63] = -ROOK;
        expect(legalIn(kings, search(kings)), "stage search with kings returns a legal move");
        Position bare = kings;
        bare.sq[4] = bare.sq[60] = EMPTY;
        expect(legalIn(bare, search(bare)), "stage search without kings returns a legal move");

        // Red if a king is worth nothing (or the search treats its loss as the end of the game).
        Position hanging = bare;
        hanging.sq[63] = EMPTY;
        hanging.sq[56] = -KING;
        hanging.sq[7] = -PAWN;
        expect(is(search(hanging), 0, 56), "a stage king is worth capturing");
        Position lone;
        lone.noCheck = true;
        lone.sq[4] = KING;
        lone.sq[52] = -PAWN;
        expect(evaluate(lone) > 200, "a stage king counts as material");

        // White has pieces but no move once black replies: that is a pass inside the tree, not a mate score.
        Position idle = bare;
        idle.sq[0] = idle.sq[63] = EMPTY;
        idle.sq[8] = PAWN;
        idle.sq[16] = -PAWN;
        idle.sq[48] = -KNIGHT;
        idle.side = Black;
        expect(legalIn(idle, search(idle)), "search through passes returns a legal move");
    }

    // Advantage graph. Red if the sign follows the side to move instead of White, or a mate isn't the cap.
    {
        const Position start = Position::start();
        const Position queenUpW = Position::fromFen("rnb1kbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        const Position queenUpB = Position::fromFen("rnb1kbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1");
        const Position foolsMate = Position::fromFen("rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3");
        std::vector<int> v;
        for (const Position& p : {start, queenUpW, queenUpB, foolsMate}) v.push_back(whiteAdvantage(p));
        expect(v[0] > -100 && v[0] < 100, "the start is about even");
        expect(v[1] > 500 && v[2] > 500, "a queen up is White's advantage whoever is to move");
        expect(v[3] == -kAdvantageCap, "White mated is the bottom of the graph");
    }

    std::printf(failures ? "%d failure(s)\n" : "all passed\n", failures);
    return failures ? 1 : 0;
}
