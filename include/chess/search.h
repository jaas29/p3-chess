#pragma once
#include <bit>
#include <vector>

#include "chess/eval.h"
#include "chess/makemove.h"
#include "chess/movegen.h"

namespace chess
{
    constexpr int INF = 1000000;
    constexpr int MATE = 100000;

    // is the side to move's king attacked right now?
    inline bool in_check(const Board &b)
    {
        Color them = Color::Black;
        Piece our_king = Piece::W_king;
        if (b.side_to_move == Color::Black)
        {
            them = Color::White;
            our_king = Piece::B_king;
        }
        const int king_sq = std::countr_zero(b.pieces[static_cast<int>(our_king)]);
        return is_square_attacked(b, king_sq, them);
    }

    // best score for the side to move, looking depth plies ahead
    inline int negamax(Board &b, int depth, int alpha, int beta)
    {
        if (depth == 0)
            return evaluate(b); // leaf: just look at the board
        const std::vector<Move> moves = generate_legal_moves(b);
        if (moves.empty())
        {
            if (in_check(b))
                return -MATE - depth; // mated; more depth left = faster mate = worse
            return 0;                 // stalemate is a draw
        }
        for (const Move &m : moves)
        {
            Undo u = make_move(b, m);
            const int score = -negamax(b, depth - 1, -beta, -alpha);
            unmake_move(b, m, u);
            if (score >= beta)
                return beta; // they won't allow this line: cut
            if (score > alpha)
                alpha = score;
        }
        return alpha;
    }

    // root: same loop, but remember WHICH move gave the best score
    inline Move find_best_move(Board &b, int depth)
    {
        Move best{};
        int alpha = -INF;
        for (const Move &m : generate_legal_moves(b))
        {
            Undo u = make_move(b, m);
            const int score = -negamax(b, depth - 1, -INF, -alpha);
            unmake_move(b, m, u);
            if (score > alpha)
            {
                alpha = score;
                best = m;
            }
        }
        return best;
    }
}
