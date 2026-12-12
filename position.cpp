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
