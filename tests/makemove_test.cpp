#include <cassert>
#include <iostream>

#include "chess/makemove.h"

using namespace chess;

int main()
{
    Board b = Board::from_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    Move m{12, 28, Piece::No_piece, MoveFlag::DoublePush};

    make_move(b, m);
    assert(b.piece_at(12) == Piece::No_piece);
    assert(b.piece_at(28) == Piece::W_pawn);
    assert(b.side_to_move == Color::Black);
    // double push sets the ep square (e3)
    assert(b.ep_square == 20);

    Board c = Board::from_fen("rnbqkbnr/ppp1pppp/8/3p4/4P3/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 2");
    Move p{28, 35};
    Undo u = make_move(c, p);
    assert(c.piece_at(28) == Piece::No_piece);
    assert(c.piece_at(35) == Piece::W_pawn);
    assert(u.captured == Piece::B_pawn);
    assert(!has_piece(c.pieces[static_cast<int>(Piece::B_pawn)], 35));
    // make then unmake gives back the same board: quiet move
    Board before = Board::from_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    Board r = before;
    Undo u1 = make_move(r, m);
    unmake_move(r, m, u1);
    assert(r == before);
    // make then unmake gives back the same board: capture
    Board before2 = Board::from_fen("rnbqkbnr/ppp1pppp/8/3p4/4P3/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 2");
    Board r2 = before2;
    Undo u2 = make_move(r2, p);
    unmake_move(r2, p, u2);
    assert(r2 == before2);
    // e5xd6 en passant: lands on d6, removes the black pawn on d5
    Board e = Board::from_fen("rnbqkbnr/1pp1pppp/p7/3pP3/8/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 3");
    Board e_before = e;
    Move ep{36, 43, Piece::No_piece, MoveFlag::EnPassant};
    Undo ue = make_move(e, ep);
    assert(e.piece_at(43) == Piece::W_pawn);
    assert(e.piece_at(35) == Piece::No_piece);
    unmake_move(e, ep, ue);
    assert(e == e_before);
    // a7a8=Q puts a queen on a8, and unmake brings the pawn back
    Board q = Board::from_fen("8/P7/8/8/8/8/8/k6K w - - 0 1");
    const Board q_before = q;
    Move promo{48, 56, Piece::W_queen, MoveFlag::Normal};
    Undo uq = make_move(q, promo);
    assert(q.piece_at(56) == Piece::W_queen);
    assert(q.piece_at(48) == Piece::No_piece);
    unmake_move(q, promo, uq);
    assert(q == q_before);
    // O-O: king to g1, rook to f1, white loses both rights, round trip restores all
    Board c2 = Board::from_fen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    const Board c2_before = c2;
    Move oo{4, 6, Piece::No_piece, MoveFlag::Castle};
    Undo uc = make_move(c2, oo);
    assert(c2.piece_at(6) == Piece::W_king);
    assert(c2.piece_at(5) == Piece::W_rook);
    assert(c2.piece_at(7) == Piece::No_piece);
    assert(c2.castling == (CASTLE_BK | CASTLE_BQ));
    unmake_move(c2, oo, uc);
    assert(c2 == c2_before);
}