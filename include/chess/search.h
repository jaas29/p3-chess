#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstdint>
#include <utility>
#include <vector>

#include "chess/eval.h"
#include "chess/makemove.h"
#include "chess/movegen.h"
#include "chess/tt.h"
#include "chess/zobrist.h"

namespace chess
{
    constexpr int INF = 1000000;
    constexpr int MATE = 100000;
    constexpr int MATE_BOUND = MATE - 1000; // any score beyond this is "mate in some moves"
    constexpr int MAX_PLY = 128;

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

    // what this move captures, or No_piece (en passant always takes a pawn)
    inline Piece captured_piece(const Board &b, const Move &m)
    {
        if (m.flag == MoveFlag::EnPassant)
            return Piece::W_pawn;
        return b.piece_at(m.to);
    }

    // MVV-LVA: biggest victim first, cheapest attacker first; quiet moves score 0
    inline int move_order_score(const Board &b, const Move &m)
    {
        const Piece victim = captured_piece(b, m);
        if (victim == Piece::No_piece)./build/release/play perft 6
            return 0;
        const int v = PIECE_VALUE[static_cast<int>(victim) % 6];
        const int a = PIECE_VALUE[static_cast<int>(b.piece_at(m.from)) % 6];
        return 10 * v - a + 10000; // + 10000 keeps every capture ahead of every quiet move
    }

    inline void order_moves(const Board &b, std::vector<Move> &moves)
    {
        std::stable_sort(moves.begin(), moves.end(), [&b](const Move &x, const Move &y)
                         { return move_order_score(b, x) > move_order_score(b, y); });
    }

    // mate scores count from the root ("mate in 3 from here"), but the table stores them
    // counted from the node, so the same entry is right wherever the position comes up again
    inline int score_to_tt(int score, int ply)
    {
        if (score > MATE_BOUND)
            return score + ply;
        if (score < -MATE_BOUND)
            return score - ply;
        return score;
    }
    inline int score_from_tt(int score, int ply)
    {
        if (score > MATE_BOUND)
            return score - ply;
        if (score < -MATE_BOUND)
            return score + ply;
        return score;
    }

    struct SearchLimits
    {
        int max_depth = 64;
        int time_ms = 0;          // 0 = no clock, stop only at max_depth
        bool use_tt = true;       // transposition table on/off, for the benchmark
        bool use_ordering = true; // main search: TT move + MVV-LVA + killers on/off, for the benchmark
    };

    struct SearchResult
    {
        Move best{};
        int score = 0;           // from the side to move's view
        int depth = 0;           // last depth that finished completely
        std::uint64_t nodes = 0; // positions visited, quiescence included
        double ms = 0;
    };

    // Everything one search needs to remember, in one object instead of globals.
    // Keep one Searcher for a whole game: its transposition table carries over between moves.
    class Searcher
    {
    public:
        // iterative deepening: depth 1, 2, 3... until max_depth or the clock runs out;
        // `history` = hashes of the positions already played in the game, for repetition draws
        SearchResult search(Board &b, const SearchLimits &limits, const std::vector<std::uint64_t> &history = {})
        {
            limits_ = limits;
            start_ = std::chrono::steady_clock::now();
            stopped_ = false;
            nodes_ = 0;
            killers_ = {};
            path_ = history;

            SearchResult result;
            std::vector<Move> root_moves = generate_legal_moves(b);
            if (root_moves.empty())
                return result;
            result.best = root_moves[0]; // a legal answer in hand even if time runs out at once
            if (limits_.use_ordering)
                order_moves(b, root_moves);

            path_.push_back(zobrist_hash(b));
            for (int depth = 1; depth <= limits_.max_depth; ++depth)
            {
                int alpha = -INF;
                Move best_this_depth = root_moves[0];
                for (const Move &m : root_moves)
                {
                    Undo u = make_move(b, m);
                    const int score = -negamax(b, depth - 1, 1, -INF, -alpha);
                    unmake_move(b, m, u);
                    if (stopped_)
                        break;
                    if (score > alpha)
                    {
                        alpha = score;
                        best_this_depth = m;
                    }
                }
                if (stopped_)
                    break; // this depth did not finish: keep the answer from the last one that did

                result.best = best_this_depth;
                result.score = alpha;
                result.depth = depth;

                // next depth: try this depth's best move first, so alpha-beta cuts sooner
                const auto it = std::find(root_moves.begin(), root_moves.end(), best_this_depth);
                std::rotate(root_moves.begin(), it, it + 1);

                if (alpha > MATE_BOUND)
                    break; // forced mate found: deeper search cannot do better
                if (limits_.time_ms > 0 && elapsed_ms() * 2 > limits_.time_ms)
                    break; // the next depth takes several times longer: it would not finish
            }
            path_.pop_back();

            result.nodes = nodes_;
            result.ms = elapsed_ms();
            return result;
        }

        // best score for the side to move; ply = distance from the root
        int negamax(Board &b, int depth, int ply, int alpha, int beta)
        {
            // check extension: a check is forcing, so look one move further; otherwise a mate
            // that needs one more ply falls just past the horizon
            const bool checked = in_check(b);
            if (checked)
                ++depth;
            if (depth <= 0)
                return quiesce(b, alpha, beta);
            if (ply >= MAX_PLY - 1)
                return evaluate(b); // safety stop for very long forcing lines
            if (tick())
                return 0;

            const std::uint64_t key = zobrist_hash(b);
            // the same position earlier in this line or in the game: the side to move can repeat it, a draw
            if (ply > 0 && std::find(path_.begin(), path_.end(), key) != path_.end())
                return 0;

            // transposition table: maybe we searched this exact position before, deep enough
            const Move *tt_move = nullptr;
            if (limits_.use_tt)
            {
                if (const TTEntry *e = tt_.probe(key))
                {
                    tt_move = &e->best;
                    if (e->depth >= depth)
                    {
                        const int s = score_from_tt(e->score, ply);
                        if (e->bound == Bound::Exact)
                            return s;
                        if (e->bound == Bound::Lower && s >= beta)
                            return beta;
                        if (e->bound == Bound::Upper && s <= alpha)
                            return alpha;
                    }
                }
            }

            std::vector<Move> moves = generate_legal_moves(b);
            if (moves.empty())
            {
                if (checked)
                    return -MATE + ply; // mated; a mate closer to the root is worse for us
                return 0;               // stalemate is a draw
            }
            Move tt_best{};
            if (tt_move != nullptr)
                tt_best = *tt_move; // copy: the slot may be overwritten while we search below
            if (limits_.use_ordering)
                order(b, moves, tt_move != nullptr ? &tt_best : nullptr, ply);

            const int alpha_orig = alpha;
            Move best = moves[0];
            path_.push_back(key);
            for (const Move &m : moves)
            {
                Undo u = make_move(b, m);
                const int score = -negamax(b, depth - 1, ply + 1, -beta, -alpha);
                unmake_move(b, m, u);
                if (stopped_)
                {
                    path_.pop_back();
                    return 0;
                }
                if (score >= beta)
                {
                    path_.pop_back();
                    if (captured_piece(b, m) == Piece::No_piece)
                        add_killer(m, ply);
                    if (limits_.use_tt)
                        tt_.store(key, depth, score_to_tt(beta, ply), Bound::Lower, m);
                    return beta; // they won't allow this line: cut
                }
                if (score > alpha)
                {
                    alpha = score;
                    best = m;
                }
            }
            path_.pop_back();
            if (limits_.use_tt)
                tt_.store(key, depth, score_to_tt(alpha, ply), alpha > alpha_orig ? Bound::Exact : Bound::Upper, best);
            return alpha;
        }

        // at the horizon, keep playing captures until the position is quiet
        int quiesce(Board &b, int alpha, int beta)
        {
            if (tick())
                return 0;
            const int stand_pat = evaluate(b); // "I could also just stop capturing here"
            if (stand_pat >= beta)
                return beta;
            if (stand_pat > alpha)
                alpha = stand_pat;

            std::vector<Move> moves = generate_legal_moves(b);
            std::erase_if(moves, [&b](const Move &m)
                          { return captured_piece(b, m) == Piece::No_piece; });
            order_moves(b, moves); // always on: unordered captures make quiescence explode (see README)
            for (const Move &m : moves)
            {
                Undo u = make_move(b, m);
                const int score = -quiesce(b, -beta, -alpha);
                unmake_move(b, m, u);
                if (stopped_)
                    return 0;
                if (score >= beta)
                    return beta;
                if (score > alpha)
                    alpha = score;
            }
            return alpha;
        }

        void clear_table() { tt_.clear(); }

    private:
        // count the node; every 2048 nodes look at the clock
        bool tick()
        {
            ++nodes_;
            if ((nodes_ & 2047) == 0 && limits_.time_ms > 0 && elapsed_ms() >= limits_.time_ms)
                stopped_ = true;
            return stopped_;
        }

        double elapsed_ms() const
        {
            return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start_).count();
        }

        // killer moves: quiet moves that caused a cutoff at this ply in a sibling line
        void add_killer(const Move &m, int ply)
        {
            if (ply >= MAX_PLY || killers_[ply][0] == m)
                return;
            killers_[ply][1] = killers_[ply][0];
            killers_[ply][0] = m;
        }

        // TT move first, then captures (MVV-LVA), then killers, then the other quiet moves
        void order(const Board &b, std::vector<Move> &moves, const Move *tt_move, int ply) const
        {
            std::vector<std::pair<int, Move>> scored;
            scored.reserve(moves.size());
            for (const Move &m : moves)
            {
                int s = move_order_score(b, m);
                if (tt_move != nullptr && m == *tt_move)
                    s = 1000000;
                else if (s == 0 && ply < MAX_PLY && (m == killers_[ply][0] || m == killers_[ply][1]))
                    s = 5000;
                scored.emplace_back(s, m);
            }
            std::stable_sort(scored.begin(), scored.end(), [](const auto &x, const auto &y)
                             { return x.first > y.first; });
            for (std::size_t i = 0; i < moves.size(); ++i)
                moves[i] = scored[i].second;
        }

        TranspositionTable tt_;
        SearchLimits limits_;
        std::chrono::steady_clock::time_point start_{};
        bool stopped_ = false;
        std::uint64_t nodes_ = 0;
        std::vector<std::uint64_t> path_; // hashes from the game start down to this node
        std::array<std::array<Move, 2>, MAX_PLY> killers_{};
    };

    // the simple call the tests and early code use: fixed depth, everything on
    inline Move find_best_move(Board &b, int depth)
    {
        Searcher s;
        return s.search(b, SearchLimits{.max_depth = depth}).best;
    }
}
