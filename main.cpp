#include <iostream>
#include <vector>
#include <stdint.h>
#include <string>

#define WHITE 0
#define BLACK 1

#define PROMOTION_SQUARES (1<<4)-1 + ~((1U<<28)-1U)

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
    uint32_t pieces[2] = {(1<<12)-1, (4293918720U)};//trust ig - used to be ~((1<<20)-1) but gnu got mad
    uint32_t kings = 0;
    int activePlayer = WHITE;

    public:
    Board() { };
    Board(uint32_t white, uint32_t black, uint32_t kings) {
        this->pieces[WHITE] = white;
        this->pieces[BLACK] = black;
        this->kings = kings;
    }

    static Board fromData(uint32_t white, uint32_t black, uint32_t kings) {
        return Board(white, black, kings);
    }

    void print() {
        uint32_t tempWhite = pieces[WHITE];
        uint32_t tempBlack = pieces[BLACK];
        uint32_t tempKings = kings;

        for (int i = 0; i < 8; i++) {
            std::cout << std::endl << i+1 << ((i & 1) ? "    -  " : "    ");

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
        }
        
        std::cout << "\n\n     a  b  c  d  e  f  g  h\n\n";
    }

    static bool isJump(Square start, Square end) {
        return (3 + start.row - end.row) & 1;
    }

    //problematic
    static Square getJumpedSq(Square start, Square end) {
        
        return Square::fromBit(
            start.getBit() 
            <<  (4*(start.row < end.row))//modify vertical direction of jump (down the board)
            >> (3 + ((1*(start.col >= end.col))&1) + (((start.row+1)&1)*(start.col != end.col)))//evaluate horizontal direction of jump (up the board)
            <<  (4*(start.row < end.row)));//finish vertical correction (to not overflow)

    }

    void doMove(std::vector<Square> move) {
        for (int i = 0; i < move.size()-1; i++) {


            pieces[activePlayer] 
                = pieces[activePlayer] 
                 | (move[i+1].getBit() * ((pieces[activePlayer] & move[i].getBit()) > 0)); //sets new pose to old pose
            
            //Create king in new pose if...
            kings = kings | (move[i+1].getBit() * 
                                (((kings & move[i].getBit()) //...old pose is a king, or
                                | (move[i+1].getBit() & PROMOTION_SQUARES)) > 0));//..if destination square is a promotion

            pieces[activePlayer] = ~(~pieces[activePlayer] | move[i].getBit()); //sets old pose to 0
            kings = ~(~kings | move[i].getBit()); 

            //remove jumped piece. If not a jump, removes opponent piece from destination square.
            //pieces[(activePlayer+1)&1] = ~(~pieces[(activePlayer+1)&1] | getJumpedSq(move[i], move[i+1]).getBit());
        }
        activePlayer = (activePlayer+1)&1;
    }

    Board branch(std::vector<Square> move) {
        Board branchedBoard(pieces[WHITE], pieces[BLACK], kings);
        branchedBoard.doMove(move);
        return branchedBoard;
    }

    bool gameOver() {
        return !(pieces[WHITE] && pieces[BLACK]); // this->moves().size() == 0;
    }

    int toMove() {return activePlayer;}

};

int gameLoop() {
    Board board;
    std::string in;
    std::vector<Square> userMove;
    
    while (!board.gameOver()) {
        board.print();
        in = "";
        userMove.clear();

        std::cout << (board.toMove() == WHITE ? "X" : "O") << " TO MOVE\n";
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
    return 0;
}

int jumpSqUnitTest() {
    Board board;
    std::string in;
    Square start;
    Square end;
    Square jumped;

    while (true) {
        std::cout << "Pick a starting square: ";
        std::cin >> in;
        start = Square::fromStr(in);
        
        std::cout << "Pick a destination square: ";
        std::cin >> in;
        end = Square::fromStr(in);

        while (start.row < 8 && end.row < 8) {
            while (start.col < 4 && end.col < 4) {
                jumped = Board::getJumpedSq(start, end);
                Board::fromData(start.getBit() + end.getBit(), jumped.getBit(), jumped.getBit()).print();

                start.col++;
                end.col++;
            }
            while (start.col > 0 && end.col > 0) {
                start.col--;
                end.col--;
            }
            start.row++;
            end.row++;
            std::cin >> in;
            std::cout << "---------------------------------\n";
        }
        for (int i = 0; i < 4; i++) {
            jumped = Board::getJumpedSq(start, end);
            Board::fromData(start.getBit() + end.getBit(), jumped.getBit(), jumped.getBit()).print();

            start.col++;
            end.col++;
        }
    }
}
        
int main() {
    jumpSqUnitTest();
}