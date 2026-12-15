#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

using Bitboard = std::uint64_t;

constexpr int square(int file, int rank) {
    return rank * 8 + file;
}

constexpr Bitboard square_mask(int file, int rank) {
    return Bitboard{1} << square(file, rank);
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

struct Position;
std::uint64_t recompute_key(const Position& position);

struct Position {
    // One bitboard for each piece type and color, in symbol order.
    static constexpr std::string_view symbols = "PNBRQKpnbrqk";
    std::array<Bitboard, symbols.size()> pieces{};

    Color turn = Color::White;
    unsigned castling = 0;
    std::optional<int> en_passant;
    unsigned halfmove_clock = 0;
    unsigned fullmove_number = 1;
    std::uint64_t key = 0;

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
        position.key = recompute_key(position);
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

std::optional<int> parse_square(std::string_view name);
std::optional<Position> parse_fen(const std::string& fen);

struct Undo {
    char moving_piece;
    char captured_piece;
    int captured_square;
    unsigned castling;
    std::optional<int> en_passant;
    unsigned halfmove_clock;
    unsigned fullmove_number;
    std::uint64_t previous_key;
};

constexpr char promotion_symbol(Promotion promotion) {
    return " nbrq"[static_cast<int>(promotion)];
}

// Apply generated moves and undo them in reverse order.
Undo make_move(Position& position, Move move);
void unmake_move(Position& position, Move move, const Undo& undo);
