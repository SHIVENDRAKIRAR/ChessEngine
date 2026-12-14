#include "movegen.hpp"
#include <iostream>

void print_bitboard(Bitboard mask) {
    for (int rank = 7; rank >= 0; --rank) {
        std::cout << rank + 1;
        for (int file = 0; file < 8; ++file) {
            std::cout << ' ' << ((mask & square_mask(file, rank)) ? '1' : '.');
        }
        std::cout << '\n';
    }
    std::cout << "  a b c d e f g h\n";
}

int main(int argc, char* argv[]) {
    const bool list_moves = argc > 1 && std::string_view(argv[1]) == "--moves";
    if (list_moves) {
        --argc;
        ++argv;
    }
    Position position;
    if (argc == 3 && std::string_view(argv[1]) == "--fen") {
        const auto parsed = parse_fen(argv[2]);
        if (!parsed) {
            std::cerr << "Invalid FEN.\n";
            return 1;
        }
        position = *parsed;
    } else if (argc > 1) {
        if (argc != 2 || list_moves) {
            std::cerr << "Usage: chess [--moves] [--fen \"position\"] or chess [square | --fen \"position\"]\n";
            return 1;
        }
        const auto from = parse_square(argv[1]);
        if (!from) {
            std::cerr << "Expected a square from a1 to h8.\n";
            return 1;
        }
        print_bitboard(knight_attacks(*from));
        return 0;
    } else {
        position = Position::starting();
    }
    if (list_moves) {
        for (const Move& move : legal_moves(position)) {
            std::cout << char('a' + move.from % 8) << char('1' + move.from / 8)
                      << char('a' + move.to % 8) << char('1' + move.to / 8);
            if (move.promotion != Promotion::None) std::cout << promotion_symbol(move.promotion);
            std::cout << '\n';
        }
        return 0;
    }
    for (int rank = 7; rank >= 0; --rank) {
        std::cout << rank + 1;
        for (int file = 0; file < 8; ++file) {
            std::cout << ' ' << position.piece_at(file, rank);
        }
        std::cout << '\n';
    }
    std::cout << "  a b c d e f g h\n";
}
