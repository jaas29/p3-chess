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
    assert(negamax(st, 1, -INF, INF) == 0);
}
