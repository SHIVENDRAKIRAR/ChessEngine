#include <array>
#include <cstdint>
#include <iostream>
#include <optional>
#include <string_view>
#include <utility>

using Bitboard = std::uint64_t;

constexpr int square(int file, int rank) {
    return rank * 8 + file;
}

constexpr Bitboard square_mask(int file, int rank) {
    return Bitboard{1} << square(file, rank);
}

std::optional<int> parse_square(std::string_view name) {
    if (name.size() != 2 || name[0] < 'a' || name[0] > 'h' ||
        name[1] < '1' || name[1] > '8') {
        return std::nullopt;
    }
    return square(name[0] - 'a', name[1] - '1');
}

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

struct Position {
    // One bitboard for each piece type and color, in symbol order.
    static constexpr std::string_view symbols = "PNBRQKpnbrqk";
    std::array<Bitboard, symbols.size()> pieces{};

    static Position starting() {
        Position position;
        constexpr std::string_view white_back_rank = "RNBQKBNR";
        constexpr std::string_view black_back_rank = "rnbqkbnr";

        for (int file = 0; file < 8; ++file) {
            position.pieces[symbols.find(white_back_rank[file])] |= square_mask(file, 0);
            position.pieces[symbols.find('P')] |= square_mask(file, 1);
            position.pieces[symbols.find('p')] |= square_mask(file, 6);
            position.pieces[symbols.find(black_back_rank[file])] |= square_mask(file, 7);
        }
        return position;
    }

    char piece_at(int file, int rank) const {
        const Bitboard mask = square_mask(file, rank);
        for (std::size_t piece = 0; piece < pieces.size(); ++piece) {
            if (pieces[piece] & mask) {
                return symbols[piece];
            }
        }
        return '.';
    }
};

Bitboard knight_attacks(int file, int rank) {
    Bitboard attacks = 0;

    constexpr std::array<std::pair<int, int>, 8> knight_moves = {
        std::pair{-2, -1}, std::pair{-2, 1}, std::pair{-1, -2}, std::pair{-1, 2},
        std::pair{1, -2}, std::pair{1, 2}, std::pair{2, -1}, std::pair{2, 1}
    };
    for (const auto& [df, dr] : knight_moves) {
        int new_file = file + df;
        int new_rank = rank + dr;
        if (new_file >= 0 && new_file < 8 && new_rank >= 0 && new_rank < 8) {
            attacks |= square_mask(new_file, new_rank);
        }
    }
    return attacks;
}

int main(int argc, char* argv[]) {
    if (argc > 1) {
        if (argc != 2) {
            std::cerr << "Usage: chess [square]\n";
            return 1;
        }
        const auto from = parse_square(argv[1]);
        if (!from) {
            std::cerr << "Expected a square from a1 to h8.\n";
            return 1;
        }
        print_bitboard(knight_attacks(*from % 8, *from / 8));
        return 0;
    }

    const Position position = Position::starting();
    for (int rank = 7; rank >= 0; --rank) {
        std::cout << rank + 1;
        for (int file = 0; file < 8; ++file) {
            std::cout << ' ' << position.piece_at(file, rank);
        }
        std::cout << '\n';
    }
    std::cout << "  a b c d e f g h\n";
}
