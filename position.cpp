#include "position.hpp"
#include <charconv>
#include <sstream>

std::optional<int> parse_square(std::string_view name) {
    if (name.size() != 2 || name[0] < 'a' || name[0] > 'h' ||
        name[1] < '1' || name[1] > '8') {
        return std::nullopt;
    }
    return square(name[0] - 'a', name[1] - '1');
}

static bool parse_counter(std::string_view field, unsigned& value) {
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

namespace {
unsigned rights_lost(char piece, int location) {
    switch (piece) {
        case 'K': return WhiteKingSide | WhiteQueenSide;
        case 'k': return BlackKingSide | BlackQueenSide;
        case 'R':
            if (location == square(0, 0)) return WhiteQueenSide;
            if (location == square(7, 0)) return WhiteKingSide;
            break;
        case 'r':
            if (location == square(0, 7)) return BlackQueenSide;
            if (location == square(7, 7)) return BlackKingSide;
            break;
    }
    return 0;
}
Color opposite(Color side) {
    return side == Color::White ? Color::Black : Color::White;
}

char arrival_piece(char moving, Promotion promotion) {
    if (promotion == Promotion::None) return moving;
    const char symbol = promotion_symbol(promotion);
    return moving == 'P' ? static_cast<char>(symbol - 'a' + 'A') : symbol;
}

void toggle_castling_rook(Position& pos, Move move, char king) {
    const int rank = move.from / 8;
    const bool kingside = move.to > move.from;
    pos.pieces[Position::symbols.find(king == 'K' ? 'R' : 'r')] ^=
        square_mask(kingside ? 7 : 0, rank) | square_mask(kingside ? 5 : 3, rank);
}
}

Undo make_move(Position& pos, Move move) {
    const char moving = pos.piece_at(move.from % 8, move.from / 8);
    const int capture_square = move.kind == MoveKind::EnPassant
        ? square(move.to % 8, move.from / 8) : move.to;
    const char captured = pos.piece_at(capture_square % 8, capture_square / 8);
    const Undo undo{moving, captured, capture_square, pos.castling, pos.en_passant,
                    pos.halfmove_clock, pos.fullmove_number};
    auto& pieces = pos.pieces[Position::symbols.find(moving)];
    pieces &= ~(Bitboard{1} << move.from);
    pos.pieces[Position::symbols.find(arrival_piece(moving, move.promotion))] |= Bitboard{1} << move.to;
    if (move.kind == MoveKind::Castle) toggle_castling_rook(pos, move, moving);
    if (captured != '.')
        pos.pieces[Position::symbols.find(captured)] &= ~(Bitboard{1} << capture_square);

    pos.castling &= ~(rights_lost(moving, move.from) | rights_lost(captured, move.to));
    pos.en_passant.reset();
    if (move.kind == MoveKind::DoublePush) pos.en_passant = (move.from + move.to) / 2;
    if (moving == 'P' || moving == 'p' || captured != '.') pos.halfmove_clock = 0;
    else ++pos.halfmove_clock;
    if (pos.turn == Color::Black) ++pos.fullmove_number;
    pos.turn = opposite(pos.turn);
    return undo;
}

void unmake_move(Position& pos, Move move, const Undo& undo) {
    auto& pieces = pos.pieces[Position::symbols.find(undo.moving_piece)];
    pos.pieces[Position::symbols.find(arrival_piece(undo.moving_piece, move.promotion))] &= ~(Bitboard{1} << move.to);
    if (move.kind == MoveKind::Castle) toggle_castling_rook(pos, move, undo.moving_piece);
    pieces |= Bitboard{1} << move.from;
    if (undo.captured_piece != '.')
        pos.pieces[Position::symbols.find(undo.captured_piece)] |= Bitboard{1} << undo.captured_square;
    pos.castling = undo.castling;
    pos.en_passant = undo.en_passant;
    pos.halfmove_clock = undo.halfmove_clock;
    pos.fullmove_number = undo.fullmove_number;
    pos.turn = opposite(pos.turn);
}
