#include <cassert>

#include "chess/board.h"
#include "chess/eval.h"

using namespace chess;

int main()
{
    // equal material is 0
    Board s = Board::from_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    assert(evaluate(s) == 0);
    // black has no queen: +900 for white to move, -900 for black to move
    Board w = Board::from_fen("rnb1kbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    assert(evaluate(w) == 900);
    Board bl = Board::from_fen("rnb1kbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1");
    assert(evaluate(bl) == -900);
}
