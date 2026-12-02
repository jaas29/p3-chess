#pragma once
#include <bit>

#include "chess/board.h"

namespace chess
{
    // centipawns, indexed like the sheets: P N B R Q K
    constexpr int PIECE_VALUE[6] = {100, 320, 330, 500, 900, 0};

    // bonus per square, drawn the way the board looks from white's side:
    // first row = rank 8, last row = rank 1. Values from the "simplified evaluation function".
    constexpr int PST[6][64] = {
        // pawn: push forward, keep the centre pawns moving, don't weaken the king's pawns
        {0, 0, 0, 0, 0, 0, 0, 0,
         50, 50, 50, 50, 50, 50, 50, 50,
         10, 10, 20, 30, 30, 20, 10, 10,
         5, 5, 10, 25, 25, 10, 5, 5,
         0, 0, 0, 20, 20, 0, 0, 0,
         5, -5, -10, 0, 0, -10, -5, 5,
         5, 10, 10, -20, -20, 10, 10, 5,
         0, 0, 0, 0, 0, 0, 0, 0},
        // knight: centre good, rim bad
        {-50, -40, -30, -30, -30, -30, -40, -50,
         -40, -20, 0, 0, 0, 0, -20, -40,
         -30, 0, 10, 15, 15, 10, 0, -30,
         -30, 5, 15, 20, 20, 15, 5, -30,
         -30, 0, 15, 20, 20, 15, 0, -30,
         -30, 5, 10, 15, 15, 10, 5, -30,
         -40, -20, 0, 5, 5, 0, -20, -40,
         -50, -40, -30, -30, -30, -30, -40, -50},
        // bishop: avoid corners and edges
        {-20, -10, -10, -10, -10, -10, -10, -20,
         -10, 0, 0, 0, 0, 0, 0, -10,
         -10, 0, 5, 10, 10, 5, 0, -10,
         -10, 5, 5, 10, 10, 5, 5, -10,
         -10, 0, 10, 10, 10, 10, 0, -10,
         -10, 10, 10, 10, 10, 10, 10, -10,
         -10, 5, 0, 0, 0, 0, 5, -10,
         -20, -10, -10, -10, -10, -10, -10, -20},
        // rook: 7th rank, central files
        {0, 0, 0, 0, 0, 0, 0, 0,
         5, 10, 10, 10, 10, 10, 10, 5,
         -5, 0, 0, 0, 0, 0, 0, -5,
         -5, 0, 0, 0, 0, 0, 0, -5,
         -5, 0, 0, 0, 0, 0, 0, -5,
         -5, 0, 0, 0, 0, 0, 0, -5,
         -5, 0, 0, 0, 0, 0, 0, -5,
         0, 0, 0, 5, 5, 0, 0, 0},
        // queen: slightly central
        {-20, -10, -10, -5, -5, -10, -10, -20,
         -10, 0, 0, 0, 0, 0, 0, -10,
         -10, 0, 5, 5, 5, 5, 0, -10,
         -5, 0, 5, 5, 5, 5, 0, -5,
         0, 0, 5, 5, 5, 5, 0, -5,
         -10, 5, 5, 5, 5, 5, 0, -10,
         -10, 0, 5, 0, 0, 0, 0, -10,
         -20, -10, -10, -5, -5, -10, -10, -20},
        // king: stay home behind the pawns, castled
        {-30, -40, -40, -50, -50, -40, -40, -30,
         -30, -40, -40, -50, -50, -40, -40, -30,
         -30, -40, -40, -50, -50, -40, -40, -30,
         -30, -40, -40, -50, -50, -40, -40, -30,
         -20, -30, -30, -40, -40, -30, -30, -20,
         -10, -20, -20, -20, -20, -20, -20, -10,
         20, 20, 0, 0, 0, 0, 20, 20,
         20, 30, 10, 0, 0, 10, 30, 20},
    };

    // material + square bonus; + is good for the side to move
    inline int evaluate(const Board &b)
    {
        int white = 0;
        int black = 0;
        for (int i = 0; i < 6; ++i)
        {
            Bitboard w = b.pieces[i];
            while (w != 0)
            {
                const int sq = std::countr_zero(w);
                white += PIECE_VALUE[i] + PST[i][sq ^ 56]; // flip the rank: a1 (0) is row 7 of the table
                w &= w - 1;
            }
            Bitboard k = b.pieces[i + 6];
            while (k != 0)
            {
                const int sq = std::countr_zero(k);
                black += PIECE_VALUE[i] + PST[i][sq]; // black sees the table upside down, so no flip
                k &= k - 1;
            }
        }
        int score = white - black;
        if (b.side_to_move == Color::Black)
            score = -score;
        return score;
    }
}
