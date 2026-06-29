# Reversi Bot

Playable Reversi/Othello with a browser UI, a small Express API, and a C++ engine. The bot can use alpha-beta search or Monte Carlo Tree Search and reports move metrics after each engine move.

## Project Layout

```text
othello-bot-alphabeta-mcts/
|-- build/
|   `-- othello.exe
|-- src/
|   |-- evaluation/
|   |-- game/
|   |-- search/
|   |-- utils/
|   `-- main.cpp
`-- web/
    |-- bot.js
    |-- game.js
    |-- index.html
    |-- package.json
    |-- server.js
    `-- style.css
```

## Requirements

- A C++17 compiler such as MinGW `g++`
- Node.js and npm

## Build The Engine

From the project root:

```powershell
g++ -std=c++17 `
  .\src\main.cpp `
  .\src\game\board.cpp `
  .\src\game\game_state.cpp `
  .\src\search\alphabeta.cpp `
  .\src\evaluation\heuristics.cpp `
  -o .\build\othello.exe
```

## Run The Web App

Install the web dependency once:

```powershell
cd .\web
npm install
```

Start the server:

```powershell
npm start
```

Open [http://localhost:8080](http://localhost:8080).

The server expects the compiled engine at `build\othello.exe`. If the engine is missing, `/ai-move` returns an error telling you to build it first.

## Search Options

- `0` - Alpha-Beta Pruning: minimax search with pruning, iterative deepening, transposition table caching, move ordering, and exact endgame search.
- `1` - Monte Carlo Tree Search: UCB1 selection, random rollouts, and backpropagated win ratios within the move time budget.

## Evaluation Heuristics

- `0` - Coin Parity
- `1` - Corner Occupancy
- `2` - Corner Closeness
- `3` - Mobility
- `4` - Stability
- `5` - Frontier Discs
- `6` - Static Weight Matrix
- `7` - Dynamic Phase Weights

## Engine Input

The executable reads from standard input:

1. `64` integers for the board in row-major order
2. `1` integer for the current player: `1` for black, `-1` for white
3. `1` integer for the search algorithm
4. `1` integer for the evaluation heuristic

Example:

```text
0 0 0 0 0 0 0 0
0 0 0 0 0 0 0 0
0 0 0 0 0 0 0 0
0 0 0 -1 1 0 0 0
0 0 0 1 -1 0 0 0
0 0 0 0 0 0 0 0
0 0 0 0 0 0 0 0
0 0 0 0 0 0 0 0
1
0 7
```

Example output:

```text
2 3
1493 12 -1988.89 120
```

The first line is the selected move as `row col`. The second line is `nodes depth score time_ms`.

## Engine Tuning

Optional environment variables:

- `OTHELLO_TIME_LIMIT_MS`: overrides the per-move engine time budget.
- `OTHELLO_ENDGAME_EMPTY_THRESHOLD`: sets when exact endgame search starts, from `1` to `20`.
