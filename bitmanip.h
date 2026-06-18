#pragma once

#define WHITE 0
#define BLACK 1

#define FIRST_ROW ((1U<<4)-1)
#define LAST_ROW (~((1U<<28)-1U))

#define ROW_1 FIRST_ROW
#define ROW_2 (ROW_1<<4)
#define ROW_3 (ROW_2<<4)
#define ROW_4 (ROW_3<<4)
#define ROW_5 (ROW_4<<4)
#define ROW_6 (ROW_5<<4)
#define ROW_7 (ROW_6<<4)
#define ROW_8 LAST_ROW

#define PROMOTION_SQUARES (FIRST_ROW | LAST_ROW)

#define EVEN_ROWS (FIRST_ROW + (FIRST_ROW<<8) + (FIRST_ROW<<16) + (FIRST_ROW<<24))
#define ODD_ROWS (~EVEN_ROWS)

#define LEFT_EDGE (1U + (1U<<8) + (1U<<16) + (1U<<24))
#define RIGHT_EDGE (LEFT_EDGE<<7)

#define COL_1 LEFT_EDGE
#define COL_2 (COL_1<<4)
#define COL_3 (COL_1<<1)
#define COL_4 (COL_2<<1)
#define COL_5 (COL_3<<1)
#define COL_6 (COL_4<<1)
#define COL_7 (COL_5<<1)
#define COL_8 RIGHT_EDGE

#define CENTRAL_SQS (~(FIRST_ROW | LAST_ROW | LEFT_EDGE | RIGHT_EDGE))
#define CENTRALER_SQS ((3<<9) + (3<<13) + (3<<17) + (3<<21))

#include <stdint.h>
#include <string>

const static int nibbleLookupTable[16] = {0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4};

uint32_t transformBits(uint32_t bit, bool left, bool down);

class Square {
  public:
    uint32_t bit = 0;

    uint32_t getBit();

    int getRow();

    int getCol();

    static Square fromStr(std::string str);

    static Square fromBit(uint32_t board);

    static Square fromCoords(int row, int col);

    Square transform(bool left, bool down);
};

#include "bitmanip.cpp"