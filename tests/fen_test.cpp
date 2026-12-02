#include <cassert>
#include <stdexcept>
#include <string>

#include "chess/board.h"

using namespace chess;

// true if parse_fen rejects the FEN and the reason contains `word`
static bool rejects(const char *fen, const char *word)
{
    std::string error;
    return !Board::parse_fen(fen, error).has_value() && error.find(word) != std::string::npos;
}

int main()
{
    // good FENs parse, move counters are optional
    std::string error;
    assert(Board::parse_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", error).has_value());
    assert(Board::parse_fen("4k3/8/8/8/8/8/8/4K3 b - -", error).has_value());
    // each kind of mistake names itself
    assert(rejects("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP w KQkq - 0 1", "8 ranks"));
    assert(rejects("rnbqkbnr/ppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", "rank 7 has 7 squares"));
    assert(rejects("rnbqkbnr/pppppppp/8p/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", "more than 8 squares"));
    assert(rejects("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNX w KQkq - 0 1", "unknown piece letter 'X'"));
    assert(rejects("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR x KQkq - 0 1", "side to move"));
    assert(rejects("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkz - 0 1", "castling letter 'z'"));
    assert(rejects("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq e4 0 1", "en passant"));
    assert(rejects("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w", "4 fields"));
    assert(rejects("P3k3/8/8/8/8/8/8/4K3 w - - 0 1", "pawn on rank 1 or 8"));
    // from_fen throws instead of returning nothing
    bool threw = false;
    try
    {
        (void)Board::from_fen("not a fen");
    }
    catch (const std::invalid_argument &)
    {
        threw = true;
    }
    assert(threw);
    // syntax fine, position not playable
    assert(Board::from_fen("8/8/8/8/8/8/8/8 w - - 0 1").position_problem().has_value());
    assert(Board::from_fen("4k3/8/8/8/8/8/8/4K3 w K - 0 1").position_problem().has_value());
    assert(!Board::from_fen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1").position_problem().has_value());
}
