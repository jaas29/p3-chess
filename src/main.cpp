#include <iostream>
#include <string>

#include "chess/notation.h"
#include "chess/search.h"

using namespace chess;

int main(int argc, char **argv)
{
    int depth = 4;
    if (argc > 1)
        depth = std::stoi(argv[1]); // ./build/dev/play 5 searches deeper

    Board b = Board::from_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    std::cout << "You are white. Type moves like e2e4 (e7e8q to promote, e1g1 to castle), quit to stop.\n";

    while (true)
    {
        b.print();
        if (in_check(b))
            std::cout << "check!\n";
        if (generate_legal_moves(b).empty())
        {
            if (in_check(b))
                std::cout << "Checkmate.\n";
            else
                std::cout << "Stalemate.\n";
            break;
        }
        if (b.side_to_move == Color::White)
        {
            std::cout << "your move: ";
            std::string text;
            if (!(std::cin >> text) || text == "quit")
                break;
            const std::optional<Move> m = parse_move(b, text);
            if (!m)
            {
                std::cout << "illegal move, try again\n";
                continue;
            }
            make_move(b, *m);
        }
        else
        {
            const Move m = find_best_move(b, depth);
            std::cout << "engine plays: " << move_to_string(m) << "\n";
            make_move(b, m);
        }
    }
}
