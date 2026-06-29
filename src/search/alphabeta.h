#pragma once

#include "../game/game_state.h"
#include "../utils/constants.h"

Move findBestMove(GameState state,int depth, SearchAlgorithm algo = ALPHABETA, HeuristicType heur = DYNAMIC_PHASE);
Move findBestMoveIterative(GameState state,int minDepth,int maxDepth,int timeBudgetMs,int endgameSolverThreshold, SearchAlgorithm algo = ALPHABETA, HeuristicType heur = DYNAMIC_PHASE, long long* outNodes = nullptr, double* outScore = nullptr);

