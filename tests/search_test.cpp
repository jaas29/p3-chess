#include <cassert>

#include "chess/search.h"

using namespace chess;

int main()
{
    // free queen: Rd1xd5 wins 900
    Board q = Board::from_fen("4k3/8/8/3q4/8/8/8/3RK3 w - - 0 1");
    Move m1 = find_best_move(q, 2);
    assert(m1.from == 3 && m1.to == 35);
    // back-rank mate in 1: Ra1-a8#
    Board mt = Board::from_fen("6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1");
    Move m2 = find_best_move(mt, 2);
    assert(m2.from == 0 && m2.to == 56);
    // stalemate: black has no moves and is not in check, so 0
    Board st = Board::from_fen("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");
    Searcher ss;
    assert(ss.negamax(st, 1, 0, -INF, INF) == 0);
    // quiescence: at depth 1, Qxd5 looks like +100, but exd5 loses the queen, so don't
    Board qs = Board::from_fen("4k3/8/4p3/3p4/8/8/8/3QK3 w - - 0 1");
    Move m3 = find_best_move(qs, 1);
    assert(!(m3.from == 3 && m3.to == 35));
    // MVV-LVA: pawn takes queen comes before queen takes pawn
    Board mv = Board::from_fen("4k3/8/8/3q4/2P5/8/8/3QK3 w - - 0 1");
    std::vector<Move> ms = generate_legal_moves(mv);
    order_moves(mv, ms);
    assert(ms[0].from == 26 && ms[0].to == 35);
    // iterative deepening with a clock: answers in time and reports how deep it got
    Board kp = Board::from_fen("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    Searcher timed;
    const SearchResult r = timed.search(kp, SearchLimits{.time_ms = 300});
    assert(r.depth >= 2 && r.ms < 1000);
    // the transposition table changes the work, not the answer
    const char *fens[] = {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
                          "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
                          "4k3/8/8/3q4/8/8/8/3RK3 w - - 0 1"};
    for (const char *fen : fens)
    {
        Board a = Board::from_fen(fen);
        Board c = a;
        Searcher with_tt;
        Searcher without_tt;
        const SearchResult on = with_tt.search(a, SearchLimits{.max_depth = 4});
        const SearchResult off = without_tt.search(c, SearchLimits{.max_depth = 4, .use_tt = false});
        assert(on.score == off.score);
        assert(on.nodes <= off.nodes);
    }
    // repetition: black is a queen down, so going back to a position from the game (a draw) is best
    Board rep = Board::from_fen("4k3/8/8/8/8/8/8/Q6K b - - 0 1");
    Board after_kd8 = rep;
    make_move(after_kd8, Move{60, 59});
    Searcher rs;
    const SearchResult rr = rs.search(rep, SearchLimits{.max_depth = 3}, {zobrist_hash(after_kd8)});
    assert(rr.best == (Move{60, 59}) && rr.score == 0);
}
