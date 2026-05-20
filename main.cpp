#include <iostream>
#include <vector>
#include <stdint.h>
#include <string>

class Square {
    public:
        int row;
        int col;

        uint32_t getBit() {
            return (1<<(row*4 + col));
        }

        static Square fromStr(std::string str) {
            Square square;
            square.col = str.data()[0] - 'a';
            square.row = str.data()[1] - '1';
            return square;
        }
};

class Board {
    uint32_t white = (1<<12)-1;
    uint32_t black = ~((1<<20)-1);
    uint32_t kings = 1<<6;

    public:
    void print() {
        uint32_t tempWhite = white;
        uint32_t tempBlack = black;
        uint32_t tempKings = kings;

        for (int i = 0; i < 8; i++) {
            std::cout << ((i & 1) ? " - " : " ");

            for (int i = 0; i < 4; i++) {
                std::cout 
                    << static_cast<char>(
                        ('b' * (tempBlack&1)) //if current black bit, print black piece
                        + ('w' * (tempWhite&1)) //if current white bit, print white piece
                        + ((('B' - 'b') * (tempKings&1))) //if current bit is a king, capitalize
                        + (' ' * ((~tempBlack)&(~tempWhite)&1))) //else, print nothing
                    << " - ";

                //advance bits
                tempWhite = tempWhite>>1;
                tempBlack = tempBlack>>1;
                tempKings = tempKings>>1;
            }
            std::cout << "\n";
        }
    }

    void doMove(std::vector<Square> move) {
        for (int i = 0; i < move.size()-1; i++) {


            if (white & move[i].getBit()) {
                white = white ^ move[i].getBit();
                white = white | move[i+1].getBit();

                if ((3 + move[i].row - move[i+1].row) & 1) {
                    std::cout << "Jump!\n";
                }

            }
            else if (black & move[i].getBit()) {
                black = black ^ move[i].getBit();
                black = black | move[i+1].getBit();

                if ((3 + move[i].row - move[i+1].row) & 1) {
                    std::cout << "Jump!\n";
                }

            }
            if (kings & move[i].getBit()) {
                kings = kings ^ move[i].getBit();
                kings = kings | move[i+1].getBit();
            }
        }
    }

    bool gameOver() {
        return !(white && black); // && this->moves().size() > 0;
    }

};

int main() {
    Board board;
    std::string in;
    std::vector<Square> userMove;
    
    while (!board.gameOver()) {
        board.print();
        in = "";
        userMove.clear();

        while (in != "done") {
            std::cout << "Do a move: ";
            std::cin >> in;
            if (in != "done") {
                userMove.emplace_back(Square::fromStr(in));
            }
        }
        board.doMove(userMove);        
    }
}