#include "../movegen.hpp"
#include <cassert>
#include <random>
#include <utility>

void check(const Position& pos) { assert(pos.key == recompute_key(pos)); }
int main() {
    std::mt19937 rng(20261215);
    for (int game = 0; game < 24; ++game) {
        auto pos = Position::starting();
        const auto initial = pos.key;
        std::vector<std::pair<Move,Undo>> history;
        for (int ply = 0; ply < 100; ++ply) {
            check(pos);
            auto moves = legal_moves(pos);
            if (moves.empty()) break;
            auto move = moves[rng() % moves.size()];
            history.emplace_back(move, make_move(pos, move));
            check(pos);
        }
        while (!history.empty()) {
            auto [move, undo] = history.back();
            history.pop_back();
            unmake_move(pos, move, undo);
            check(pos);
        }
        assert(pos.key == initial);
    }
    for (auto fen : {"r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1",
                     "r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1",
                     "r3k3/1P6/8/8/8/8/8/K7 w q - 0 1",
                     "4k3/8/8/8/8/8/1p6/R3K3 b Q - 0 1",
                     "k7/8/8/3pP3/8/8/8/K7 w - d6 0 1",
                     "4k3/8/8/8/3Pp3/8/8/4K3 b - d3 0 1"}) {
        auto pos = parse_fen(fen).value();
        for (Move move : legal_moves(pos)) {
            auto undo = make_move(pos, move);
            check(pos);
            unmake_move(pos, move, undo);
            check(pos);
        }
    }
    for (auto fen : {"k7/8/8/3pP3/8/8/8/K7 w - d6 0 1",
                     "k7/8/8/r4pPK/8/8/8/8 w - f6 0 1",
                     "k7/8/8/3p4/8/8/8/K7 w - d6 0 1"}) {
        auto pos = parse_fen(fen).value();
        bool legal_ep = false;
        for (Move m : legal_moves(pos)) legal_ep |= m.kind == MoveKind::EnPassant;
        pos.en_passant.reset();
        assert((pos.key != recompute_key(pos)) == legal_ep);
    }
    auto pos = Position::starting();
    auto follow = [](std::initializer_list<const char*> line) {
        auto p = Position::starting();
        for (std::string_view text : line) {
            bool found = false;
            for (Move m : legal_moves(p)) {
                if (m.from == parse_square(text.substr(0,2)) && m.to == parse_square(text.substr(2))) {
                    make_move(p,m);
                    check(p);
                    found = true;
                    break;
                }
            }
            assert(found);
        }
        return p.key;
    };
    assert(follow({"g1f3","g8f6","b1c3","b8c6"}) ==
           follow({"b1c3","b8c6","g1f3","g8f6"}));
    pos.turn = Color::Black;
    assert(pos.key != recompute_key(pos));
    pos.turn = Color::White;
    for (unsigned right : {1u,2u,4u,8u}) {
        pos.castling = 15 ^ right;
        assert(pos.key != recompute_key(pos));
    }
}
