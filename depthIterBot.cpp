#include <iostream>
#include <vector>
#include <stdint.h>
#include <unordered_map>
#include <thread>

#include "bitmanip.h"
#include "board.h"
#include "util.h"

std::unordered_map<uint64_t, Board*> Board::allSearchedPositions;

#ifndef HIST
#define HIST
std::vector<Board> Board::history;
std::unordered_map<uint64_t, int> Board::allReachedPositions;
#endif

//+ is white winning, - is black winning
int Board::evalOld() {
    if (gameOver()) return 1000000 * (1 - (2 * (activePlayer == WHITE)));

    int materialBalance = 0;
    // int totalPieces = 0;
    uint32_t tempWhite = pieces[0];
    uint32_t tempBlack = pieces[1];
    uint32_t tempKings = kings;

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

//+ is white winning, - is black winning
int Board::evaluate() {
    if (gameOver()) return 1000000 * (1 - (2 * (activePlayer == WHITE)));

    int whiteScore = 1;// - activePlayer;
    int blackScore = 0;// + activePlayer;
    // int totalPieces = 0;
    uint32_t tempWhite = pieces[0];
    uint32_t tempBlack = pieces[1];
    uint32_t tempKings = kings;

    uint32_t centralWhite = pieces[0] & CENTRAL_SQS;
    uint32_t centralBlack = pieces[1] & CENTRAL_SQS;
    
    uint32_t centralerWhite = pieces[0] & CENTRALER_SQS;
    uint32_t centralerBlack = pieces[1] & CENTRALER_SQS;

    while ((tempWhite | tempBlack) > 0) {
        whiteScore += 
        //material
        ((nibbleLookupTable[tempWhite&15] + nibbleLookupTable[tempWhite&tempKings&15])<<3)
        //central material
        + ((nibbleLookupTable[centralWhite&15] + nibbleLookupTable[centralerWhite&15])<<1);

        blackScore += 
        //material
        ((nibbleLookupTable[tempBlack&15] + nibbleLookupTable[tempBlack&tempKings&15])<<3)
        //central material
        + ((nibbleLookupTable[centralBlack&15] + nibbleLookupTable[centralerBlack&15])<<1);

        // totalPieces += (tempWhite&1) + (tempBlack&1) + (tempKings&1);

        tempWhite = tempWhite>>4;
        tempBlack = tempBlack>>4;
        tempKings = tempKings>>4;

        centralWhite = centralWhite>>4;
        centralBlack = centralBlack>>4;
        centralerWhite = centralerWhite>>4;
        centralerBlack = centralerBlack>>4;
    }   

    return (whiteScore - blackScore);
}

int Board::iterateMax(int depth, int alpha, int beta, std::unordered_map<uint64_t, int>* reachedPos) {
    if (evaluation == 1000000 || evaluation == -1000000 || (evaluation == 0 && continuations.size() == 0)) 
        return evaluation;

    while (this->depth < depth) {
        int maxEval = -100000000;

        if (this->continuations.size() == 0) {

            std::vector<std::vector<Square>> allMoves = getAllMoves();
            for (int i = 0; i < allMoves.size(); i++) {
                
                Board* cont = new Board(branch(allMoves[i]));
                uint64_t hash = cont->hash();
                
                if (allSearchedPositions.count(hash) == 0) {
                    cont->evaluation = cont->evaluate();
                    allSearchedPositions.insert({hash, cont});
                }
                else {
                    // if (cont->isEquivalent(*allSearchedPositions[cont->hash()])) {

                    if (reachedPos->count(hash) == 0) {
                        cont = allSearchedPositions[hash];
                    }
                    else {
                        cont->evaluation = 0;//this misses for some reason
                    }

                    // } else {
                    //     cont->evaluation = cont->evaluate();
                    //     std::cout 
                    //     << "\nTRANSPOSE MISS: w:" << cont->pieces[0] 
                    //     << " b:" << cont->pieces[1] 
                    //     << " k: " << cont->kings 
                    //     << " h:" << cont->hash() 
                    //     << " hk:" << hasher(std::to_string(cont->kings));
                    // }
                }

                if (cont->evaluation > maxEval) {
                    maxEval = cont->evaluation;
                    continuations.insert(continuations.begin(), cont);
                }
                else {
                    continuations.emplace_back(cont);
                }
            }
        }

        else {
            // if (((depth&1) == 1) && (depth != 1) && ((kings&pieces[0]) != 0) && ((kings&pieces[1]) != 0)) {]
                reachedPos->insert({hash(), 1});
            // }
            for (int i = 0; i < continuations.size(); i++) {
                int eval = continuations[i]->iterateMin(this->depth, alpha, beta, reachedPos);
                if (eval > maxEval) {
                    maxEval = eval;
                    if (eval > alpha) {
                        alpha = eval;
                    }
                    std::iter_swap(continuations.begin(), continuations.begin() + i);
                }
                if (eval >= beta) {
                    i = continuations.size();
                }
            }
            reachedPos->erase(hash());
        }

        this->depth++;
        this->evaluation = maxEval;
    }
    return this->evaluation;
}

int Board::iterateMin(int depth, int alpha, int beta, std::unordered_map<uint64_t, int>* reachedPos) {
    if (evaluation == 1000000 || evaluation == -1000000 || (evaluation == 0 && continuations.size() == 0)) 
        return evaluation;

    while (this->depth < depth) {
        int minEval = 100000000;

        if (this->continuations.size() == 0) {

            std::vector<std::vector<Square>> allMoves = getAllMoves();
            for (int i = 0; i < allMoves.size(); i++) {
                
                Board* cont = new Board(branch(allMoves[i]));
                uint64_t hash = cont->hash();
                
                if (allSearchedPositions.count(hash) == 0) {
                    cont->evaluation = cont->evaluate();
                    allSearchedPositions.insert({hash, cont});
                }
                else {
                    // if (cont->isEquivalent(*allSearchedPositions[cont->hash()])) {
                    
                    if (reachedPos->count(hash) == 0) {
                        cont = allSearchedPositions[hash];
                    }
                    else {
                        cont->evaluation = 0;
                    }

                    // } else {
                    //     cont->evaluation = cont->evaluate();
                    //     std::cout 
                    //     << "\nTRANSPOSE MISS: w:" << cont->pieces[0] 
                    //     << " b:" << cont->pieces[1] 
                    //     << " k: " << cont->kings 
                    //     << " h:" << cont->hash() 
                    //     << " hk:" << hasher(std::to_string(cont->kings));
                    // }
                }

                if (cont->evaluation < minEval) {
                    minEval = cont->evaluation;
                    continuations.insert(continuations.begin(), cont);
                }
                else {
                    continuations.emplace_back(cont);
                }
            }
        }

        else {
            // if (((depth&1) == 1) && (depth != 1) && ((kings&pieces[0]) != 0) && ((kings&pieces[1]) != 0)) {
                reachedPos->insert({hash(), 1});
            // }
            for (int i = 0; i < continuations.size(); i++) {
                int eval = continuations[i]->iterateMax(this->depth, alpha, beta, reachedPos);
                if (eval < minEval) {
                    minEval = eval;
                    if (eval < beta) {
                        beta = eval;
                    }
                    std::iter_swap(continuations.begin(), continuations.begin() + i);
                }
                if (eval <= alpha) {
                    i = continuations.size();
                }
            }
            reachedPos->erase(hash());
        }

        this->depth++;
        this->evaluation = minEval;
    }
    return this->evaluation;
}

int Board::iterateMaxThreaded(int depth, int alpha, int beta, std::unordered_map<uint64_t, int>* reachedPos, std::unordered_map<uint64_t, int>* occupiedPos) {
    if (evaluation == 1000000 || evaluation == -1000000 || (evaluation == 0 && continuations.size() == 0)) 
        return evaluation;

    while (this->depth < depth) {
        int maxEval = -100000000;

        if (this->continuations.size() == 0) {

            std::vector<std::vector<Square>> allMoves = getAllMoves();
            for (int i = 0; i < allMoves.size(); i++) {
                
                Board* cont = new Board(branch(allMoves[i]));
                uint64_t hash = cont->hash();
                
                if (allSearchedPositions.count(hash) == 0) {
                    cont->evaluation = cont->evaluate();
                    allSearchedPositions.insert({hash, cont});
                }
                else {
                    // if (cont->isEquivalent(*allSearchedPositions[cont->hash()])) {

                    if (reachedPos->count(hash) == 0) {
                        cont = allSearchedPositions[hash];
                    }
                    else {
                        cont->evaluation = 0;//this misses for some reason
                    }

                    // } else {
                    //     cont->evaluation = cont->evaluate();
                    //     std::cout 
                    //     << "\nTRANSPOSE MISS: w:" << cont->pieces[0] 
                    //     << " b:" << cont->pieces[1] 
                    //     << " k: " << cont->kings 
                    //     << " h:" << cont->hash() 
                    //     << " hk:" << hasher(std::to_string(cont->kings));
                    // }
                }

                if (cont->evaluation > maxEval) {
                    maxEval = cont->evaluation;
                    continuations.insert(continuations.begin(), cont);
                }
                else {
                    continuations.emplace_back(cont);
                }
            }
        }

        else {
            // if (((depth&1) == 1) && (depth != 1) && ((kings&pieces[0]) != 0) && ((kings&pieces[1]) != 0)) {]
                reachedPos->insert({hash(), 1});
            // }
            for (int i = 0; i < continuations.size(); i++) {
                while (occupiedPos->count(continuations[i]->hash()) != 0) {}
                occupiedPos->insert({continuations[i]->hash(), 0});
                int eval = continuations[i]->iterateMinThreaded(this->depth, alpha, beta, reachedPos, occupiedPos);
                occupiedPos->erase(continuations[i]->hash());

                if (eval > maxEval) {
                    maxEval = eval;
                    if (eval > alpha) {
                        alpha = eval;
                    }
                    std::iter_swap(continuations.begin(), continuations.begin() + i);
                }
                if (eval >= beta) {
                    i = continuations.size();
                }
            }
            reachedPos->erase(hash());
        }

        this->depth++;
        this->evaluation = maxEval;
    }
    return this->evaluation;
}

int Board::iterateMinThreaded(int depth, int alpha, int beta, std::unordered_map<uint64_t, int>* reachedPos, std::unordered_map<uint64_t, int>* occupiedPos) {
    if (evaluation == 1000000 || evaluation == -1000000 || (evaluation == 0 && continuations.size() == 0)) 
        return evaluation;

    while (this->depth < depth) {
        int minEval = 100000000;

        if (this->continuations.size() == 0) {

            std::vector<std::vector<Square>> allMoves = getAllMoves();
            for (int i = 0; i < allMoves.size(); i++) {
                
                Board* cont = new Board(branch(allMoves[i]));
                uint64_t hash = cont->hash();
                
                if (allSearchedPositions.count(hash) == 0) {
                    cont->evaluation = cont->evaluate();
                    allSearchedPositions.insert({hash, cont});
                }
                else {
                    // if (cont->isEquivalent(*allSearchedPositions[cont->hash()])) {
                    
                    if (reachedPos->count(hash) == 0) {
                        cont = allSearchedPositions[hash];
                    }
                    else {
                        cont->evaluation = 0;
                    }

                    // } else {
                    //     cont->evaluation = cont->evaluate();
                    //     std::cout 
                    //     << "\nTRANSPOSE MISS: w:" << cont->pieces[0] 
                    //     << " b:" << cont->pieces[1] 
                    //     << " k: " << cont->kings 
                    //     << " h:" << cont->hash() 
                    //     << " hk:" << hasher(std::to_string(cont->kings));
                    // }
                }

                if (cont->evaluation < minEval) {
                    minEval = cont->evaluation;
                    continuations.insert(continuations.begin(), cont);
                }
                else {
                    continuations.emplace_back(cont);
                }
            }
        }

        else {
            // if (((depth&1) == 1) && (depth != 1) && ((kings&pieces[0]) != 0) && ((kings&pieces[1]) != 0)) {
                reachedPos->insert({hash(), 1});
            // }
            for (int i = 0; i < continuations.size(); i++) {
                while (occupiedPos->count(continuations[i]->hash()) != 0) {}
                occupiedPos->insert({continuations[i]->hash(), 0});
                int eval = continuations[i]->iterateMaxThreaded(this->depth, alpha, beta, reachedPos, occupiedPos);
                occupiedPos->erase(continuations[i]->hash());

                if (eval < minEval) {
                    minEval = eval;
                    if (eval < beta) {
                        beta = eval;
                    }
                    std::iter_swap(continuations.begin(), continuations.begin() + i);
                }
                if (eval <= alpha) {
                    i = continuations.size();
                }
            }
            reachedPos->erase(hash());
        }

        this->depth++;
        this->evaluation = minEval;
    }
    return this->evaluation;
}

// int quiesenceMax(int depth, int alpha, int beta) {

// }

// int quiesenceMin(int depth, int alpha, int beta) {
    
// }

Board Board::findBestContinuation(int depth) {
    std::cout << "\nBranched Iterations: " << depth - this->depth;


    std::unordered_map<uint64_t, int> occupiedPos;
    std::unordered_map<uint64_t, int> r = allReachedPositions;

    if (this->depth == 0) {
        if (activePlayer == WHITE) {
        iterateMax(depth-2, -100000000, 100000000, &r);
        // iterateMax(depth, -100000000, 100000000, &r);
        // quiesenceMax(depth, -100000000, 100000000);
    }
    else {
        iterateMin(depth-2, -100000000, 100000000, &r);
        // iterateMin(depth, -100000000, 100000000, &r);
        // quiesenceMin(depth, -100000000, 100000000);
    }
    }

    std::atomic<int> alpha = -100000000;
    std::atomic<int> beta = 100000000;
    std::atomic<int> threadCount = 1;

    auto iterate = 
        activePlayer == WHITE
            ? [](
                std::vector<Board*> continuations, 
                int startingPos, 
                int depth, 
                std::atomic<int> *alpha, 
                std::atomic<int> *beta, 
                std::unordered_map<uint64_t, int>* reachedPos,
                std::unordered_map<uint64_t, int>* occupiedPos,
                std::atomic<int> *threadCount) {

                for (int i = startingPos; i < continuations.size(); i += threadCount->load()) {
                    int eval = continuations[i]->iterateMinThreaded(depth-1, alpha->load(), beta->load(), reachedPos, occupiedPos);
                    if (eval < beta->load()) {
                        beta->store(eval);
                    }
                }
            }
            : [](
                std::vector<Board*> continuations, 
                int startingPos, 
                int depth, 
                std::atomic<int> *alpha, 
                std::atomic<int> *beta, 
                std::unordered_map<uint64_t, int>* reachedPos,
                std::unordered_map<uint64_t, int>* occupiedPos,
                std::atomic<int> *threadCount) {

                for (int i = startingPos; i < continuations.size(); i += threadCount->load()) {
                    int eval = continuations[i]->iterateMaxThreaded(depth-1, alpha->load(), beta->load(), reachedPos, occupiedPos);
                    if (eval > alpha->load()) {
                        alpha->store(eval);
                    }
                }
            };

    std::thread thr(
        iterate, 
        continuations, 
        threadCount.load()-1, 
        depth, 
        &alpha, 
        &beta, 
        new std::unordered_map<uint64_t, int>(allReachedPositions), 
        &occupiedPos, 
        &threadCount);

    threadCount++;
    

    if (continuations.size() > threadCount.load()) {
        iterate(continuations, 
            threadCount.load()-1, 
            depth, 
            &alpha, 
            &beta, 
            new std::unordered_map<uint64_t, int>(allReachedPositions), 
            &occupiedPos, 
            &threadCount);
    }

    thr.join();

    Board bestCont;
    double bestEval = 100000000 * (1-(2*(activePlayer==WHITE)));

    if (activePlayer == WHITE) {
        for (Board* cont : continuations) {
            if (allReachedPositions.count(cont->hash()) != 0) {
                cont->evaluation = 0;
            }//weird edge case prevention
            // if a transposed position would lead to a new repetition and the eval doesn't catch it, this does.
            double eval = cont->evaluation;
            if (eval > bestEval) {
                bestEval = eval;
                bestCont = (*cont);
            }
        }
    }
    else {
        for (Board* cont : continuations) {
            if (allReachedPositions.count(cont->hash()) != 0) {
                cont->evaluation = 0;
            }
            double eval = cont->evaluation;
            if (eval < bestEval) {
                bestEval = eval;
                bestCont = (*cont);
            }
        }
    }

    if (bestCont.evaluation == 0 && bestCont.continuations.size() == 0) {
        bestCont = *allSearchedPositions[bestCont.hash()];
    }//Bot detects repetition by marking 0 continuations. If it takes that branch, this adds them back.
    
    std::cout << "\nBranched Eval: " << bestEval/8
                << "\nBranched Depth: " << this->depth;

    allReachedPositions[hash()]++;

    return bestCont;
}