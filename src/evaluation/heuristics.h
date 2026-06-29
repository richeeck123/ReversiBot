#pragma once

#include "../game/game_state.h"
#include "../utils/constants.h"

double evaluate(const GameState& state,int maximizingPlayer, HeuristicType heuristic = DYNAMIC_PHASE);

