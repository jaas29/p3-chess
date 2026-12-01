#pragma once
#include <optional>
#include <string>
#include <string_view>

#include "chess/movegen.h"

namespace chess
{
    // 28 -> "e4"
    inline std::string square_name(int sq)
    {
        std::string s;
        s += static_cast<char>('a' + sq % 8); // file
        s += static_cast<char>('1' + sq / 8); // rank
        return s;
    }
    // e2e4, or a7a8q for a promotion
    inline std::string move_to_string(const Move &m)
    {
        std::string s = square_name(m.from) + square_name(m.to);
        if (m.promotion != Piece::No_piece)
            s += "pnbrqk"[static_cast<int>(m.promotion) % 6];
        return s;
    }
    // the legal move whose text matches, or nothing if it's illegal
    inline std::optional<Move> parse_move(Board &b, std::string_view text)
    {
        for (const Move &m : generate_legal_moves(b))
        {
            if (move_to_string(m) == text)
                return m;
        }
        return std::nullopt;
    }
}
