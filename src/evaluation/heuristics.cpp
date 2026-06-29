#include "heuristics.h"
#include "../utils/constants.h"

namespace
{
    struct PhaseWeights
    {
        double parity;
        double actualMobility;
        double potentialMobility;
        double corners;
        double stability;
    };

    const int CORNERS[4][2] = {
        {0,0},{0,7},{7,0},{7,7}
    };

    int countLegalMovesExcludingPass(const Board& board,int player)
    {
        auto moves = board.getLegalMoves(player);

        if(moves.size()==1 && moves[0].isPass())
            return 0;

        return static_cast<int>(moves.size());
    }

    int countPotentialMobility(const Board& board,int player)
    {
        bool seen[BOARD_SIZE][BOARD_SIZE] = {};
        int opponent = -player;
        int potential = 0;

        for(int r=0;r<BOARD_SIZE;r++)
        for(int c=0;c<BOARD_SIZE;c++)
        {
            if(board.getCell(r,c)!=opponent)
                continue;

            for(auto &d : DIRECTIONS)
            {
                int nr = r + d[0];
                int nc = c + d[1];

                if(board.isInside(nr,nc) &&
                   board.getCell(nr,nc)==EMPTY &&
                   !seen[nr][nc])
                {
                    seen[nr][nc] = true;
                    potential++;
                }
            }
        }

        return potential;
    }

    int countLegalCornerMoves(const Board& board,int player)
    {
        int count = 0;

        for(auto &corner : CORNERS)
            if(board.isValidMove(corner[0],corner[1],player))
                count++;

        return count;
    }

    void markStableEdgeFromCorner(
        const Board& board,
        int player,
        int cornerRow,
        int cornerCol,
        int rowStep,
        int colStep,
        bool stable[BOARD_SIZE][BOARD_SIZE])
    {
        if(board.getCell(cornerRow,cornerCol)!=player)
            return;

        stable[cornerRow][cornerCol] = true;

        int edgeRow = cornerRow + rowStep;

        while(board.isInside(edgeRow,cornerCol) &&
              board.getCell(edgeRow,cornerCol)==player)
        {
            stable[edgeRow][cornerCol] = true;
            edgeRow += rowStep;
        }

        int edgeCol = cornerCol + colStep;

        while(board.isInside(cornerRow,edgeCol) &&
              board.getCell(cornerRow,edgeCol)==player)
        {
            stable[cornerRow][edgeCol] = true;
            edgeCol += colStep;
        }
    }

    void markUnstableDiscs(
        const GameState& state,
        int player,
        bool unstable[BOARD_SIZE][BOARD_SIZE])
    {
        GameState opponentState = state;
        opponentState.setCurrentPlayer(-player);

        auto moves = opponentState.getLegalMoves();

        if(moves.size()==1 && moves[0].isPass())
            return;

        const Board& before = state.getBoard();

        for(const Move& move : moves)
        {
            GameState next = opponentState;
            next.applyMove(move);

            const Board& after = next.getBoard();

            for(int r=0;r<BOARD_SIZE;r++)
            for(int c=0;c<BOARD_SIZE;c++)
            {
                if(before.getCell(r,c)==player && after.getCell(r,c)==-player)
                    unstable[r][c] = true;
            }
        }
    }

    double normalizedDifference(int myValue,int oppValue)
    {
        if(myValue+oppValue==0)
            return 0.0;

        return 100.0 * (myValue-oppValue) / (myValue+oppValue);
    }

    PhaseWeights getPhaseWeights(int occupiedSquares)
    {
        if(occupiedSquares <= 20)
            return {5.0, 25.0, 20.0, 15.0, 35.0};

        if(occupiedSquares <= 52)
            return {10.0, 15.0, 10.0, 30.0, 35.0};

        return {45.0, 10.0, 5.0, 15.0, 25.0};
    }

    const int STATIC_WEIGHTS[8][8] = {
        { 20, -3, 11,  8,  8, 11, -3, 20},
        {-3, -7, -4,  1,  1, -4, -7, -3},
        { 11, -4,  2,  2,  2,  2, -4, 11},
        {  8,  1,  2, -3, -3,  2,  1,  8},
        {  8,  1,  2, -3, -3,  2,  1,  8},
        { 11, -4,  2,  2,  2,  2, -4, 11},
        {-3, -7, -4,  1,  1, -4, -7, -3},
        { 20, -3, 11,  8,  8, 11, -3, 20}
    };

    int countCornerCloseness(const Board& board, int player)
    {
        int count = 0;
        if (board.getCell(0, 0) == EMPTY) {
            if (board.getCell(0, 1) == player) count++;
            if (board.getCell(1, 0) == player) count++;
            if (board.getCell(1, 1) == player) count++;
        }
        if (board.getCell(0, 7) == EMPTY) {
            if (board.getCell(0, 6) == player) count++;
            if (board.getCell(1, 7) == player) count++;
            if (board.getCell(1, 6) == player) count++;
        }
        if (board.getCell(7, 0) == EMPTY) {
            if (board.getCell(7, 1) == player) count++;
            if (board.getCell(6, 0) == player) count++;
            if (board.getCell(6, 1) == player) count++;
        }
        if (board.getCell(7, 7) == EMPTY) {
            if (board.getCell(7, 6) == player) count++;
            if (board.getCell(6, 7) == player) count++;
            if (board.getCell(6, 6) == player) count++;
        }
        return count;
    }

    int countFrontierDiscs(const Board& board, int player)
    {
        int count = 0;
        for (int r = 0; r < BOARD_SIZE; ++r) {
            for (int c = 0; c < BOARD_SIZE; ++c) {
                if (board.getCell(r, c) == player) {
                    bool isFrontier = false;
                    for (auto &d : DIRECTIONS) {
                        int nr = r + d[0];
                        int nc = c + d[1];
                        if (board.isInside(nr, nc) && board.getCell(nr, nc) == EMPTY) {
                            isFrontier = true;
                            break;
                        }
                    }
                    if (isFrontier) {
                        count++;
                    }
                }
            }
        }
        return count;
    }
}

double evaluate(const GameState& state,int maximizingPlayer, HeuristicType heuristicType)
{
    const Board& board = state.getBoard();

    int player = maximizingPlayer;
    int opp = -player;

    if(state.isTerminal())
    {
        int winner = state.getWinner();

        if(winner==player) return 1e6;
        if(winner==opp) return -1e6;

        return 0;
    }

    if (heuristicType == COIN_PARITY)
    {
        int myCoins = 0, oppCoins = 0;
        for(int r=0;r<8;r++)
        for(int c=0;c<8;c++)
        {
            int cell = board.getCell(r,c);
            if(cell==player) myCoins++;
            else if(cell==opp) oppCoins++;
        }
        return normalizedDifference(myCoins, oppCoins);
    }
    else if (heuristicType == CORNER_OCCUPANCY)
    {
        int myCorners = 0, oppCorners = 0;
        for(auto &c : CORNERS)
        {
            int val = board.getCell(c[0],c[1]);
            if(val==player) myCorners++;
            else if(val==opp) oppCorners++;
        }
        return normalizedDifference(myCorners, oppCorners);
    }
    else if (heuristicType == CORNER_CLOSENESS)
    {
        int myCloseness = countCornerCloseness(board, player);
        int oppCloseness = countCornerCloseness(board, opp);
        return -normalizedDifference(myCloseness, oppCloseness);
    }
    else if (heuristicType == MOBILITY)
    {
        int myMoves = countLegalMovesExcludingPass(board, player);
        int oppMoves = countLegalMovesExcludingPass(board, opp);
        return normalizedDifference(myMoves, oppMoves);
    }
    else if (heuristicType == STABILITY)
    {
        int myCoins = 0, oppCoins = 0;
        for(int r=0;r<8;r++)
        for(int c=0;c<8;c++)
        {
            int cell = board.getCell(r,c);
            if(cell==player) myCoins++;
            else if(cell==opp) oppCoins++;
        }

        bool myStable[BOARD_SIZE][BOARD_SIZE] = {};
        bool oppStable[BOARD_SIZE][BOARD_SIZE] = {};
        bool myUnstable[BOARD_SIZE][BOARD_SIZE] = {};
        bool oppUnstable[BOARD_SIZE][BOARD_SIZE] = {};

        markStableEdgeFromCorner(board,player,0,0,1,1,myStable);
        markStableEdgeFromCorner(board,player,0,7,1,-1,myStable);
        markStableEdgeFromCorner(board,player,7,0,-1,1,myStable);
        markStableEdgeFromCorner(board,player,7,7,-1,-1,myStable);

        markStableEdgeFromCorner(board,opp,0,0,1,1,oppStable);
        markStableEdgeFromCorner(board,opp,0,7,1,-1,oppStable);
        markStableEdgeFromCorner(board,opp,7,0,-1,1,oppStable);
        markStableEdgeFromCorner(board,opp,7,7,-1,-1,oppStable);

        markUnstableDiscs(state,player,myUnstable);
        markUnstableDiscs(state,opp,oppUnstable);

        int myStableCount = 0;
        int oppStableCount = 0;
        int myUnstableCount = 0;
        int oppUnstableCount = 0;

        for(int r=0;r<BOARD_SIZE;r++)
        for(int c=0;c<BOARD_SIZE;c++)
        {
            int cell = board.getCell(r,c);
            if(cell==player)
            {
                if(myStable[r][c]) myStableCount++;
                else if(myUnstable[r][c]) myUnstableCount++;
            }
            else if(cell==opp)
            {
                if(oppStable[r][c]) oppStableCount++;
                else if(oppUnstable[r][c]) oppUnstableCount++;
            }
        }

        if(myCoins+oppCoins!=0)
        {
            double myStabilityValue = myStableCount - myUnstableCount;
            double oppStabilityValue = oppStableCount - oppUnstableCount;
            return 100.0 * (myStabilityValue-oppStabilityValue) / (myCoins+oppCoins);
        }
        return 0.0;
    }
    else if (heuristicType == FRONTIER_DISKS)
    {
        int myFrontier = countFrontierDiscs(board, player);
        int oppFrontier = countFrontierDiscs(board, opp);
        return -normalizedDifference(myFrontier, oppFrontier);
    }
    else if (heuristicType == WEIGHT_MATRIX)
    {
        double myWeightSum = 0;
        double oppWeightSum = 0;
        for (int r = 0; r < BOARD_SIZE; ++r) {
            for (int c = 0; c < BOARD_SIZE; ++c) {
                int cell = board.getCell(r, c);
                if (cell == player) {
                    myWeightSum += STATIC_WEIGHTS[r][c];
                } else if (cell == opp) {
                    oppWeightSum += STATIC_WEIGHTS[r][c];
                }
            }
        }
        return myWeightSum - oppWeightSum;
    }
    else // DYNAMIC_PHASE
    {
        int myCoins = 0;
        int oppCoins = 0;

        for(int r=0;r<8;r++)
        for(int c=0;c<8;c++)
        {
            int cell = board.getCell(r,c);

            if(cell==player) myCoins++;
            else if(cell==opp) oppCoins++;
        }

        double parity = 0;

        if(myCoins+oppCoins!=0)
            parity = 100.0*(myCoins-oppCoins)/(myCoins+oppCoins);

        int myMoves = countLegalMovesExcludingPass(board,player);
        int oppMoves = countLegalMovesExcludingPass(board,opp);
        double actualMobility = normalizedDifference(myMoves,oppMoves);

        int myCorners = 0;
        int oppCorners = 0;

        for(auto &c : CORNERS)
        {
            int val = board.getCell(c[0],c[1]);

            if(val==player) myCorners++;
            else if(val==opp) oppCorners++;
        }

        double cornerOwnership = normalizedDifference(myCorners,oppCorners);
        double cornerAccess = normalizedDifference(
            countLegalCornerMoves(board,player),
            countLegalCornerMoves(board,opp));
        double cornerScore = 0.75 * cornerOwnership + 0.25 * cornerAccess;

        double potentialMobility = normalizedDifference(
            countPotentialMobility(board,player),
            countPotentialMobility(board,opp));

        bool myStable[BOARD_SIZE][BOARD_SIZE] = {};
        bool oppStable[BOARD_SIZE][BOARD_SIZE] = {};
        bool myUnstable[BOARD_SIZE][BOARD_SIZE] = {};
        bool oppUnstable[BOARD_SIZE][BOARD_SIZE] = {};

        markStableEdgeFromCorner(board,player,0,0,1,1,myStable);
        markStableEdgeFromCorner(board,player,0,7,1,-1,myStable);
        markStableEdgeFromCorner(board,player,7,0,-1,1,myStable);
        markStableEdgeFromCorner(board,player,7,7,-1,-1,myStable);

        markStableEdgeFromCorner(board,opp,0,0,1,1,oppStable);
        markStableEdgeFromCorner(board,opp,0,7,1,-1,oppStable);
        markStableEdgeFromCorner(board,opp,7,0,-1,1,oppStable);
        markStableEdgeFromCorner(board,opp,7,7,-1,-1,oppStable);

        markUnstableDiscs(state,player,myUnstable);
        markUnstableDiscs(state,opp,oppUnstable);

        int myStableCount = 0;
        int oppStableCount = 0;
        int myUnstableCount = 0;
        int oppUnstableCount = 0;

        for(int r=0;r<BOARD_SIZE;r++)
        for(int c=0;c<BOARD_SIZE;c++)
        {
            int cell = board.getCell(r,c);

            if(cell==player)
            {
                if(myStable[r][c]) myStableCount++;
                else if(myUnstable[r][c]) myUnstableCount++;
            }
            else if(cell==opp)
            {
                if(oppStable[r][c]) oppStableCount++;
                else if(oppUnstable[r][c]) oppUnstableCount++;
            }
        }

        double stability = 0;

        if(myCoins+oppCoins!=0)
        {
            double myStabilityValue = myStableCount - myUnstableCount;
            double oppStabilityValue = oppStableCount - oppUnstableCount;

            stability = 100.0 * (myStabilityValue-oppStabilityValue) / (myCoins+oppCoins);
        }

        PhaseWeights weights = getPhaseWeights(myCoins+oppCoins);

        return
            weights.parity * parity +
            weights.actualMobility * actualMobility +
            weights.potentialMobility * potentialMobility +
            weights.corners * cornerScore +
            weights.stability * stability;
    }
}

