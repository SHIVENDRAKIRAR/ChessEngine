#include "movegen.hpp"
#include "search.hpp"
#include <iostream>
#include <charconv>
#include <chrono>

std::uint64_t perft(Position& position, unsigned depth) {
    if (depth == 0) return 1;
    const auto moves = legal_moves(position);
    if (depth == 1) return moves.size();
    std::uint64_t total = 0;
    for (Move move : moves) {
        const Undo undo = make_move(position, move);
        total += perft(position, depth - 1);
        unmake_move(position, move, undo);
    }
    return total;
}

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
    std::string_view command = argc > 1 ? argv[1] : "";
    // Timed variants preserve the original stats and Perft output formats.
    const bool timed = command.substr(0, 8) == "--bench-";
    std::string timed_command;
    if (timed) {
        timed_command = "--" + std::string(command.substr(8));
        command = timed_command;
    }
    const bool stats = command == "--stats-plain" || command == "--stats-ab" ||
                       command == "--stats-ordered" || command == "--stats-tt";
    if (stats || command == "--best" || command == "--play") {
        if ((argc != 3 && !(argc == 5 && std::string_view(argv[3]) == "--fen")) ||
            std::string_view(argv[2]).size() != 1 || argv[2][0] < '1' || argv[2][0] > '4') {
            std::cerr << "Usage: chess --best|--play|--stats-plain|--stats-ab|--stats-ordered|--stats-tt depth(1-4) [--fen \"position\"]\n";
            return 1;
        }
        auto pos = argc == 5 ? parse_fen(argv[4]) : std::optional<Position>(Position::starting());
        if (!pos) return 1;
        for (char symbol : {'K','k'}) {
            auto king = pos->pieces[Position::symbols.find(symbol)];
            if (!king || (king & (king - 1))) return 1;
        }
        int depth = argv[2][0] - '0';
        if (command == "--best" || stats) {
            auto mode = SearchMode::Cached;
            if (command == "--stats-ordered") mode = SearchMode::Ordered;
            if (command == "--stats-plain") mode = SearchMode::Plain;
            if (command == "--stats-ab") mode = SearchMode::AlphaBeta;
            const auto begin = std::chrono::steady_clock::now();
            auto result = negamax(*pos, depth, mode);
            const auto elapsed = std::chrono::steady_clock::now() - begin;
            std::cout << (result.best ? move_text(*result.best) : "none") << ' ' << result.score;
            if (stats) std::cout << ' ' << result.nodes;
            if (command == "--stats-tt") std::cout << ' ' << result.table.probes << ' '
                << result.table.hits << ' ' << result.table.cutoffs;
            if (timed) std::cout << ' ' << std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count()
                << ' ' << (mode == SearchMode::Cached ? TranspositionTable::default_capacity * sizeof(TableEntry) : 0);
            std::cout << '\n';
            return 0;
        }
        while (true) {
            auto candidates = legal_moves(*pos);
            if (candidates.empty()) break;
            std::cout << "Your move (e2e4, e7e8q, or quit): " << std::flush;
            std::string text;
            if (!(std::cin >> text) || text == "quit") return 0;
            bool played = false;
            for (Move move : candidates) {
                if (move_text(move) == text) {
                    make_move(*pos, move);
                    played = true;
                    break;
                }
            }
            if (!played) { std::cout << "Illegal move.\n"; continue; }
            auto reply = negamax(*pos, depth);
            if (!reply.best) break;
            std::cout << "Engine: " << move_text(*reply.best) << '\n';
            make_move(*pos, *reply.best);
        }
        std::cout << (in_check(*pos) ? "Checkmate" : "Stalemate") << '\n';
        return 0;
    }
    if (command == "--perft" || command == "--divide") {
        if (argc != 3 && !(argc == 5 && std::string_view(argv[3]) == "--fen")) {
            std::cerr << "Usage: chess --perft|--divide depth [--fen \"position\"]\n";
            return 1;
        }
        const std::string_view arg = argv[2];
        unsigned depth = 0;
        auto parsed = std::from_chars(arg.data(), arg.data() + arg.size(), depth);
        if (parsed.ec != std::errc{} || parsed.ptr != arg.data() + arg.size()) {
            std::cerr << "Expected a nonnegative integer depth.\n";
            return 1;
        }
        auto position = argc == 5 ? parse_fen(argv[4]) : std::optional<Position>(Position::starting());
        if (!position) { std::cerr << "Invalid FEN.\n"; return 1; }
        if (command == "--perft" || depth == 0) {
            const auto begin = std::chrono::steady_clock::now();
            const auto leaves = perft(*position, depth);
            const auto elapsed = std::chrono::steady_clock::now() - begin;
            std::cout << leaves;
            if (timed) std::cout << ' ' << std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count();
            std::cout << '\n';
        } else {
            std::uint64_t total = 0;
            for (Move move : legal_moves(*position)) {
                const Undo undo = make_move(*position, move);
                const auto leaves = perft(*position, depth - 1);
                unmake_move(*position, move, undo);
                std::cout << move_text(move) << ' ' << leaves << '\n';
                total += leaves;
            }
            std::cout << "Total " << total << '\n';
        }
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--status") {
        auto pos = parse_fen(argv[2]);
        if (!pos) return 1;
        for (char king : {'K','k'}) {
            auto bits = pos->pieces[Position::symbols.find(king)];
            if (!bits || (bits & (bits - 1))) return 1;
        }
        std::cout << (in_check(*pos) ? "check" : "safe");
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
