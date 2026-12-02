# p3-chess

A chess engine I wrote from scratch in C++20: bitboard move generation verified against published
perft numbers, an alpha-beta search with quiescence, move ordering and a transposition table, and a
terminal program to play against it.

No chess or graphics libraries. Only the C++ standard library.

## Why this exists

This is the third and last project of my for-credit C++ tutorial, Fall 2026. I came into the
semester never having written a line of C or C++, and the tutorial was built around three
from-scratch projects, each one harder than the last:

1. **A container library**: my own `vector` and `unordered_map`, run clean under AddressSanitizer
   and UBSan. That's where I learned what memory actually is.
2. **A ray tracer**, then made faster with a BVH, multithreading and a custom allocator, with a
   measurement for every change.
3. **This chess engine** (weeks 11 to 16). The goal: a move generator that matches published perft
   numbers exactly, then a search good enough to play a live game against.

I built it one rule at a time, and each commit adds one capability plus the number that proves it:
make/unmake, then perft, then the legal-move filter, then en passant, promotion and castling, then
the evaluation and the search. The git log reads as the story of the project.

Thanks to Professor Roy for supervising the tutorial.

## Build and run

Needs CMake 3.28+ and a C++20 compiler (developed with Apple clang 17).

```sh
cmake --preset dev     && cmake --build --preset dev       # tests, with UBSan
cmake --preset asan    && cmake --build --preset asan      # tests, with ASan + UBSan
cmake --preset release && cmake --build --preset release --target play   # fast build for playing and benchmarks
```

Run the tests (the same list CI runs on every push):

```sh
for t in bitboard board attacks move movegen makemove perft eval search notation fen zobrist; do
  ./build/dev/${t}_test || break
done
```

Play:

```sh
./build/release/play                    # you are white, the engine thinks 2 s per move
./build/release/play --black --time 5   # you are black, 5 s per move
./build/release/play --fen "<FEN>"      # start from any position
```

Type moves as `e2e4`, castle as `e1g1`, promote as `a7a8q`, stop with `quit`.
After each move the engine prints its depth, score, nodes and time.

Measure:

```sh
./build/release/play perft 6                    # count positions from the start, timed
./build/release/play perft 5 "<FEN>"            # from any position
./build/release/play bench                      # search speed table
./build/release/play selfplay 20 5 4            # strength: depth 5 vs depth 4, 20 games
```

## 1. Correctness: perft

`perft(depth)` counts every position reachable in exactly `depth` moves. The published numbers
come from the Chess Programming Wiki's perft results page. A single wrong rule (en passant,
castling through check, a missed promotion piece) changes the count, so matching them at depth is
strong evidence the move generator is right.

| Position                                   | Depth |    Expected | This engine | Time (release) |
| ------------------------------------------ | ----: | ----------: | ----------: | -------------: |
| Start position                             |     6 | 119,060,324 | 119,060,324 |          6.8 s |
| Kiwipete (castling, pins, ep, promotions)  |     5 | 193,690,690 | 193,690,690 |          9.1 s |
| Position 3 (en passant edge cases, checks) |     6 |  11,030,083 |  11,030,083 |          0.9 s |
| Promotion position                         |     5 |   3,605,103 |   3,605,103 |          0.3 s |

FENs: Kiwipete `r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1`,
Position 3 `8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1`,
promotion `n1n5/PPPk4/8/8/8/8/4Kppp/5N1N b - - 0 1`.

CI runs smaller depths of all four (start d5, Position 3 d4, promotion d4, Kiwipete d3) on every
push, under UBSan. The deep runs above are done by hand in the release build.
Perft speed is about 13-21 million positions per second.

## 2. Search speed

`./build/release/play bench`: the same four positions (start, an Italian Game middlegame,
Kiwipete, Position 3), total over all four. Apple M3 Pro, release build, single thread.

| Search                           | Depth |      Nodes | Time (ms) | Nodes/sec |
| -------------------------------- | ----: | ---------: | --------: | --------: |
| plain alpha-beta                 |     4 | 20,601,265 |    19,447 |    1.06 M |
| + move ordering                  |     4 |     90,499 |        62 |    1.47 M |
| + ordering + transposition table |     4 |     63,621 |        41 |    1.55 M |
| + move ordering                  |     6 |  2,603,481 |     1,538 |    1.69 M |
| + ordering + transposition table |     6 |  1,255,821 |       766 |    1.64 M |

What the table shows:

- **Move ordering is the biggest win: 228x fewer nodes at depth 4.** Alpha-beta only cuts a branch
  after it has seen a move good enough to refute it; trying captures of big pieces first
  (MVV-LVA), the transposition table's remembered best move, and killer moves means the refutation
  is usually the first move tried. Almost all of the difference comes from Kiwipete, a position full
  of captures (20 million nodes without ordering).
- **The transposition table halves the work at depth 6** (2.6 M nodes down to 1.26 M). The same
  position is reached through different move orders (Nf3 then Nc3, or Nc3 then Nf3); the table
  remembers what was learned the first time. It matters more the deeper the search.
- Quiescence always orders its captures. With no ordering there at all, Kiwipete did not finish
  depth 2 in a minute; that is why the "plain" row still orders quiescence captures.
- Nodes per second barely change. The gains come from searching fewer positions, not from
  searching each one faster.

With a 1 second limit the engine reaches depth 6-7 in the opening.

## 3. Playing strength

`./build/release/play selfplay <games> <depthA> <depthB>`: two copies of the engine play each other
from 10 different openings, each opening twice with colours swapped. Games end by checkmate,
stalemate, threefold repetition, the 50-move rule, insufficient material, or a 400-ply cap.

| Match              | Games | Wins / losses / draws |     Score |
| ------------------ | ----: | --------------------: | --------: |
| depth 4 vs depth 2 |    10 |             9 / 0 / 1 |  9.5 / 10 |
| depth 4 vs depth 3 |    20 |            13 / 3 / 4 | 15.0 / 20 |
| depth 5 vs depth 4 |    20 |            10 / 3 / 7 | 13.5 / 20 |

Searching deeper wins consistently, which is what a correct search should show. Before the check
extension was added, depth 4 scored only 7/10 against depth 2: a mate one ply past the horizon
was invisible to it (see the design notes).

Against people: it finds short tactics (forks, a free piece, mates in a few moves) and punishes
undefended pieces. It is weak at long-term planning and endgames, see the limitations below.

## How it works

| File                  | What it does                                                                                                                      |
| --------------------- | --------------------------------------------------------------------------------------------------------------------------------- |
| `bitboard.h`          | A `Bitboard` is a `uint64_t`, one bit per square, `square = rank * 8 + file`                                                      |
| `board.h`             | 12 bitboards (one per piece type and colour), side to move, castling rights, en passant square; FEN parsing with error messages   |
| `attacks.h`           | Which squares each piece attacks, by shifts and masks; sliders walk rays until blocked                                            |
| `move.h`, `movegen.h` | Pseudo-legal moves for every piece and every special rule; a legal filter (make the move, is our king attacked?, unmake)          |
| `makemove.h`          | `make_move` returns an `Undo` (captured piece, old castling rights, old ep square); `unmake_move` restores the board exactly      |
| `perft.h`             | The recursive position counter                                                                                                    |
| `eval.h`              | Material + piece-square tables, from the side to move's view                                                                      |
| `zobrist.h`, `tt.h`   | 64-bit position hashing and the transposition table                                                                               |
| `search.h`            | `Searcher`: iterative deepening, negamax alpha-beta, quiescence, check extension, move ordering, repetition detection, time limit |
| `notation.h`          | `e2e4` text to and from moves                                                                                                     |
| `src/main.cpp`        | The `play` program: game loop, bench, perft, selfplay                                                                             |

## Design decisions

- **Bitboards** instead of an 8x8 array: a whole set of squares is one integer, so "all squares a
  knight attacks that are not my own pieces" is one AND, and counting pieces is one `popcount`.
- **Make/unmake instead of copying the board.** One `Board` is changed in place and restored, with
  only what cannot be recomputed saved in `Undo`. `side_to_move` is not saved because flipping it
  again restores it. A round-trip test checks `board == before` after every kind of move, using a
  defaulted `operator==`.
- **Legal moves by "make, test, unmake"**: simple and obviously correct, at the cost of speed. A
  faster engine would compute pins and check evasions directly. Perft at depth 6 still runs in
  under 7 seconds.
- **Negamax**: the evaluation is always from the side to move's view, so one function serves both
  players: my score is minus the opponent's best score.
- **Quiescence search** fixes the horizon effect: at depth 0 the search keeps playing captures
  until the position is quiet, with a "stand pat" option so no side is forced to capture.
- **Check extension**: when the side to move is in check, search one ply deeper. Checks are
  forcing, and without it a mate one ply past the horizon is invisible (this was measured, see
  the strength section).
- **Iterative deepening with a time limit**: search depth 1, 2, 3... and when the clock runs out
  play the best move of the last finished depth. Each depth costs several times the previous ones
  combined, so the repeats are cheap, and the previous best move searched first makes the next
  depth faster.
- **Transposition table**: a fixed-size `std::vector<TTEntry>` indexed by `hash & (size - 1)`.
  Each entry stores whether its score is exact or only a lower or upper bound, because alpha-beta
  often learns only a limit. Mate scores are converted to "mate from this node" when stored, so
  the same entry is right wherever the position comes up again.
- **Zobrist hashing**: a random 64-bit key per piece-square pair plus side, castling and en passant
  file, XORed together. The keys are generated by the compiler (`constexpr`) from a fixed seed, so
  they are the same every run and cost nothing at start-up. The hash is computed from scratch at
  each node (about 32 XORs); updating it incrementally in `make_move` would be faster.
- **Repetition**: the search keeps the hashes of the path from the game start; reaching a position
  already on the path scores 0 (a draw). A losing engine uses this to escape, a winning one avoids it.
- **No raw `new`/`delete`.** The transposition table and move lists are `std::vector`s; everything
  is freed automatically (RAII). Search state lives in a `Searcher` object, not in globals.
- **Errors**: `Board::parse_fen` returns `std::optional<Board>` and fills an error message (for
  input from the user); `Board::from_fen` throws `std::invalid_argument` (for FENs written in the
  code, where a bad one is a programming mistake). `position_problem()` rejects playable-looking
  FENs that are not, such as a missing king or a castling right without its rook.

## Sources

- Perft numbers: Chess Programming Wiki, "Perft Results".
- Piece-square tables: Tomasz Michniewski, "Simplified Evaluation Function", Chess Programming Wiki.
