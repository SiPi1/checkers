#include <iostream>
#include <vector>
#include <stdint.h>
#include <string>
#include <unordered_map>
#include <random>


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

// TODO: write 'input' function. Takes in a list of possible inputs and waits for one. If possible inputs are 1, takes in an input to nowhere.
// TODO: Consider replacing addition with or operators? Comes into play in finding moveable pieces, but might also come up elsewhere
class Board;

class Board {
  public:
    uint32_t pieces[2] = {(1<<12)-1, (4293918720U)};//trust ig - used to be ~((1<<20)-1) but gnu got mad
    uint32_t kings = 0;
    int activePlayer = WHITE;
    
    Board() {

    };
    Board(uint32_t white, uint32_t black, uint32_t kings, int activePlayer) {
        this->pieces[WHITE] = white;
        this->pieces[BLACK] = black;
        this->kings = kings;
        this->activePlayer = activePlayer;
    }

    static Board fromData(uint32_t white, uint32_t black, uint32_t kings, int activePlayer) {
        return Board(white, black, kings, activePlayer);
    }

    std::string toString(uint32_t highlight) {
        uint32_t tempWhite = pieces[WHITE];
        uint32_t tempBlack = pieces[BLACK];
        uint32_t tempKings = kings;
        std::string str = "";

        for (int i = 0; i < 8; i++) {
            str += "\n";
            str += ('1' + (7-i));
            str += ((i & 1) ? "    -  " : "    ");

            for (int j = 0; j < 4; j++) {
                str +=
                 static_cast<char>(
                        ('o' * (tempBlack&1)) //if current black bit, print black piece
                        + ('x' * (tempWhite&1)) //if current white bit, print white piece
                        + ((('A' - 'a') * (tempKings&1))) //if current bit is a king, capitalize
                        + (' ' * ((~tempBlack)&(~tempWhite)&1))); //else, print nothing
                str += highlight&1 ? "!" : " ";
                str += ((i & 1) && j==3 ? "" : " -  ");

                //advance bits
                tempWhite = tempWhite>>1;
                tempBlack = tempBlack>>1;
                tempKings = tempKings>>1;
                highlight = highlight>>1;

            }
        }
        
        str += "\n\n     a  b  c  d  e  f  g  h\n\n";
        return str;
    }

    std::string toString() {
        return toString(0);
    }

    int evaluate() {

        int materialBalance = 0;
        // int totalPieces = 0;
        int centralPieceBalance = 0;
        uint32_t tempWhite = pieces[0];
        uint32_t tempBlack = pieces[1];
        uint32_t tempKings = kings & CENTRAL_SQS;

        //only boosts king scores with activity. Rudimentary.
        //there was a pos where the bot would js flop back n forth ig idk

        while ((tempWhite | tempBlack | tempKings) > 0) {
            materialBalance += 
            //pieces
            ((tempWhite&1) - (tempBlack&1))
            //kings
            + ((tempKings&1) * (1 - (2*(tempBlack&1))));

            // totalPieces += (tempWhite&1) + (tempBlack&1) + (tempKings&1);

            tempWhite = tempWhite>>1;
            tempBlack = tempBlack>>1;
            tempKings = tempKings>>1;
        }

        // double difference = (materialBalance != 0) * (pieces[0] - pieces[1]) * (1 - (2*(pieces[0] < pieces[1])));
        // float weightedDifference = (difference / (1U<<31));

        return (materialBalance);// + (weightedDifference * (1 - (2*(materialBalance < 0))));
    }
    
};

int main() {
    uint32_t white;
    uint32_t black;
    uint32_t kings;
    while (true) {
        std::cout << "\nEnter white: ";
        std::cin >> white;
        std::cout << "\nEnter black: ";
        std::cin >> black;
        std::cout << "\nEnter kings: ";
        std::cin >> kings;
        std::cout << Board::fromData(white, black, kings, 0).toString()
                 << "Material balance: " << Board::fromData(white, black, kings, 0).evaluate() << "\n";
    }
}