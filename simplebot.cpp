#include "simplebot.h"

int BotAB::evaluate(Board b) {
    if (b.gameOver()) return 1000000 * (1 - (2 * (b.toMove() == WHITE)));

    int materialBalance = 0;
    // int totalPieces = 0;
    uint32_t tempWhite = b.pieces[0];
    uint32_t tempBlack = b.pieces[1];
    uint32_t tempKings = b.kings;

    while ((tempWhite | tempBlack | tempKings) > 0) {
        materialBalance += 
        //pieces
        (nibbleLookupTable[tempWhite&15] - nibbleLookupTable[tempBlack&15])
        //kings
        + (nibbleLookupTable[tempWhite&tempKings&15] - nibbleLookupTable[tempBlack&tempKings&15]);

        // totalPieces += (tempWhite&1) + (tempBlack&1) + (tempKings&1);

        tempWhite = tempWhite>>4;
        tempBlack = tempBlack>>4;
        tempKings = tempKings>>4;
    }   

    return (materialBalance);
}

int BotAB::miniMin(Board board, int depth, int bestFound[2]) {
    if (depth <= 0 || board.gameOver()) return evaluate(board);

    std::vector<std::vector<Square>> allMoves = board.getAllMoves();
    int bestEval = 1000000;

    for (std::vector<Square> move : allMoves) {
        int score = miniMax(board.branch(move), depth-1, bestFound);
        if (score < bestEval) {
            bestEval = score;
            if (score < bestFound[BLACK]) {
                bestFound[BLACK] = score;
            }
        }
        if (score > bestFound[WHITE]) {
            return score;
        }
    }
    return bestEval;
}

int BotAB::miniMax(Board board, int depth, int bestFound[2]) {
    if (depth <= 0 || board.gameOver()) return evaluate(board);
    
    std::vector<std::vector<Square>> allMoves = board.getAllMoves();
    int bestEval = -1000000;

    for (std::vector<Square> move : allMoves) {
        int score = miniMin(board.branch(move), depth-1, bestFound);
        if (score > bestEval) {
            bestEval = score;
            if (score > bestFound[WHITE]) {
                bestFound[WHITE] = score;
            }
        }
        if (score < bestFound[BLACK]) {
            return score;
        }
    }
    return bestEval;
    
}

std::vector<Square> BotAB::findBestMove(int depth, Board board) {
    int bestFoundInits[2] = {-1000000, 1000000};
    std::vector<std::vector<Square>> allMoves = board.getAllMoves();

    std::vector<Square> bestMove = allMoves[0];
    if (board.toMove() == WHITE) {
        int bestEval = -1000000;

        for (std::vector<Square> move : allMoves) {
            int score = miniMin(board.branch(move), depth-1, bestFoundInits);// * (1 - (2*(activePlayer == BLACK)));
            if (score > bestEval) {
                bestEval = score;
                bestMove = move;
            }
        }
        // std::cout << "\nAB Eval: " << bestEval;
    }
    else {
        int bestEval = 1000000;

        for (std::vector<Square> move : allMoves) {
            int score = miniMax(board.branch(move), depth-1, bestFoundInits);// * (1 - (2*(activePlayer == BLACK)));
            if (score < bestEval) {
                bestEval = score;
                bestMove = move;
            }
        }
        // std::cout << "\nAB Eval: " << bestEval;
    }

    return bestMove;
}
