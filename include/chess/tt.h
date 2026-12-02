#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

#include "chess/move.h"

namespace chess
{
    // what a stored score means, because alpha-beta often only learns a limit
    enum class Bound : std::uint8_t
    {
        Exact, // the real score
        Lower, // a cutoff happened: the real score is at least this
        Upper, // nothing beat alpha: the real score is at most this
    };

    struct TTEntry
    {
        std::uint64_t key = 0; // full hash, to tell apart two positions landing in the same slot
        int score = 0;
        int depth = -1; // -1 = empty slot
        Bound bound = Bound::Exact;
        Move best{};
    };

    // Transposition table: a fixed-size hash table from position hash to what we learned there.
    // std::vector owns the memory (RAII), so there is no new/delete anywhere.
    class TranspositionTable
    {
    public:
        // size must be a power of two so `key & mask` picks a slot (a fast `% size`)
        explicit TranspositionTable(std::size_t size = std::size_t{1} << 18) : table_(size), mask_(size - 1) {}

        // the entry for this exact position, or nullptr if the slot holds something else
        const TTEntry *probe(std::uint64_t key) const
        {
            const TTEntry &e = table_[key & mask_];
            if (e.depth >= 0 && e.key == key)
                return &e;
            return nullptr;
        }

        // replace when it is a different position, or the same one searched at least as deep
        void store(std::uint64_t key, int depth, int score, Bound bound, const Move &best)
        {
            TTEntry &e = table_[key & mask_];
            if (e.key != key || depth >= e.depth)
                e = TTEntry{key, score, depth, bound, best};
        }

        void clear()
        {
            for (TTEntry &e : table_)
                e = TTEntry{};
        }

        std::size_t size() const { return table_.size(); }

    private:
        std::vector<TTEntry> table_;
        std::size_t mask_;
    };
}
