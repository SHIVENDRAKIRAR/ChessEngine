# ChessEngine
Double-click **start.bat** on Windows. Leave its console open while playing and close it to stop the server. A second launch opens the running board. The launcher uses g++ on PATH or MSYS2 UCRT64, caches the build under LocalAppData, and selects a free loopback port. Chrome or Edge opens in a dedicated local profile with proxying disabled for that window. Otherwise the default browser opens the printed URL.

Click a piece and a highlighted square to move. Flip rotates the board. Undo restores the previous position, including castling rights and en passant. Reset starts a new game. Expand **Load a position** to enter a six-field FEN with one king per side. History lasts for the current page. Search and engine play are planned for later sessions.

The UI reads position, legal moves and check status from the local C++ engine via the PowerShell server. Future search controls can consume a separate analysis response without changing the move endpoint.

## Verify move generation
Build with `g++ -std=c++17 -O2 main.cpp position.cpp movegen.cpp -o chess.exe`.
Run `.\chess.exe --perft 4` to count legal four-ply sequences or `.\chess.exe --divide 4` to see each first move's contribution. Both accept an optional `--fen "position"`. Run `py tests/perft.py ./chess.exe` for the six reference positions.
