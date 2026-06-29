#include "board.h"
#include <iostream>

Board::Board()
{
    for(int i=0;i<BOARD_SIZE;i++)
    for(int j=0;j<BOARD_SIZE;j++)
        board[i][j]=EMPTY;

    board[3][3]=WHITE;
    board[3][4]=BLACK;
    board[4][3]=BLACK;
    board[4][4]=WHITE;
}

bool Board::isInside(int r,int c) const
{
    return r>=0 && r<BOARD_SIZE && c>=0 && c<BOARD_SIZE;
}

int Board::getCell(int r,int c) const
{
    return board[r][c];
}

void Board::setCell(int r,int c,int val)
{
    board[r][c]=val;
}

bool Board::isValidMove(int r,int c,int player) const
{
    if(!isInside(r,c) || board[r][c]!=EMPTY)
        return false;

    int opponent=-player;

    for(auto &d:DIRECTIONS)
    {
        int x=r+d[0];
        int y=c+d[1];

        bool foundOpponent=false;

        while(isInside(x,y) && board[x][y]==opponent)
        {
            x+=d[0];
            y+=d[1];
            foundOpponent=true;
        }

        if(foundOpponent && isInside(x,y) && board[x][y]==player)
            return true;
    }

    return false;
}

std::vector<Move> Board::getLegalMoves(int player) const
{
    std::vector<Move> moves;

    for(int i=0;i<BOARD_SIZE;i++)
    for(int j=0;j<BOARD_SIZE;j++)
        if(isValidMove(i,j,player))
            moves.push_back(Move(i,j));

    if(moves.empty())
        moves.push_back(Move(-1,-1));

    return moves;
}

void Board::applyMove(const Move& move,int player)
{
    if(move.isPass())
        return;

    int r=move.row;
    int c=move.col;

    board[r][c]=player;

    int opponent=-player;

    for(auto &d:DIRECTIONS)
    {
        int x=r+d[0];
        int y=c+d[1];

        std::vector<std::pair<int,int>> flips;

        while(isInside(x,y) && board[x][y]==opponent)
        {
            flips.push_back({x,y});
            x+=d[0];
            y+=d[1];
        }

        if(isInside(x,y) && board[x][y]==player)
        {
            for(auto &p:flips)
                board[p.first][p.second]=player;
        }
    }
}

void Board::print() const
{
    for(int i=0;i<BOARD_SIZE;i++)
    {
        for(int j=0;j<BOARD_SIZE;j++)
        {
            if(board[i][j]==BLACK)
                std::cout<<"B ";
            else if(board[i][j]==WHITE)
                std::cout<<"W ";
            else
                std::cout<<". ";
        }

        std::cout<<"\n";
    }
}