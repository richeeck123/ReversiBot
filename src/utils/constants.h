#pragma once

const int BOARD_SIZE = 8;

const int EMPTY = 0;
const int BLACK = 1;
const int WHITE = -1;

const int DIRECTIONS[8][2] =
{
    {1,0},{-1,0},{0,1},{0,-1},
    {1,1},{1,-1},{-1,1},{-1,-1}
};

enum SearchAlgorithm
{
    ALPHABETA = 0,
    MCTS = 1
};

enum HeuristicType
{
    COIN_PARITY = 0,
    CORNER_OCCUPANCY = 1,
    CORNER_CLOSENESS = 2,
    MOBILITY = 3,
    STABILITY = 4,
    FRONTIER_DISKS = 5,
    WEIGHT_MATRIX = 6,
    DYNAMIC_PHASE = 7
};