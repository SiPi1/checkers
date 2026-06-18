#pragma once

#include <vector>

#include "board.h"

class BotAB {

    int evaluate(Board b);

    int miniMin(Board board, int depth, int bestFound[2]);

    int miniMax(Board board, int depth, int bestFound[2]);

    public:

    std::vector<Square> findBestMove(int depth, Board board);
};

#include "simplebot.cpp"