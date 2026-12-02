#pragma once
#include <array>
#include <bit>
#include <cstdint>

#include "chess/board.h"

namespace chess
{
    // One random 64-bit number per (piece, square), plus side, castling and en passant.
    // A position's hash is the XOR of the numbers for everything in it, so two boards with
    // the same pieces, side, rights and ep square always get the same 64-bit fingerprint.
    struct ZobristKeys
    {
        std::array<std::array<std::uint64_t, 64>, 12> piece{};
        std::uint64_t black_to_move = 0;
        std::array<std::uint64_t, 16> castling{}; // one per combination of the 4 rights
        std::array<std::uint64_t, 8> ep_file{};
    };

    // splitmix64: a tiny, well-known random generator; a fixed seed makes the keys the same every run
    constexpr std::uint64_t splitmix64(std::uint64_t &state)
    {
        state += 0x9E3779B97F4A7C15ULL;
        std::uint64_t z = state;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }

    constexpr ZobristKeys make_zobrist_keys()
    {
        ZobristKeys k;
        std::uint64_t state = 2026;
        for (auto &sheet : k.piece)
            for (auto &key : sheet)
                key = splitmix64(state);
        k.black_to_move = splitmix64(state);
        for (auto &key : k.castling)
            key = splitmix64(state);
        for (auto &key : k.ep_file)
            key = splitmix64(state);
        return k;
    }

    // computed by the compiler, baked into the program: no start-up cost, no global constructor
    inline constexpr ZobristKeys ZOBRIST = make_zobrist_keys();

    // the hash from scratch: about 32 XORs, cheap next to generating the legal moves
    inline std::uint64_t zobrist_hash(const Board &b)
    {
        std::uint64_t h = 0;
        for (int i = 0; i < 12; ++i)
        {
            Bitboard sheet = b.pieces[i];
            while (sheet != 0)
            {
                h ^= ZOBRIST.piece[i][std::countr_zero(sheet)];
                sheet &= sheet - 1;
            }
        }
        if (b.side_to_move == Color::Black)
            h ^= ZOBRIST.black_to_move;
        h ^= ZOBRIST.castling[b.castling];
        if (b.ep_square != -1)
            h ^= ZOBRIST.ep_file[b.ep_square % 8];
        return h;
    }
}
