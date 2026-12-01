#include <cassert>

#include "chess/notation.h"

using namespace chess;

int main()
{
    // square and move names
    assert(square_name(28) == "e4");
    assert(square_name(63) == "h8");
    assert(move_to_string(Move{12, 28}) == "e2e4");
    // typed text finds the legal move, with its flag filled in by movegen
    Board b = Board::from_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    assert(parse_move(b, "e2e4")->flag == MoveFlag::DoublePush);
    assert(!parse_move(b, "e2e5").has_value());
    // promotion letter and castling
    Board p = Board::from_fen("8/P7/8/8/8/8/8/k6K w - - 0 1");
    assert(parse_move(p, "a7a8q")->promotion == Piece::W_queen);
    Board c = Board::from_fen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    assert(parse_move(c, "e1g1")->flag == MoveFlag::Castle);
}
