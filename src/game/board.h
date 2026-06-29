#pragma once

#include <vector>
#include "move.h"
#include "../utils/constants.h"

class Board
{
private:

    int board[BOARD_SIZE][BOARD_SIZE];

public:

    Board();

    bool isInside(int r,int c) const;

    int getCell(int r,int c) const;

    void setCell(int r,int c,int val);

    bool isValidMove(int r,int c,int player) const;

    std::vector<Move> getLegalMoves(int player) const;

    void applyMove(const Move& move,int player);

    void print() const;
};