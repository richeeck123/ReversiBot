#include "game/game_state.h"
#include "search/alphabeta.h"
#include <iostream>
#include <cstdlib>
#include <chrono>

namespace
{
    constexpr int DEFAULT_ENDGAME_SOLVER_THRESHOLD = 10;

    int countEmptySquares(const Board& board)
    {
        int emptySquares = 0;

        for(int r=0;r<8;r++)
        for(int c=0;c<8;c++)
            if(board.getCell(r,c)==EMPTY)
                emptySquares++;

        return emptySquares;
    }

    int chooseTimeBudgetMs(int emptySquares)
    {
        if(emptySquares >= 44)
            return 120;

        if(emptySquares >= 20)
            return 200;

        return 450;
    }

    int chooseMaxDepth(int emptySquares)
    {
        if(emptySquares <= 12)
            return emptySquares + 2;

        return 12;
    }
}

int main()
{
    GameState state;

    Board& board = state.getMutableBoard();

    for(int r=0;r<8;r++)
    for(int c=0;c<8;c++)
    {
        int val;
        std::cin >> val;

        board.setCell(r,c,val);
    }

    int player;
    std::cin >> player;

    int algo_int = 0; // Default ALPHABETA
    int heur_int = 7; // Default DYNAMIC_PHASE
    std::cin >> algo_int >> heur_int;

    state.setCurrentPlayer(player);

    SearchAlgorithm algo = static_cast<SearchAlgorithm>(algo_int);
    HeuristicType heur = static_cast<HeuristicType>(heur_int);

    int emptySquares = countEmptySquares(state.getBoard());
    int timeBudgetMs = chooseTimeBudgetMs(emptySquares);

    if(const char* configuredBudget = std::getenv("OTHELLO_TIME_LIMIT_MS"))
    {
        int parsedBudget = std::atoi(configuredBudget);

        if(parsedBudget > 0)
            timeBudgetMs = parsedBudget;
    }

    int endgameSolverThreshold = DEFAULT_ENDGAME_SOLVER_THRESHOLD;

    if(const char* configuredThreshold = std::getenv("OTHELLO_ENDGAME_EMPTY_THRESHOLD"))
    {
        int parsedThreshold = std::atoi(configuredThreshold);

        if(parsedThreshold > 0 && parsedThreshold <= 20)
            endgameSolverThreshold = parsedThreshold;
    }

    auto start = std::chrono::steady_clock::now();
    long long nodes = 0;
    double score = 0;

    Move best = findBestMoveIterative(
        state,
        3,
        chooseMaxDepth(emptySquares),
        timeBudgetMs,
        endgameSolverThreshold,
        algo,
        heur,
        &nodes,
        &score);

    auto end = std::chrono::steady_clock::now();
    int timeMs = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    std::cout << best.row << " " << best.col << std::endl;
    std::cout << nodes << " " << chooseMaxDepth(emptySquares) << " " << score << " " << timeMs << std::endl;
}
