#include "notation.hpp"

std::string move_text(Move move) {
    std::string text{char('a' + move.from % 8), char('1' + move.from / 8), char('a' + move.to % 8),
                     char('1' + move.to / 8)};
    if (move.promotion != Promotion::None) {
        text += promotion_symbol(move.promotion);
    }
    return text;
}

std::string fen_text(const Position& pos) {
    std::string fen;
    for (int rank = 7; rank >= 0; --rank) {
        int empty_squares = 0;
        for (int file = 0; file < 8; ++file) {
            const char piece = pos.piece_at(file, rank);
            if (piece == '.') {
                ++empty_squares;
            } else {
                if (empty_squares) {
                    fen += char('0' + empty_squares);
                }
                empty_squares = 0;
                fen += piece;
            }
        }
        if (empty_squares) {
            fen += char('0' + empty_squares);
        }
        if (rank) {
            fen += '/';
        }
    }
    fen += pos.turn == Color::White ? " w " : " b ";
    if (!pos.castling) {
        fen += '-';
    }
    for (int bit = 0; bit < 4; ++bit) {
        if (pos.castling & (1u << bit)) {
            fen += "KQkq"[bit];
        }
    }
    fen += ' ';
    if (pos.en_passant) {
        fen += char('a' + *pos.en_passant % 8);
        fen += char('1' + *pos.en_passant / 8);
    } else {
        fen += '-';
    }
    return fen + ' ' + std::to_string(pos.halfmove_clock) + ' ' +
           std::to_string(pos.fullmove_number);
}
