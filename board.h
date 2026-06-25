#pragma once

#include <vector>
#include <stdint.h>
#include <string>
#include <unordered_map>
#include <random>
#include <atomic>

#include "bitmanip.h"

class Board {
  public:

    static std::hash<std::string> hasher;
    static std::unordered_map<uint64_t, Board*> allSearchedPositions;//potentially make this atomic
    static std::unordered_map<uint64_t, int> allReachedPositions;
    static std::vector<Board> history;

    uint32_t pieces[2] = {(1<<12)-1, (4293918720U)};//trust ig - used to be ~((1<<20)-1) but gnu got mad
    uint32_t kings = 0;
    int activePlayer = WHITE;

    std::vector<Board*> continuations;
    int evaluation;
    int depth = 0;
    
    Board();
    Board(uint32_t white, uint32_t black, uint32_t kings, int activePlayer);

    static Board fromData(uint32_t white, uint32_t black, uint32_t kings, int activePlayer);

    uint64_t hash();

    bool isEquivalent(Board b);//unused

    uint32_t getJumps();

    uint32_t getSlides();

    uint32_t getMoveablePieces();
    
    uint32_t getPossibleMoves(Square piece);

    std::vector<std::vector<Square>> getSlides(Square piece);

    std::vector<std::vector<Square>> getJumps(Square piece);  

    std::vector<std::vector<Square>> getAllMoves();
    
    static bool isJump(Square start, Square end);

    static Square getJumpedSq(Square start, Square end);

    void doMove(std::vector<Square> move);

    void doMove(Square start, Square end);

    Board commitMove(std::vector<Square> move);

    Board branch(std::vector<Square> move);

    Board branch(Square start, Square end);

    Board branch();

    bool gameOver();

    bool gameOverCertain();

    int toMove();

    //+ is white winning, - is black winning
    int evalOld();

    //+ is white winning, - is black winning
    int evaluate();

    int iterateMax(int depth, int alpha, int beta, std::unordered_map<uint64_t, int>* reachedPos);

    int iterateMin(int depth, int alpha, int beta, std::unordered_map<uint64_t, int>* reachedPos);

    int iterateMaxThreaded(int depth, int alpha, int beta, std::unordered_map<uint64_t, int>* reachedPos, std::unordered_map<uint64_t, int>* occupiedPos);

    int iterateMinThreaded(int depth, int alpha, int beta, std::unordered_map<uint64_t, int>* reachedPos, std::unordered_map<uint64_t, int>* occupiedPos);

    int quiesenceMax(int depth, int alpha, int beta);

    int quiesenceMin(int depth, int alpha, int beta);

    Board findBestContinuation(int depth);
};

#include "board.cpp"
#include "depthIterBot.cpp"