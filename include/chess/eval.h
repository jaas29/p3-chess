#pragma once
#include <bit>

#include "chess/board.h"

namespace chess
{
    // centipawns, indexed like the sheets: P N B R Q K
    constexpr int PIECE_VALUE[6] = {100, 320, 330, 500, 900, 0};

    // material only; + is good for the side to move
    inline int evaluate(const Board &b)
    {
        int white = 0;
        int black = 0;
        for (int i = 0; i < 6; ++i)
        {
            white += PIECE_VALUE[i] * std::popcount(b.pieces[i]);
            black += PIECE_VALUE[i] * std::popcount(b.pieces[i + 6]);
        }
        int score = white - black;
        if (b.side_to_move == Color::Black)
            score = -score;
        return score;
    }
}