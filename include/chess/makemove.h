#pragma once
#include "chess/board.h"
#include "chess/move.h"

namespace chess
{
    struct Undo
    {
        Piece captured = Piece::No_piece;
        int ep_square = -1;
        int castling = 0;
    };
    // a right dies when the king or that rook leaves its square, or something lands on it
    inline void clear_castling_rights(Board &b, int sq)
    {
        if (sq == 4)
            b.castling &= ~(CASTLE_WK | CASTLE_WQ);
        if (sq == 7)
            b.castling &= ~CASTLE_WK;
        if (sq == 0)
            b.castling &= ~CASTLE_WQ;
        if (sq == 60)
            b.castling &= ~(CASTLE_BK | CASTLE_BQ);
        if (sq == 63)
            b.castling &= ~CASTLE_BK;
        if (sq == 56)
            b.castling &= ~CASTLE_BQ;
    }

    inline Undo make_move(Board &b, const Move &m)
    {
        Undo u;
        u.ep_square = b.ep_square;
        u.castling = b.castling;

        const Piece moving = b.piece_at(m.from);
        int cap_sq = m.to;
        if (m.flag == MoveFlag::EnPassant)
        {
            if (b.side_to_move == Color::White)
            {
                cap_sq = m.to - 8;
            }
            else
            {
                cap_sq = m.to + 8;
            }
        }
        u.captured = b.piece_at(cap_sq);
        if (u.captured != Piece::No_piece)
        {
            b.remove(u.captured, cap_sq);
        }
        b.remove(moving, m.from);
        if (m.promotion != Piece::No_piece)
            b.place(m.promotion, m.to); // the new piece lands, the pawn is gone
        else
            b.place(moving, m.to);

        // castling: the king already jumped 2 squares, now the rook hops over it
        if (m.flag == MoveFlag::Castle)
        {
            Piece rook = Piece::W_rook;
            if (b.side_to_move == Color::Black)
                rook = Piece::B_rook;
            if (m.to > m.from)
            {
                b.remove(rook, m.from + 3); // h → f
                b.place(rook, m.from + 1);
            }
            else
            {
                b.remove(rook, m.from - 4); // a → d
                b.place(rook, m.from - 1);
            }
        }
        // king or rook left its square, or a rook was captured on its square
        clear_castling_rights(b, m.from);
        clear_castling_rights(b, m.to);

        // en passant lasts one move, unless this move is a double push
        b.ep_square = -1;
        if (m.flag == MoveFlag::DoublePush)
        {
            b.ep_square = (m.from + m.to) / 2; // the jumped-over square
        }

        if (b.side_to_move == Color::White)
        {
            b.side_to_move = Color::Black;
        }
        else
        {
            b.side_to_move = Color::White;
        }
        return u;
    }
    inline void unmake_move(Board &b, const Move &m, const Undo &u)
    {
        if (b.side_to_move == Color::White)
        {
            b.side_to_move = Color::Black;
        }
        else
        {
            b.side_to_move = Color::White;
        }

        b.ep_square = u.ep_square;
        b.castling = u.castling;

        const Piece moving = b.piece_at(m.to);
        b.remove(moving, m.to);
        if (m.promotion != Piece::No_piece)
        {
            if (b.side_to_move == Color::White)
                b.place(Piece::W_pawn, m.from);
            else
                b.place(Piece::B_pawn, m.from);
        }
        else
            b.place(moving, m.from);

        // same as make: the side is flipped back, so side_to_move is the mover again
        int cap_sq = m.to;

        if (m.flag == MoveFlag::Castle)
        {
            Piece rook = Piece::W_rook;
            if (b.side_to_move == Color::Black)
                rook = Piece::B_rook;
            if (m.to > m.from)
            {
                b.remove(rook, m.from + 1); // f → h
                b.place(rook, m.from + 3);
            }
            else
            {
                b.remove(rook, m.from - 1); // d → a
                b.place(rook, m.from - 4);
            }
        }
        if (m.flag == MoveFlag::EnPassant)
        {
            if (b.side_to_move == Color::White)
            {
                cap_sq = m.to - 8;
            }
            else
            {
                cap_sq = m.to + 8;
            }
        }

        if (u.captured != Piece::No_piece)
        {
            b.place(u.captured, cap_sq);
        }
    }

}