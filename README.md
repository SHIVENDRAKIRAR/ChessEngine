# ChessEngine
Double-click **start.bat** on Windows. Leave its console open while playing and close it to stop the server. A second launch opens the running board. The launcher uses g++ on PATH or MSYS2 UCRT64, caches the build under LocalAppData, and selects a free loopback port. Chrome or Edge opens in a dedicated local profile with proxying disabled for that window. Otherwise the default browser opens the printed URL.

Click a piece and a highlighted square to move. Flip rotates the board. Undo restores the previous position, including castling rights and en passant. Reset starts a new game. Expand **Load a position** to enter a six-field FEN with one king per side. History lasts for the current page. Select **Show best move** for a depth-two recommendation or enable **Engine replies after my move** to play.

The UI reads position, legal moves and check status from the local C++ engine via the PowerShell server. The engine checks mate and stalemate at every search depth and otherwise evaluates material. Equal scores use the first move searched. Repetition and move-count draws are not yet scored.

## Verify move generation
Build with `g++ -std=c++17 -O2 main.cpp position.cpp movegen.cpp search.cpp -o chess.exe`.
Run `.\chess.exe --perft 4` to count legal four-ply sequences or `.\chess.exe --divide 4` to see each first move's contribution. Both accept an optional `--fen "position"`. Run `py tests/perft.py ./chess.exe` for the six reference positions.

Use `.\chess.exe --play 2` for interactive play or `.\chess.exe --best 2` for the move and side-to-move score. Both accept depths 1-4 and an optional FEN. Run `py tests/search.py ./chess.exe` for the search regressions.

## Compare search
Play and hints use alpha-beta with captures ordered by victim value, then by least valuable attacker. Equal priorities preserve generator order. Compare the same FEN and depth with `--stats-plain`, `--stats-ab`, and `--stats-ordered`. Each prints move, side-to-move score, and search nodes (all recursive calls, including root and leaves). Run `py tests/alpha_beta.py ./chess.exe` to reproduce the table.

| Position | Depth | Score in all modes | Plain nodes | Alpha-beta nodes | Ordered nodes |
|---|---:|---:|---:|---:|---:|
| Start | 3 | 0 | 9323 | 586 | 586 |
| Kiwipete | 3 | 330 | 99950 | 9481 | 2265 |
| Rook endgame | 3 | 100 | 3018 | 339 | 310 |
| Black capture | 3 | 900 | 5956 | 626 | 403 |
| Mate in one | 1 | 99999 | 23 | 23 | 23 |
| Stalemate | 3 | 0 | 1 | 1 | 1 |

## Position key
Each position carries a deterministic 64-bit Zobrist key for piece placement, turn, castling rights and the en passant file when a legal capture exists. The key excludes both clocks. A move XORs out old state, toggles changed piece squares and adds the new state. Undo restores the saved key. The transposition table uses the full key to distinguish positions that map to the same slot.

Run `g++ -std=c++17 -O2 tests/zobrist.cpp position.cpp movegen.cpp -o zobrist-test.exe` and `.\zobrist-test.exe` to check incremental keys against full recomputation through seeded games and special positions.


## Transposition table
Play and hints now use ordered alpha-beta with a fresh 65,536-slot table per search. Each slot holds the full key, depth, score, bound and best move. For fixed-depth comparisons a score is reused only at the same remaining depth. Exact hits return immediately. Lower and upper bounds cut off only when they prove the current window cannot be improved. Mate scores are stored relative to the cached position.

Compare `--stats-ordered 4` (table off) with `--stats-tt 4` (table on) for the same position. The latter prints move, score, visited nodes, probes, matching-key hits and usable cutoffs. A cache return counts as a visited node. Run `py tests/alpha_beta.py ./chess.exe` for score parity and `g++ -std=c++17 tests/table.cpp -o table-test.exe` followed by `.\table-test.exe` for depth checks, collisions, bounds and mate distances.
