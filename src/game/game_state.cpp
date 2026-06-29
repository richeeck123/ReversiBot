#include "game_state.h"

GameState::GameState()
{
    currentPlayer=BLACK;
}

std::vector<Move> GameState::getLegalMoves() const
{
    return board.getLegalMoves(currentPlayer);
}

void GameState::applyMove(const Move& move)
{
    board.applyMove(move,currentPlayer);
    currentPlayer=-currentPlayer;
}

bool GameState::isTerminal() const
{
    auto m1=board.getLegalMoves(BLACK);
    auto m2=board.getLegalMoves(WHITE);

    if(m1.size()==1 && m1[0].isPass() &&
       m2.size()==1 && m2[0].isPass())
        return true;

    return false;
}

int GameState::getWinner() const
{
    int black=0;
    int white=0;

    for(int i=0;i<8;i++)
    for(int j=0;j<8;j++)
    {
        int c=board.getCell(i,j);

        if(c==BLACK) black++;
        if(c==WHITE) white++;
    }

    if(black>white) return BLACK;
    if(white>black) return WHITE;

    return 0;
}

int GameState::getCurrentPlayer() const
{
    return currentPlayer;
}

const Board& GameState::getBoard() const
{
    return board;
}

Board& GameState::getMutableBoard()
{
    return board;
}

void GameState::setCurrentPlayer(int p)
{
    currentPlayer=p;
}