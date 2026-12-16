# ChessEngine

A C++17 chess engine with a local browser board and command-line tools for playing, analyzing positions and measuring search performance.

![ChessEngine showing the starting position, depth selector and legal moves](docs/board.png)

## Play on Windows

Install MSYS2 UCRT64 g++ in its default location or add g++ to PATH. Double-click **start.bat**. The launcher builds the engine when needed, finds a free local port and opens the board. Keep the console open while playing. Press Ctrl+C to stop the server.

Select a piece to see its legal destinations. **Show best move** draws an arrow. Enable **Engine replies after my move** to play against the engine. Both use the selected depth from 1 to 8 plies and show the completed search time and node count. Start at depth 4. Depths 6–8 can take much longer in crowded positions.

Undo takes back one ply. You can also flip the board, reset the game or load a six-field FEN.

## Build and run

Use CMake 3.16 or newer and a C++17 compiler. For example, with Ninja and g++ on PATH, run these commands from the repository root in PowerShell.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
.\build\chess.exe --play 4
.\build\chess.exe --best 4
.\build\chess.exe --perft 5
.\build\chess.exe --divide 3
```

On Linux use `./build/chess`. Enter moves such as `e2e4` or `a7a8q` and type `quit` to leave interactive play. Append `--fen "position"` to start from another position. For example, this position offers both a queen capture and mate in one.

```powershell
.\build\chess.exe --best 1 --fen "7k/8/5KQ1/8/8/8/8/1q6 w - - 0 1"
# g6g7 99999
```

## How it works

The browser sends FEN and coordinate moves to a loopback PowerShell server. The server calls the same C++ CLI used for interactive play and analysis.

| Component | Responsibility |
|---|---|
| `src/main.cpp`, `src/cli.cpp` | Command dispatch, interactive play and search statistics |
| `src/position.cpp`, `src/notation.cpp` | Twelve 64-bit bitboards, FEN, reversible moves and incremental Zobrist hashing |
| `src/movegen.cpp` | Precomputed king and knight attacks, sliding rays, special moves and king safety |
| `src/search.cpp`, `include/table.hpp` | Negamax, alpha-beta pruning, capture ordering and a 65,536-entry transposition table |
| `src/perft.cpp` | Legal move path counts for checking move generation |
| `include/`, `ui/` | C++ headers and the local browser interface, respectively |

Search checks for mate and stalemate at every depth. The evaluation scores material, minor-piece development, knight placement and central pawns from the side to move. Fixed-depth search can miss threats beyond its horizon. Repetition, move-count draws and dead positions are currently unimplemented.

## Verification and benchmarks

With Python 3 and g++ installed, run `py tests/run.py` for the regression suite and `py benchmarks/run.py` to write `benchmark-results.json`. Use `python3` on Linux. The tests include six [Perft reference positions](https://www.chessprogramming.org/Perft_Results), make/unmake restoration, special moves, tactical positions, hashing and cache bounds.

The [recorded results](benchmarks/results.json) come from revision `098907c56f263aebdd36f550770aedbf0c94ec17` before the directory reorganization. [Published source snapshot](https://github.com/SHIVENDRAKIRAR/ChessEngine/tree/5d0fae9b6fb4b151b9b2964cc50f0ca0f58ae280) contains the same engine sources. The [four-position suite](benchmarks/corpus.json) ran on a Ryzen 5 8645HS with Windows 11 and GCC 16.2.0 (`-O2 -DNDEBUG`). Times are medians of seven trials after warmup, alternating mode order and starting each cached search with an empty table.

| Search | Depth | Nodes | Median time |
|---|---:|---:|---:|
| Plain Negamax | 3 | 176,201 | 668.3 ms |
| Alpha-beta | 3 | 19,772 | 72.0 ms |
| Alpha-beta with capture ordering | 3 | 6,696 | 23.5 ms |
| Ordered search, table off | 4 | 30,856 | 102.3 ms |
| Ordered search, table on | 4 | 27,361 | 81.3 ms |

All modes agreed on scores at matching depths. Pruning and ordering reduced depth-3 nodes by **96.2%**. Caching reduced median depth-4 time by **20.5%** in this run, with 336,531 search nodes/s. Starting-position Perft at depth 5 counted **4,865,609 leaves** at 10.18 million leaves/s. Search counts every visited call, while Perft counts only paths reaching the requested depth.
