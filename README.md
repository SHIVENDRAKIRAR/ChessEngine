# ChessEngine
Double-click **start.bat** on Windows. Leave its console open while playing and close it to stop the server. A second launch opens the running board. The launcher uses g++ on PATH or MSYS2 UCRT64, caches the build under LocalAppData, and selects a free loopback port. Chrome or Edge opens in a dedicated local profile with proxying disabled for that window. Otherwise the default browser opens the printed URL.

Click a piece and a highlighted square to move. Flip rotates the board. Undo restores the previous position, including castling rights and en passant. Reset starts a new game. Expand **Load a position** to enter a six-field FEN with one king per side. History lasts for the current page. Select **Show best move** for a depth-two recommendation or enable **Engine replies after my move** to play.

The UI reads position, legal moves and check status from the local C++ engine via the PowerShell server. The engine checks mate and stalemate at every search depth and otherwise evaluates material. Equal scores use the first generated move. Repetition and move-count draws are not yet scored.

## Verify move generation
Build with `g++ -std=c++17 -O2 main.cpp position.cpp movegen.cpp search.cpp -o chess.exe`.
Run `.\chess.exe --perft 4` to count legal four-ply sequences or `.\chess.exe --divide 4` to see each first move's contribution. Both accept an optional `--fen "position"`. Run `py tests/perft.py ./chess.exe` for the six reference positions.

Use `.\chess.exe --play 2` for interactive play or `.\chess.exe --best 2` for the move and side-to-move score. Both accept depths 1-4 and an optional FEN. Run `py tests/search.py ./chess.exe` for the search regressions.

## Compare search
Play and best-move hints use alpha-beta Negamax. Run `.\chess.exe --stats-plain 3` and `.\chess.exe --stats-ab 3` to compare the move, score and visited nodes. Each recursive call counts once, including the root and terminal positions. Both commands accept the same optional FEN. Run `py tests/alpha_beta.py ./chess.exe` for the fixed comparison suite.
