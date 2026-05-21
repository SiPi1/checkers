#include <iostream>
#include <vector>
#include <stdint.h>
#include <string>

class Square {
    public:
        int row = 0;
        int col = 0;

        uint32_t getBit() {
            return (1<<(row*4 + col));
        }

        static Square fromStr(std::string str) {
            Square square;
            square.col = (str.data()[0] - 'a')/2;
            square.row = str.data()[1] - '1';
            return square;
        }

        static Square fromBit(uint32_t board) {
            Square square;

            if (board == 0) return square;

            while (!(board & 15)) {
                square.row++;
                board = board >> 4;
            }

            while (!(board & 1)) {
                square.col++;
                board = board >> 1;
            }

            return square;
        }

        static Square fromCoords(int row, int col) {
            Square square;
            square.row = row;
            square.col = col;
            return square;
        }
};

class Board {
    uint32_t white = (1<<12)-1;
    uint32_t black = ~((1<<20)-1);
    uint32_t kings = 0;

    public:
    Board() { };
    Board(uint32_t white, uint32_t black, uint32_t kings) {
        this->white = white;
        this->black = black;
        this->kings = kings;
    }

    void print() {
        uint32_t tempWhite = white;
        uint32_t tempBlack = black;
        uint32_t tempKings = kings;
        
        std::cout << std::endl;

        for (int i = 0; i < 8; i++) {
            std::cout << i+1 << ((i & 1) ? "    -  " : "    ");

            for (int j = 0; j < 4; j++) {
                std::cout 
                    << static_cast<char>(
                        ('o' * (tempBlack&1)) //if current black bit, print black piece
                        + ('x' * (tempWhite&1)) //if current white bit, print white piece
                        + ((('A' - 'a') * (tempKings&1))) //if current bit is a king, capitalize
                        + (' ' * ((~tempBlack)&(~tempWhite)&1))) //else, print nothing
                    << ((i & 1) && j==3 ? "" : "  -  ");

                //advance bits
                tempWhite = tempWhite>>1;
                tempBlack = tempBlack>>1;
                tempKings = tempKings>>1;
            }
            std::cout << "\n";
        }
        
        std::cout << "\n     a  b  c  d  e  f  g  h\n\n";
    }

    static bool isJump(Square start, Square end) {
        return (3 + start.row - end.row) & 1;
    }

    static Square getJumpedSq(Square start, Square end) {
        
        return Square::fromBit(
            start.getBit() 
            >> (3 + (1*(start.col > end.col)))
            <<  (8*(start.row < end.row)));

    }

    void doMove(std::vector<Square> move) {
        for (int i = 0; i < move.size()-1; i++) {


            if (white & move[i].getBit()) {
                white = white ^ move[i].getBit();
                white = white | move[i+1].getBit();

                if (isJump(move[i], move[i+1])) {
                    black = black ^ getJumpedSq(move[i], move[i+1]).getBit();
                }

            }
            else if (black & move[i].getBit()) {
                black = black ^ move[i].getBit();
                black = black | move[i+1].getBit();

                if ((3 + move[i].row - move[i+1].row) & 1) {
                    white = white ^ getJumpedSq(move[i], move[i+1]).getBit();
                }

            }
            if (kings & move[i].getBit()) {
                kings = kings ^ move[i].getBit();
                kings = kings | move[i+1].getBit();
            }
        }
    }

    Board branch(std::vector<Square> move) {
        Board branchedBoard(white, black, kings);
        branchedBoard.doMove(move);
        return branchedBoard;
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

        std::cout << "Pick a piece to move: ";
        std::cin >> in;
        userMove.emplace_back(Square::fromStr(in));

        std::cout << "Pick a destination: ";
        std::cin >> in;
        userMove.emplace_back(Square::fromStr(in));

        while (Board::isJump(userMove.at(userMove.size()-2), userMove.at(userMove.size()-1))) {
            board.branch(userMove).print();
            std::cout << "Jump! Pick another destination: ";
            std::cin >> in;
            userMove.emplace_back(Square::fromStr(in));
        }
        board.doMove(userMove);
    }
}