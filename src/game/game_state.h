#pragma once

#include <vector>
#include "board.h"
#include "move.h"

class GameState
{
private:

    Board board;
    int currentPlayer;

public:

    GameState();

    std::vector<Move> getLegalMoves() const;

    void applyMove(const Move& move);

    bool isTerminal() const;

    int getWinner() const;

    int getCurrentPlayer() const;

    const Board& getBoard() const;

    Board& getMutableBoard();

    void setCurrentPlayer(int p);
};