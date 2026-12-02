// The engine's command-line program.
//   play                         you are white, the engine thinks 2 s per move
//   play --black --time 5        you are black, the engine thinks 5 s per move
//   play --fen "<FEN>"           start from any position
//   play bench                   search speed table (build with --preset release for real numbers)
//   play perft <depth> [FEN]     count positions and time it
//   play selfplay <games> <depthA> <depthB>   strength test: engine A vs engine B
#include <bit>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "chess/notation.h"
#include "chess/perft.h"
#include "chess/search.h"
#include "chess/zobrist.h"

using namespace chess;

namespace
{
    constexpr std::string_view START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

    // +1.35 style, or "mate in N"
    std::string score_text(int score)
    {
        if (score > MATE_BOUND)
            return "mate in " + std::to_string((MATE - score + 1) / 2);
        if (score < -MATE_BOUND)
            return "mated in " + std::to_string((MATE + score + 1) / 2);
        char buf[32];
        std::snprintf(buf, sizeof buf, "%+.2f", score / 100.0);
        return buf;
    }

    // how a finished game ended, or nothing if it goes on
    enum class Result
    {
        Ongoing,
        WhiteWins,
        BlackWins,
        Draw
    };

    // only kings, or king + one knight or bishop against a bare king: nobody can mate
    bool insufficient_material(const Board &b)
    {
        int minors = 0;
        for (int i = 0; i < 12; ++i)
        {
            const int n = std::popcount(b.pieces[i]);
            const int kind = i % 6;
            if (kind == 5)
                continue; // kings
            if (kind == 1 || kind == 2)
                minors += n;
            else if (n > 0)
                return false; // a pawn, rook or queen can still mate
        }
        return minors <= 1;
    }

    // threefold repetition: this position appeared twice before
    bool threefold(const std::vector<std::uint64_t> &history, std::uint64_t now)
    {
        int seen = 0;
        for (std::uint64_t h : history)
            if (h == now)
                ++seen;
        return seen >= 2;
    }

    Result game_state(const Board &b, const std::vector<std::uint64_t> &history, std::string &why)
    {
        Board copy = b;
        if (generate_legal_moves(copy).empty())
        {
            if (in_check(b))
            {
                why = "checkmate";
                return b.side_to_move == Color::White ? Result::BlackWins : Result::WhiteWins;
            }
            why = "stalemate";
            return Result::Draw;
        }
        if (threefold(history, zobrist_hash(b)))
        {
            why = "threefold repetition";
            return Result::Draw;
        }
        if (insufficient_material(b))
        {
            why = "insufficient material";
            return Result::Draw;
        }
        return Result::Ongoing;
    }

    int play(Color human, int time_ms, std::string_view fen)
    {
        std::string error;
        std::optional<Board> parsed = Board::parse_fen(fen, error);
        if (!parsed)
        {
            std::cerr << "bad FEN: " << error << "\n";
            return 1;
        }
        if (const auto problem = parsed->position_problem())
        {
            std::cerr << "can't play this position: " << *problem << "\n";
            return 1;
        }
        Board b = *parsed;
        Searcher engine;
        std::vector<std::uint64_t> history; // every position before the current one

        std::cout << "You are " << (human == Color::White ? "white" : "black")
                  << ". Type moves like e2e4 (a7a8q to promote, e1g1 to castle), quit to stop.\n";
        while (true)
        {
            b.print();
            std::string why;
            const Result r = game_state(b, history, why);
            if (r != Result::Ongoing)
            {
                std::cout << (r == Result::Draw ? "Draw" : r == Result::WhiteWins ? "White wins" : "Black wins")
                          << " by " << why << ".\n";
                return 0;
            }
            if (in_check(b))
                std::cout << "check!\n";

            Move m{};
            if (b.side_to_move == human)
            {
                std::cout << "your move: ";
                std::string text;
                if (!(std::cin >> text) || text == "quit")
                    return 0;
                const std::optional<Move> typed = parse_move(b, text);
                if (!typed)
                {
                    std::cout << "illegal move, try again\n";
                    continue;
                }
                m = *typed;
            }
            else
            {
                const SearchResult s = engine.search(b, SearchLimits{.time_ms = time_ms}, history);
                m = s.best;
                std::printf("engine plays: %s   (depth %d, score %s, %llu nodes, %.0f ms)\n",
                            move_to_string(m).c_str(), s.depth, score_text(s.score).c_str(),
                            static_cast<unsigned long long>(s.nodes), s.ms);
            }
            history.push_back(zobrist_hash(b));
            make_move(b, m);
        }
    }

    // search speed: the same 4 positions under each search setting
    int bench()
    {
        const char *fens[] = {
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
            "r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4",
            "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
            "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        };
        struct Row
        {
            const char *name;
            int depth;
            bool tt;
            bool ordering;
        };
        // plain alpha-beta is too slow for depth 6 (Kiwipete alone needs 20 million nodes at depth 4)
        const Row rows[] = {
            {"plain alpha-beta", 4, false, false},
            {"+ move ordering", 4, false, true},
            {"+ ordering + TT", 4, true, true},
            {"+ move ordering", 6, false, true},
            {"+ ordering + TT", 6, true, true},
        };
        std::printf("4 positions: start, Italian, Kiwipete, Position 3\n\n");
        std::printf("| %-18s | %5s | %12s | %10s | %12s |\n", "search", "depth", "nodes", "time (ms)", "nodes/sec");
        std::printf("|--------------------|------:|-------------:|-----------:|-------------:|\n");
        for (const Row &row : rows)
        {
            std::uint64_t nodes = 0;
            double ms = 0;
            for (const char *fen : fens)
            {
                Board b = Board::from_fen(fen);
                Searcher s;
                const SearchResult r =
                    s.search(b, SearchLimits{.max_depth = row.depth, .use_tt = row.tt, .use_ordering = row.ordering});
                nodes += r.nodes;
                ms += r.ms;
            }
            std::printf("| %-18s | %5d | %12llu | %10.0f | %12.0f |\n", row.name, row.depth,
                        static_cast<unsigned long long>(nodes), ms, nodes / (ms / 1000.0));
            std::fflush(stdout);
        }
        return 0;
    }

    int run_perft(int depth, std::string_view fen)
    {
        Board b = Board::from_fen(fen);
        const auto t0 = std::chrono::steady_clock::now();
        const std::uint64_t n = perft(b, depth);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        std::printf("perft(%d) = %llu   %.0f ms   %.0f positions/sec\n", depth, static_cast<unsigned long long>(n), ms,
                    n / (ms / 1000.0));
        return 0;
    }

    // play one game from `opening` (moves in text); returns the result from white's side
    Result one_game(const std::vector<std::string> &opening, int white_depth, int black_depth, int &plies)
    {
        Board b = Board::from_fen(START_FEN);
        std::vector<std::uint64_t> history;
        for (const std::string &text : opening)
        {
            history.push_back(zobrist_hash(b));
            make_move(b, *parse_move(b, text));
        }
        Searcher white;
        Searcher black;
        int quiet_plies = 0; // since the last capture or pawn move, for the 50-move rule
        for (plies = 0; plies < 400; ++plies)
        {
            std::string why;
            const Result r = game_state(b, history, why);
            if (r != Result::Ongoing)
                return r;
            if (quiet_plies >= 100)
                return Result::Draw;
            const bool white_moves = b.side_to_move == Color::White;
            Searcher &s = white_moves ? white : black;
            const SearchResult res = s.search(b, SearchLimits{.max_depth = white_moves ? white_depth : black_depth}, history);
            const Piece mover = b.piece_at(res.best.from);
            const bool resets = mover == Piece::W_pawn || mover == Piece::B_pawn ||
                                captured_piece(b, res.best) != Piece::No_piece;
            quiet_plies = resets ? 0 : quiet_plies + 1;
            history.push_back(zobrist_hash(b));
            make_move(b, res.best);
        }
        return Result::Draw; // very long game: call it a draw
    }

    int selfplay(int games, int depth_a, int depth_b)
    {
        // a few different openings so the games are not all identical (the engine is deterministic)
        const std::vector<std::vector<std::string>> openings = {
            {"e2e4", "e7e5"}, {"d2d4", "d7d5"}, {"e2e4", "c7c5"}, {"d2d4", "g8f6"}, {"c2c4", "e7e5"},
            {"e2e4", "e7e6"}, {"e2e4", "c7c6"}, {"g1f3", "d7d5"}, {"d2d4", "f7f5"}, {"e2e4", "d7d5"},
        };
        int a_wins = 0, b_wins = 0, draws = 0;
        for (int g = 0; g < games; ++g)
        {
            const auto &opening = openings[(g / 2) % openings.size()];
            const bool a_is_white = g % 2 == 0; // each opening twice, colours swapped
            int plies = 0;
            const Result r = a_is_white ? one_game(opening, depth_a, depth_b, plies)
                                        : one_game(opening, depth_b, depth_a, plies);
            const char *text = "draw";
            if (r == Result::Draw)
                ++draws;
            else if ((r == Result::WhiteWins) == a_is_white)
            {
                ++a_wins;
                text = "A wins";
            }
            else
            {
                ++b_wins;
                text = "B wins";
            }
            std::printf("game %2d  A=%s  %s %s  -> %s (%d plies)\n", g + 1, a_is_white ? "white" : "black",
                        opening[0].c_str(), opening[1].c_str(), text, plies);
        }
        std::printf("\nA (depth %d) vs B (depth %d): +%d -%d =%d   score %.1f / %d\n", depth_a, depth_b, a_wins,
                    b_wins, draws, a_wins + draws / 2.0, games);
        return 0;
    }
}

int main(int argc, char **argv)
{
    const std::vector<std::string_view> args(argv + 1, argv + argc);
    try
    {
        if (!args.empty() && args[0] == "bench")
            return bench();
        if (!args.empty() && args[0] == "perft")
        {
            if (args.size() < 2)
            {
                std::cerr << "usage: play perft <depth> [FEN]\n";
                return 1;
            }
            return run_perft(std::stoi(std::string(args[1])), args.size() > 2 ? args[2] : START_FEN);
        }
        if (!args.empty() && args[0] == "selfplay")
        {
            if (args.size() < 4)
            {
                std::cerr << "usage: play selfplay <games> <depthA> <depthB>\n";
                return 1;
            }
            return selfplay(std::stoi(std::string(args[1])), std::stoi(std::string(args[2])),
                            std::stoi(std::string(args[3])));
        }

        Color human = Color::White;
        int time_ms = 2000;
        std::string_view fen = START_FEN;
        for (std::size_t i = 0; i < args.size(); ++i)
        {
            if (args[i] == "--black")
                human = Color::Black;
            else if (args[i] == "--time" && i + 1 < args.size())
                time_ms = static_cast<int>(std::stod(std::string(args[++i])) * 1000);
            else if (args[i] == "--fen" && i + 1 < args.size())
                fen = args[++i];
            else
            {
                std::cerr << "unknown option: " << args[i] << "\n";
                return 1;
            }
        }
        return play(human, time_ms, fen);
    }
    catch (const std::exception &e) // std::stoi on a non-number, a bad FEN given to perft
    {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
}
