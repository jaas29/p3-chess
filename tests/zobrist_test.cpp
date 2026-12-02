#include <cassert>

#include "chess/makemove.h"
#include "chess/zobrist.h"

using namespace chess;

int main()
{
    const Board start = Board::from_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    // same position, same hash; the side to move changes it
    assert(zobrist_hash(start) == zobrist_hash(Board::from_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1")));
    assert(zobrist_hash(start) != zobrist_hash(Board::from_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1")));
    // castling rights and the ep square are part of the position
    assert(zobrist_hash(start) != zobrist_hash(Board::from_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w Kkq - 0 1")));
    // two move orders reaching the same position (a transposition) give the same hash
    Board a = start;
    make_move(a, Move{6, 21});  // Nf3
    make_move(a, Move{62, 45}); // Nf6
    make_move(a, Move{1, 18});  // Nc3
    Board b = start;
    make_move(b, Move{1, 18});  // Nc3
    make_move(b, Move{62, 45}); // Nf6
    make_move(b, Move{6, 21});  // Nf3
    assert(a == b);
    assert(zobrist_hash(a) == zobrist_hash(b));
    // make + unmake gives the hash back
    Board c = start;
    const std::uint64_t before = zobrist_hash(c);
    const Move e4{12, 28, Piece::No_piece, MoveFlag::DoublePush};
    const Undo u = make_move(c, e4);
    assert(zobrist_hash(c) != before);
    unmake_move(c, e4, u);
    assert(zobrist_hash(c) == before);
}
