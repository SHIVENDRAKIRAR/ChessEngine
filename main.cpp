#include <array>
#include <charconv>
#include <sstream>
#include <string>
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

enum class Color { White, Black };
enum class Promotion { None, Knight, Bishop, Rook, Queen };
enum class MoveKind { Normal, DoublePush, EnPassant, Castle };

struct Move {
    int from;
    int to;
    Promotion promotion = Promotion::None;
    MoveKind kind = MoveKind::Normal;
};

enum CastlingRight { WhiteKingSide = 1, WhiteQueenSide = 2,
                     BlackKingSide = 4, BlackQueenSide = 8 };

struct Position {
    // One bitboard for each piece type and color, in symbol order.
    static constexpr std::string_view symbols = "PNBRQKpnbrqk";
    std::array<Bitboard, symbols.size()> pieces{};

    Color turn = Color::White;
    unsigned castling = 0;
    std::optional<int> en_passant;
    unsigned halfmove_clock = 0;
    unsigned fullmove_number = 1;

    Bitboard occupancy(Color side) const {
        const int first = side == Color::White ? 0 : 6;
        Bitboard result = 0;
        for (int i = first; i < first + 6; ++i) result |= pieces[i];
        return result;
    }

    static Position starting() {
        Position position;
        position.castling = WhiteKingSide | WhiteQueenSide | BlackKingSide | BlackQueenSide;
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

bool parse_counter(std::string_view field, unsigned& value) {
    const char* end = field.data() + field.size();
    const auto result = std::from_chars(field.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end;
}

std::optional<Position> parse_fen(const std::string& fen) {
    std::istringstream input(fen);
    std::string board, turn, rights, target, halfmove, fullmove, extra;
    if (!(input >> board >> turn >> rights >> target >> halfmove >> fullmove) || input >> extra)
        return std::nullopt;

    Position position;
    int rank = 7;
    int file = 0;
    bool previous_digit = false;
    for (char c : board) {
        if (c == '/') {
            if (file != 8 || rank == 0) return std::nullopt;
            --rank;
            file = 0;
        } else if (c >= '1' && c <= '8') {
            file += c - '0';
            if (previous_digit || file > 8) return std::nullopt;
        } else {
            const auto piece = Position::symbols.find(c);
            if (piece == std::string_view::npos || file >= 8) return std::nullopt;
            position.pieces[piece] |= square_mask(file, rank);
            ++file;
        }
        previous_digit = c >= '1' && c <= '8';
    }
    if (rank != 0 || file != 8) return std::nullopt;
    if (turn == "b") position.turn = Color::Black;
    else if (turn != "w") return std::nullopt;

    constexpr std::string_view flags = "KQkq";
    if (rights != "-") {
        for (char c : rights) {
            const auto index = flags.find(c);
            if (index == std::string_view::npos) return std::nullopt;
            const unsigned bit = 1u << index;
            if (position.castling & bit) return std::nullopt;
            position.castling |= bit;
        }
    }
    if (target != "-") {
        position.en_passant = parse_square(target);
        const char expected_rank = position.turn == Color::White ? '6' : '3';
        if (!position.en_passant || target[1] != expected_rank) return std::nullopt;
    }
    if (!parse_counter(halfmove, position.halfmove_clock) ||
        !parse_counter(fullmove, position.fullmove_number) || position.fullmove_number == 0)
        return std::nullopt;
    return position;
}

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
    Position position;
    if (argc == 3 && std::string_view(argv[1]) == "--fen") {
        const auto parsed = parse_fen(argv[2]);
        if (!parsed) {
            std::cerr << "Invalid FEN.\n";
            return 1;
        }
        position = *parsed;
    } else if (argc > 1) {
        if (argc != 2) {
            std::cerr << "Usage: chess [square | --fen \"position\"]\n";
            return 1;
        }
        const auto from = parse_square(argv[1]);
        if (!from) {
            std::cerr << "Expected a square from a1 to h8.\n";
            return 1;
        }
        print_bitboard(knight_attacks(*from % 8, *from / 8));
        return 0;
    } else {
        position = Position::starting();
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
