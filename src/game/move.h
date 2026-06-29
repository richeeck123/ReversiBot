#pragma once

struct Move
{
    int row;
    int col;

    Move(int r=-1,int c=-1)
    {
        row=r;
        col=c;
    }

    bool isPass() const
    {
        return row==-1 && col==-1;
    }
};