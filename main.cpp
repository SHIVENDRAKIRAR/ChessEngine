#include "movegen.hpp"
#include <iostream>

std::string move_text(Move move) {
    std::string text{char('a' + move.from % 8), char('1' + move.from / 8),
                     char('a' + move.to % 8), char('1' + move.to / 8)};
    if (move.promotion != Promotion::None) text += promotion_symbol(move.promotion);
    return text;
}

std::string fen_text(const Position& pos) {
    std::string fen;
    for (int rank = 7; rank >= 0; --rank) {
        int blanks = 0;
        for (int file = 0; file < 8; ++file) {
            const char piece = pos.piece_at(file, rank);
            if (piece == '.') {
                ++blanks;
            } else {
                if (blanks) fen += char('0' + blanks);
                blanks = 0;
                fen += piece;
            }
        }
        if (blanks) fen += char('0' + blanks);
        if (rank) fen += '/';
    }
    fen += pos.turn == Color::White ? " w " : " b ";
    if (!pos.castling) fen += '-';
    for (int bit = 0; bit < 4; ++bit)
        if (pos.castling & (1u << bit)) fen += "KQkq"[bit];
    fen += ' ';
    if (pos.en_passant) {
        fen += char('a' + *pos.en_passant % 8);
        fen += char('1' + *pos.en_passant / 8);
    } else {
        fen += '-';
    }
    return fen + ' ' + std::to_string(pos.halfmove_clock) + ' ' + std::to_string(pos.fullmove_number);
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

int main(int argc, char* argv[]) {
    if (argc == 3 && std::string_view(argv[1]) == "--status") {
        auto pos = parse_fen(argv[2]);
        if (!pos) return 1;
        for (char king : {'K','k'}) {
            auto bits = pos->pieces[Position::symbols.find(king)];
            if (!bits || (bits & (bits - 1))) return 1;
        }
        bool white = pos->turn == Color::White;
        auto king = pos->pieces[Position::symbols.find(white ? 'K' : 'k')];
        int square = 0;
        while (!(king & (Bitboard{1} << square))) ++square;
        std::cout << (is_square_attacked(*pos, square, white ? Color::Black : Color::White) ? "check" : "safe");
        return 0;
    }
    if (argc == 5 && std::string_view(argv[1]) == "--play-move" &&
        std::string_view(argv[3]) == "--fen") {
        auto position = parse_fen(argv[4]);
        if (position) {
            for (Move move : legal_moves(*position)) {
                if (move_text(move) != argv[2]) continue;
                make_move(*position, move);
                std::cout << fen_text(*position) << '\n';
                return 0;
            }
        }
        std::cerr << "Invalid position or illegal move.\n";
        return 1;
    }
    const bool ordinary = argc > 1 && std::string_view(argv[1]) == "--ordinary-moves";
    const bool list_moves = ordinary || (argc > 1 && std::string_view(argv[1]) == "--moves");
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
        for (Move move : (ordinary ? ordinary_moves(position) : legal_moves(position))) std::cout << move_text(move) << '\n';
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
