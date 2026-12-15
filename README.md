# ChessEngine

A C++17 chess engine with a local browser board and a command-line interface. Play against the engine, inspect the legal moves in a FEN position, or measure how pruning, capture ordering and caching change a fixed-depth search.

![Starting position in the local browser, with depth four selected](docs/board.png)

## Play on Windows

Install MSYS2 UCRT64 g++ or put g++ on PATH. Double-click **start.bat** and leave its console open while playing. On the first launch the server compiles the engine. Later launches reuse the cached executable until a source or header changes. The launcher selects a free loopback port and opens the board. A second launch reuses the server. Chrome or Edge uses a dedicated browser profile with a local proxy bypass. The console also prints the URL.

Click a piece to see legal destinations, then click a destination. Choose a promotion piece when prompted. **Show best move** draws an arrow. **Engine replies after my move** plays the reply. Both use the selected search depth and show the completed move, depth, nodes and engine time. Undo goes back one ply. Flip the board, reset the game, or open **Load a position** to paste a six-field FEN. History lives in the current page.

## Command line

From the project root, in PowerShell with g++ on PATH:

```powershell
g++ -std=c++17 -O2 -DNDEBUG main.cpp notation.cpp position.cpp movegen.cpp search.cpp -o chess.exe
.\chess.exe --play 4
.\chess.exe --best 4
.\chess.exe --perft 5
.\chess.exe --divide 3
.\chess.exe --best 1 --fen "7k/8/5KQ1/8/8/8/8/1q6 w - - 0 1"
```

Enter coordinate moves such as `e2e4` or `a7a8q` during play. The example FEN has mate in one and a queen available for capture. Scores are from the side to move. CLI search accepts depths 1–8. The browser offers 1–4. On the benchmark machine, individual cached opening and Kiwipete searches took 35–42 ms at depth 4 and 1.19–2.98 s at depth 6. Both depth-8 runs exceeded a five-second test budget. These are engine times for individual positions. Browser requests also start the engine and validate the position.

## Architecture

```mermaid
flowchart TD
    UI["Browser board"] --> HTTP["Loopback PowerShell server"]
    HTTP --> CLI["C++ CLI"]
    CLI --> Rules["Position and legal moves"]
    CLI --> Search["Negamax search"]
    Search --> Rules
    Search --> Cache["Transposition table"]
```

| Path | Responsibility |
|---|---|
| `main.cpp` | CLI dispatch, interactive play, Perft and divide |
| `position.{hpp,cpp}` | Twelve 64-bit bitboards, FEN parsing, make/unmake and Zobrist keys |
| `notation.{hpp,cpp}` | Coordinate move and FEN serialization |
| `movegen.{hpp,cpp}` | Attacks, pseudo-legal candidates and king-safety filtering, including special moves |
| `search.{hpp,cpp}`, `table.hpp` | Evaluation, fixed-depth Negamax and a bounded transposition table |
| `start.bat`, `ui/` | Windows launcher, loopback HTTP interface and board with inline SVG pieces |
| `tests/`, `.github/workflows/test.yml` | Regression runner and Linux CI configuration |
| `benchmarks/`, `docs/board.png` | Frozen corpus, benchmark runner, raw timings and browser screenshot |

Play uses alpha-beta with captures ordered by victim and attacker, plus a fresh 65,536-slot table. The engine updates a deterministic 64-bit key for pieces, turn, castling rights and any legally capturable en passant file. Cache lookups check the full key, remaining depth and bound. Mate scores are adjusted for distance from the root.

Search checks for terminal positions even at the horizon. Otherwise it scores material, minor-piece development, knights on the edge files, and pawns on the four central squares. Equally scored moves keep their search order. A fixed horizon and simple evaluation can miss tactics and long-term threats. Playing strength has not been rated.

Checkmate and stalemate end play. Search scores stalemate as zero. Repetition, the 50/75-move rules and dead positions are unimplemented. The engine tracks both FEN clocks. Perft counts legal paths independently of draw adjudication.

## Tests and benchmarks

Use Python 3 and g++ from the repository root. On Windows substitute your Python executable for `py` if needed. On Linux use `python3`.

```powershell
py tests/run.py
py benchmarks/run.py
```

The test runner builds with warnings as errors and runs all Python and C++ suites, including special moves, state restoration, seeded key checks, search parity, draw behavior, mate at the horizon and defense against Scholar’s Mate. Perft regressions cover six reference positions. The benchmark additionally checks the starting position through depth 5. [Perft reference counts](https://www.chessprogramming.org/Perft_Results)

The benchmark writes `benchmark-results.json` and accepts `--output PATH`. It builds with `-std=c++17 -O2 -DNDEBUG`, warms up once, alternates mode order and records seven trials across the opening, Kiwipete, a tactical position and a rook endgame. Timings cover engine search, including table allocation. Process startup and FEN parsing are outside the timer. A search node is a visited call including leaves and cache returns. Perft counts leaves only. [Corpus](benchmarks/corpus.json) · [Raw trials and build metadata](benchmarks/results.json)

| Search mode | Depth | Suite nodes | Median suite ms | Min–max ms |
|---|---:|---:|---:|---:|
| Plain Negamax | 3 | 176,201 | 668.3 | 651.0–681.4 |
| Alpha-beta | 3 | 19,772 | 72.0 | 70.2–76.5 |
| Alpha-beta with capture ordering | 3 | 6,696 | 23.5 | 23.1–26.2 |
| Ordered search, table off | 4 | 30,856 | 102.3 | 98.9–110.3 |
| Ordered search, table on | 4 | 27,361 | 81.3 | 79.6–86.3 |

On Windows 11 with a Ryzen 5 8645HS, MSYS2 GCC 16.2.0 and the Balanced power plan, pruning and ordering cut depth-3 nodes by **96.2%**. The table reduced median depth-4 suite time by **20.5%** and used 2.5 MiB of entry storage. Of 27,361 probes, 5,796 matched a key and 5,640 returned a usable score. All modes agreed on scores at matching depths.

Cached depth-4 throughput was **336,531 search nodes/s**, calculated from total nodes and median suite time. Starting-position Perft at depth 5 matched **4,865,609 leaves** at **10.18 million leaves/s**. Timing depends on the machine, workload and build.
