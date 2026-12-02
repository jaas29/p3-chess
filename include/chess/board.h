#pragma once
#include <array>
#include <bit>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "chess/bitboard.h"
namespace chess
{

    enum class Piece
    {
        W_pawn,
        W_knight,
        W_bishop,
        W_rook,
        W_queen,
        W_king,
        B_pawn,
        B_knight,
        B_bishop,
        B_rook,
        B_queen,
        B_king,
        Count,
        No_piece
    };
    enum class Color
    {
        White,
        Black,
    };

    constexpr int CASTLE_WK = 1;
    constexpr int CASTLE_WQ = 2;
    constexpr int CASTLE_BK = 4;
    constexpr int CASTLE_BQ = 8;

    struct Board
    {
        // 12 sheets, one per piece. {}makes every sheet 0 = no holes = emptyboard
        std::array<Bitboard, static_cast<int>(Piece::Count)> pieces{};
        int castling = 0;
        int ep_square = -1;
        Color side_to_move = Color::White;
        bool operator==(const Board &) const = default; // compare every member

        // put piece p on square sq. Uses place_piece form bitboard.h
        void place(Piece p, int sq)
        {
            const int i = static_cast<int>(p);      // enum -> index
            pieces[i] = place_piece(pieces[i], sq); // plae_piece return a NEW value; store it
        }
        void remove(Piece p, int sq)
        {
            const int i = static_cast<int>(p);
            pieces[i] = remove_piece(pieces[i], sq);
        }
        // every square holding a piece of color c: the 6 sheets of c OR'd together
        Bitboard color_pieces(Color c) const
        {
            int start = 0;
            if (c == Color::Black)
            {
                start = 6;
            }
            Bitboard result = 0;
            for (int i = start; i < start + 6; i++)
            {
                result |= pieces[i];
            }
            return result;
        }

        Piece piece_at(int sq) const
        {
            for (int i = 0; i < static_cast<int>(Piece::Count); i++)
            {
                if (has_piece(pieces[i], sq))
                {
                    return static_cast<Piece>(i);
                }
            }
            return Piece::No_piece;
        }
        static char piece_char(Piece p)
        {
            if (p == Piece::No_piece)
            {
                return '.';
            }
            return "PNBRQKpnbrqk"[static_cast<int>(p)];
        }

        //'N' -> Piece::W_Knight. Anything that isn't a piece letter -> No piece
        static Piece piece_from_char(char c)
        {
            const std::string_view letters = "PNBRQKpnbrqk";
            const auto i = letters.find(c);
            if (i == std::string_view::npos)
            {
                return Piece::No_piece;
            }
            return static_cast<Piece>(i);
        }

        // reads a FEN; on a bad one returns nothing and writes the reason into `error`
        static std::optional<Board> parse_fen(std::string_view fen, std::string &error)
        {
            // split on spaces: pieces, side, castling, en passant (move counters are optional)
            std::vector<std::string_view> fields;
            std::size_t start = 0;
            while (start < fen.size())
            {
                if (fen[start] == ' ')
                {
                    ++start;
                    continue;
                }
                std::size_t end = fen.find(' ', start);
                if (end == std::string_view::npos)
                    end = fen.size();
                fields.push_back(fen.substr(start, end - start));
                start = end;
            }
            if (fields.size() < 4)
            {
                error = "need at least 4 fields (pieces side castling en-passant), got " + std::to_string(fields.size());
                return std::nullopt;
            }

            // field 1: pieces, rank 8 first, digits are runs of empty squares
            Board b;
            int rank = 7;
            int file = 0;
            for (char c : fields[0])
            {
                if (c == '/')
                {
                    if (file != 8)
                    {
                        error = "rank " + std::to_string(rank + 1) + " has " + std::to_string(file) + " squares, needs 8";
                        return std::nullopt;
                    }
                    if (rank == 0)
                    {
                        error = "more than 8 ranks";
                        return std::nullopt;
                    }
                    --rank;
                    file = 0;
                }
                else if (c >= '1' && c <= '8')
                {
                    file += c - '0';
                    if (file > 8)
                    {
                        error = "rank " + std::to_string(rank + 1) + " has more than 8 squares";
                        return std::nullopt;
                    }
                }
                else
                {
                    const Piece p = piece_from_char(c);
                    if (p == Piece::No_piece)
                    {
                        error = std::string("unknown piece letter '") + c + "'";
                        return std::nullopt;
                    }
                    if (file > 7)
                    {
                        error = "rank " + std::to_string(rank + 1) + " has more than 8 squares";
                        return std::nullopt;
                    }
                    if ((p == Piece::W_pawn || p == Piece::B_pawn) && (rank == 0 || rank == 7))
                    {
                        error = "pawn on rank 1 or 8";
                        return std::nullopt;
                    }
                    b.place(p, rank * 8 + file);
                    ++file;
                }
            }
            if (rank != 0 || file != 8)
            {
                error = "the board needs 8 ranks of 8 squares";
                return std::nullopt;
            }
            // field 2: side to move
            if (fields[1] == "b")
                b.side_to_move = Color::Black;
            else if (fields[1] != "w")
            {
                error = "side to move must be w or b";
                return std::nullopt;
            }

            // field 3: castling rights
            if (fields[2] != "-")
            {
                for (char c : fields[2])
                {
                    if (c == 'K')
                        b.castling |= CASTLE_WK;
                    else if (c == 'Q')
                        b.castling |= CASTLE_WQ;
                    else if (c == 'k')
                        b.castling |= CASTLE_BK;
                    else if (c == 'q')
                        b.castling |= CASTLE_BQ;
                    else
                    {
                        error = std::string("unknown castling letter '") + c + "'";
                        return std::nullopt;
                    }
                }
            }
            // field 4: en passant square, only ever on rank 3 or 6
            const std::string_view ep = fields[3];
            if (ep != "-")
            {
                if (ep.size() != 2 || ep[0] < 'a' || ep[0] > 'h' || (ep[1] != '3' && ep[1] != '6'))
                {
                    error = "en passant square must be - or a square on rank 3 or 6";
                    return std::nullopt;
                }
                b.ep_square = (ep[1] - '1') * 8 + (ep[0] - 'a');
            }
            return b;
        }

        // for FENs we trust (tests, the start position): a bad one throws with the reason
        static Board from_fen(std::string_view fen)
        {
            std::string error;
            const std::optional<Board> b = parse_fen(fen, error);
            if (!b)
                throw std::invalid_argument("bad FEN: " + error);
            return *b;
        }
        // FEN syntax can be fine and the position still unplayable (tests use half-empty boards,
        // so parse_fen allows them); the play loop checks this before starting a game
        std::optional<std::string> position_problem() const
        {
            if (std::popcount(pieces[static_cast<int>(Piece::W_king)]) != 1 ||
                std::popcount(pieces[static_cast<int>(Piece::B_king)]) != 1)
                return "each side needs exactly one king";
            const bool wk_home = piece_at(4) == Piece::W_king;
            const bool bk_home = piece_at(60) == Piece::B_king;
            if (((castling & CASTLE_WK) && !(wk_home && piece_at(7) == Piece::W_rook)) ||
                ((castling & CASTLE_WQ) && !(wk_home && piece_at(0) == Piece::W_rook)) ||
                ((castling & CASTLE_BK) && !(bk_home && piece_at(63) == Piece::B_rook)) ||
                ((castling & CASTLE_BQ) && !(bk_home && piece_at(56) == Piece::B_rook)))
                return "castling right without the king and rook on their home squares";
            return std::nullopt;
        }

        void print() const
        {
            for (int rank = 7; rank >= 0; rank--)
            {
                std::cout << rank + 1 << "  ";
                for (int file = 0; file < 8; file++)
                {
                    int sq = rank * 8 + file;
                    std::cout << piece_char(piece_at(sq)) << " ";
                }
                std::cout << '\n';
            }
            std::cout << "   a b c d e f g h\n";
        }
    };
}
