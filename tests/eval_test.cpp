#include <cassert>

#include "chess/board.h"
#include "chess/eval.h"

using namespace chess;

int main()
{
    // equal material is 0
    Board s = Board::from_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    assert(evaluate(s) == 0);
    // black has no queen: about +900 for white to move, the exact opposite for black
    Board w = Board::from_fen("rnb1kbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    Board bl = Board::from_fen("rnb1kbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1");
    assert(evaluate(w) > 850 && evaluate(w) < 950);
    assert(evaluate(bl) == -evaluate(w));
    // a knight in the centre beats a knight in the corner
    Board centre = Board::from_fen("4k3/8/8/8/3N4/8/8/4K3 w - - 0 1");
    Board corner = Board::from_fen("4k3/8/8/8/8/8/8/N3K3 w - - 0 1");
    assert(evaluate(centre) > evaluate(corner));
    // same picture for black: d5 knight beats h8 knight
    Board bc = Board::from_fen("4k3/8/8/3n4/8/8/8/4K3 b - - 0 1");
    Board bk = Board::from_fen("4k2n/8/8/8/8/8/8/4K3 b - - 0 1");
    assert(evaluate(bc) > evaluate(bk));
}
