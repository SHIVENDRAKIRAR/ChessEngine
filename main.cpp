#include <array>
#include <cstdint>
#include <iostream>
#include <string_view>

using Bitboard = std::uint64_t;

constexpr int square(int file, int rank) {
    return rank * 8 + file;
}

constexpr Bitboard square_mask(int file, int rank) {
    return Bitboard{1} << square(file, rank);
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

int main() {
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
