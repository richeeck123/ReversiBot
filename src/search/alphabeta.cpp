#include "alphabeta.h"
#include "../evaluation/heuristics.h"
#include <limits>
#include <algorithm>
#include <chrono>
#include <unordered_map>
#include <cstdint>
#include <cmath>
#include <vector>
#include <cstdlib>
#include <ctime>

namespace
{
    constexpr double NEG_INF = -1e18;
    constexpr double POS_INF = 1e18;
    constexpr int DEFAULT_ENDGAME_SOLVER_THRESHOLD = 10;

    enum BoundType
    {
        BOUND_EXACT,
        BOUND_LOWER,
        BOUND_UPPER
    };

    struct TranspositionEntry
    {
        double value;
        int depth;
        BoundType bound;
        Move bestMove;
        bool hasBestMove;
        bool exactSearch;
    };

    struct SearchContext
    {
        int maximizingPlayer;
        bool useTimeLimit;
        bool timedOut;
        int endgameSolverThreshold;
        std::chrono::steady_clock::time_point deadline;
        std::unordered_map<std::uint64_t,TranspositionEntry> transpositionTable;
        long long nodesVisited;
        SearchAlgorithm algorithm;
        HeuristicType heuristic;
    };

    std::uint64_t splitmix64(std::uint64_t x)
    {
        x += 0x9e3779b97f4a7c15ULL;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        return x ^ (x >> 31);
    }

    std::uint64_t zobristValue(int squareIndex,int pieceIndex)
    {
        return splitmix64(0x6eed0e9da4d94a4fULL + static_cast<std::uint64_t>(squareIndex * 4 + pieceIndex));
    }

    std::uint64_t sideToMoveValue(int player)
    {
        return splitmix64(player==BLACK ? 0x123456789abcdef0ULL : 0x0fedcba987654321ULL);
    }

    bool sameMove(const Move& a,const Move& b)
    {
        return a.row==b.row && a.col==b.col;
    }

    int countEmptySquares(const Board& board)
    {
        int emptySquares = 0;

        for(int r=0;r<BOARD_SIZE;r++)
        for(int c=0;c<BOARD_SIZE;c++)
            if(board.getCell(r,c)==EMPTY)
                emptySquares++;

        return emptySquares;
    }

    int discDifference(const Board& board,int player)
    {
        int difference = 0;

        for(int r=0;r<BOARD_SIZE;r++)
        for(int c=0;c<BOARD_SIZE;c++)
        {
            int cell = board.getCell(r,c);

            if(cell==player) difference++;
            else if(cell==-player) difference--;
        }

        return difference;
    }

    double exactTerminalScore(const GameState& state,int maximizingPlayer)
    {
        int difference = discDifference(state.getBoard(),maximizingPlayer);

        if(difference>0) return 100000.0 + difference;
        if(difference<0) return -100000.0 + difference;

        return 0.0;
    }

    bool shouldUseExactSearch(const GameState& state,const SearchContext& context)
    {
        return countEmptySquares(state.getBoard()) <= context.endgameSolverThreshold;
    }

    std::uint64_t computeHash(const GameState& state)
    {
        const Board& board = state.getBoard();
        std::uint64_t hash = sideToMoveValue(state.getCurrentPlayer());

        for(int r=0;r<BOARD_SIZE;r++)
        for(int c=0;c<BOARD_SIZE;c++)
        {
            int cell = board.getCell(r,c);
            int squareIndex = r * BOARD_SIZE + c;

            if(cell==BLACK)
                hash ^= zobristValue(squareIndex,0);
            else if(cell==WHITE)
                hash ^= zobristValue(squareIndex,1);
        }

        return hash;
    }

    int movePriority(const GameState& state,const Move& move)
    {
        if(move.isPass())
            return -100000;

        static const int positionalWeights[8][8] = {
            {120,-20, 20,  5,  5, 20,-20,120},
            {-20,-40, -5, -5, -5, -5,-40,-20},
            { 20, -5, 15,  3,  3, 15, -5, 20},
            {  5, -5,  3,  3,  3,  3, -5,  5},
            {  5, -5,  3,  3,  3,  3, -5,  5},
            { 20, -5, 15,  3,  3, 15, -5, 20},
            {-20,-40, -5, -5, -5, -5,-40,-20},
            {120,-20, 20,  5,  5, 20,-20,120}
        };

        GameState next = state;
        next.applyMove(move);

        int flips = 0;
        const Board& before = state.getBoard();
        const Board& after = next.getBoard();
        int player = state.getCurrentPlayer();

        for(int r=0;r<8;r++)
        for(int c=0;c<8;c++)
            if(before.getCell(r,c)!=player && after.getCell(r,c)==player)
                flips++;

        return positionalWeights[move.row][move.col] + flips;
    }

    void orderMoves(const GameState& state,std::vector<Move>& moves,const Move* preferredMove)
    {
        std::sort(moves.begin(),moves.end(),[&](const Move& a,const Move& b){
            if(preferredMove!=nullptr)
            {
                bool aPreferred = sameMove(a,*preferredMove);
                bool bPreferred = sameMove(b,*preferredMove);

                if(aPreferred!=bPreferred)
                    return aPreferred;
            }

            return movePriority(state,a) > movePriority(state,b);
        });
    }

    bool timeExceeded(SearchContext& context)
    {
        if(!context.useTimeLimit)
            return false;

        if(std::chrono::steady_clock::now() < context.deadline)
            return false;

        context.timedOut = true;
        return true;
    }

    // MCTS Implementation helper structures
    struct MCTSNode
    {
        GameState state;
        Move move;
        MCTSNode* parent;
        std::vector<MCTSNode*> children;
        std::vector<Move> unexpandedMoves;
        double wins;
        int visits;

        MCTSNode(const GameState& s, const Move& m, MCTSNode* p)
            : state(s), move(m), parent(p), wins(0.0), visits(0)
        {
            unexpandedMoves = state.getLegalMoves();
        }

        ~MCTSNode()
        {
            for (auto child : children)
            {
                delete child;
            }
        }

        bool isFullyExpanded() const
        {
            return unexpandedMoves.empty();
        }

        bool isTerminal() const
        {
            return state.isTerminal();
        }
    };

    MCTSNode* bestUCB1(MCTSNode* node)
    {
        MCTSNode* bestChild = nullptr;
        double bestScore = -1e9;
        double parentVisitsLog = (node->visits > 0) ? std::log(node->visits) : 0.0;

        for (auto child : node->children)
        {
            double winRatio = 0.0;
            if (child->visits > 0)
            {
                winRatio = child->wins / child->visits;
            }

            double ucb1 = winRatio + 1.414 * std::sqrt(parentVisitsLog / (child->visits + 1e-6));
            if (ucb1 > bestScore)
            {
                bestScore = ucb1;
                bestChild = child;
            }
        }
        return bestChild;
    }

    MCTSNode* expand(MCTSNode* node)
    {
        if (node->unexpandedMoves.empty())
            return node;

        int idx = std::rand() % node->unexpandedMoves.size();
        Move m = node->unexpandedMoves[idx];
        node->unexpandedMoves.erase(node->unexpandedMoves.begin() + idx);

        GameState nextState = node->state;
        nextState.applyMove(m);

        MCTSNode* child = new MCTSNode(nextState, m, node);
        node->children.push_back(child);
        return child;
    }

    MCTSNode* select(MCTSNode* node)
    {
        while (!node->isTerminal())
        {
            if (!node->isFullyExpanded())
            {
                return expand(node);
            }
            else
            {
                if (node->children.empty())
                    return node;
                node = bestUCB1(node);
            }
        }
        return node;
    }

    int simulate(GameState state)
    {
        while (!state.isTerminal())
        {
            auto moves = state.getLegalMoves();
            if (moves.empty())
                break;
            int idx = std::rand() % moves.size();
            state.applyMove(moves[idx]);
        }
        return state.getWinner();
    }

    void backpropagate(MCTSNode* node, int winner)
    {
        while (node != nullptr)
        {
            node->visits++;
            if (node->parent != nullptr)
            {
                int mover = node->parent->state.getCurrentPlayer();
                if (winner == mover)
                {
                    node->wins += 1.0;
                }
                else if (winner == EMPTY)
                {
                    node->wins += 0.5;
                }
            }
            node = node->parent;
        }
    }
}

double alphabeta(GameState state,int depth,double alpha,double beta,bool maximizing,SearchContext& context)
{
    context.nodesVisited++;
    if(timeExceeded(context))
        return evaluate(state,context.maximizingPlayer,context.heuristic);

    if(state.isTerminal())
        return exactTerminalScore(state,context.maximizingPlayer);

    bool exactSearch = shouldUseExactSearch(state,context);

    if(depth==0 && !exactSearch)
        return evaluate(state,context.maximizingPlayer,context.heuristic);

    std::uint64_t hash = computeHash(state);
    Move preferredMove;
    const Move* preferredMovePtr = nullptr;
    double originalAlpha = alpha;
    double originalBeta = beta;

    auto tableEntry = context.transpositionTable.find(hash);

    if(tableEntry!=context.transpositionTable.end())
    {
        const TranspositionEntry& entry = tableEntry->second;

        if(entry.hasBestMove)
        {
            preferredMove = entry.bestMove;
            preferredMovePtr = &preferredMove;
        }

        if(entry.exactSearch || (!exactSearch && entry.depth >= depth))
        {
            if(entry.bound==BOUND_EXACT)
                return entry.value;

            if(entry.bound==BOUND_LOWER)
                alpha = std::max(alpha,entry.value);
            else if(entry.bound==BOUND_UPPER)
                beta = std::min(beta,entry.value);

            if(alpha>=beta)
                return entry.value;
        }
    }

    auto moves = state.getLegalMoves();
    orderMoves(state,moves,preferredMovePtr);
    Move bestMove = moves[0];
    bool searchedChild = false;

    if(maximizing)
    {
        double value = NEG_INF;

        for(auto m : moves)
        {
            GameState next = state;
            next.applyMove(m);

            double childScore = alphabeta(next,std::max(depth-1,0),alpha,beta,false,context);

            if(childScore>value)
            {
                value=childScore;
                bestMove = m;
            }

            alpha = std::max(alpha,value);
            searchedChild = true;

            if(context.timedOut || alpha>=beta)
                break;
        }

        if(!context.timedOut && searchedChild)
        {
            BoundType bound = BOUND_EXACT;

            if(value<=originalAlpha) bound = BOUND_UPPER;
            else if(value>=originalBeta) bound = BOUND_LOWER;

            context.transpositionTable[hash] = {
                value,
                depth,
                bound,
                bestMove,
                true,
                exactSearch
            };
        }

        return value;
    }
    else
    {
        double value = POS_INF;

        for(auto m : moves)
        {
            GameState next = state;
            next.applyMove(m);

            double childScore = alphabeta(next,std::max(depth-1,0),alpha,beta,true,context);

            if(childScore<value)
            {
                value=childScore;
                bestMove = m;
            }

            beta = std::min(beta,value);
            searchedChild = true;

            if(context.timedOut || beta<=alpha)
                break;
        }

        if(!context.timedOut && searchedChild)
        {
            BoundType bound = BOUND_EXACT;

            if(value<=originalAlpha) bound = BOUND_UPPER;
            else if(value>=originalBeta) bound = BOUND_LOWER;

            context.transpositionTable[hash] = {
                value,
                depth,
                bound,
                bestMove,
                true,
                exactSearch
            };
        }

        return value;
    }
}

Move searchBestMove(GameState state,int depth,SearchContext& context)
{
    std::uint64_t rootHash = computeHash(state);
    auto moves = state.getLegalMoves();
    Move preferredMove;
    const Move* preferredMovePtr = nullptr;
    auto tableEntry = context.transpositionTable.find(rootHash);

    if(tableEntry!=context.transpositionTable.end() && tableEntry->second.hasBestMove)
    {
        preferredMove = tableEntry->second.bestMove;
        preferredMovePtr = &preferredMove;
    }

    orderMoves(state,moves,preferredMovePtr);

    Move bestMove = moves[0];
    double bestScore = NEG_INF;
    bool completedAnyMove = false;

    for(auto m : moves)
    {
        if(timeExceeded(context))
            break;

        GameState next = state;
        next.applyMove(m);

        double score = alphabeta(next, std::max(depth-1,0), NEG_INF, POS_INF, false, context);

        if(context.timedOut)
            break;

        if(score>bestScore)
        {
            bestScore=score;
            bestMove=m;
        }

        completedAnyMove = true;
    }

    if(!completedAnyMove)
        return moves[0];

    context.transpositionTable[rootHash] = {
        bestScore,
        depth,
        BOUND_EXACT,
        bestMove,
        true,
        shouldUseExactSearch(state,context)
    };

    return bestMove;
}

Move findBestMove(GameState state,int depth, SearchAlgorithm algo, HeuristicType heur)
{
    if (algo == MCTS)
    {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        MCTSNode* root = new MCTSNode(state, Move(-1, -1), nullptr);
        long long iterations = depth * 2000;
        for (long long i = 0; i < iterations; ++i)
        {
            MCTSNode* selected = select(root);
            int winner = simulate(selected->state);
            backpropagate(selected, winner);
        }

        MCTSNode* bestChild = nullptr;
        int maxVisits = -1;
        for (auto child : root->children)
        {
            if (child->visits > maxVisits)
            {
                maxVisits = child->visits;
                bestChild = child;
            }
        }

        Move bestMove = (bestChild != nullptr) ? bestChild->move : root->state.getLegalMoves()[0];
        delete root;
        return bestMove;
    }

    SearchContext context = {
        state.getCurrentPlayer(),
        false,
        false,
        DEFAULT_ENDGAME_SOLVER_THRESHOLD,
        std::chrono::steady_clock::now(),
        {},
        0,
        algo,
        heur
    };

    context.transpositionTable.reserve(200000);

    return searchBestMove(state,depth,context);
}

Move findBestMoveIterative(GameState state,int minDepth,int maxDepth,int timeBudgetMs,int endgameSolverThreshold, SearchAlgorithm algo, HeuristicType heur, long long* outNodes, double* outScore)
{
    auto moves = state.getLegalMoves();

    if(moves.size()==1)
    {
        if (outNodes != nullptr) *outNodes = 1;
        if (outScore != nullptr) {
            GameState next = state;
            next.applyMove(moves[0]);
            *outScore = evaluate(next, state.getCurrentPlayer(), heur);
        }
        return moves[0];
    }

    if (algo == MCTS)
    {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        auto startTime = std::chrono::steady_clock::now();
        auto deadline = startTime + std::chrono::milliseconds(timeBudgetMs);

        MCTSNode* root = new MCTSNode(state, Move(-1, -1), nullptr);

        long long iterations = 0;
        while (std::chrono::steady_clock::now() < deadline)
        {
            MCTSNode* selected = select(root);
            int winner = simulate(selected->state);
            backpropagate(selected, winner);
            iterations++;
        }

        MCTSNode* bestChild = nullptr;
        int maxVisits = -1;
        for (auto child : root->children)
        {
            if (child->visits > maxVisits)
            {
                maxVisits = child->visits;
                bestChild = child;
            }
        }

        Move bestMove = (bestChild != nullptr) ? bestChild->move : root->state.getLegalMoves()[0];

        if (outNodes != nullptr)
            *outNodes = iterations;

        if (outScore != nullptr)
        {
            GameState next = state;
            next.applyMove(bestMove);
            *outScore = evaluate(next, state.getCurrentPlayer(), heur);
        }

        delete root;
        return bestMove;
    }

    SearchContext context = {
        state.getCurrentPlayer(),
        true,
        false,
        endgameSolverThreshold,
        std::chrono::steady_clock::now() + std::chrono::milliseconds(timeBudgetMs),
        {},
        0,
        algo,
        heur
    };

    context.transpositionTable.reserve(400000);

    Move bestMove = moves[0];

    for(int depth=minDepth; depth<=maxDepth; depth++)
    {
        Move candidate = searchBestMove(state,depth,context);

        if(context.timedOut)
            break;

        bestMove = candidate;
    }

    if (outNodes != nullptr)
        *outNodes = context.nodesVisited;

    if (outScore != nullptr)
    {
        GameState next = state;
        next.applyMove(bestMove);
        *outScore = evaluate(next, state.getCurrentPlayer(), heur);
    }

    return bestMove;
}
