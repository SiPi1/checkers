#include <iostream>
#include <vector>
#include <stdint.h>
#include <string>

#define WHITE 0
#define BLACK 1

#define FIRST_ROW ((1U<<4)-1)
#define LAST_ROW (~((1U<<28)-1U))
#define PROMOTION_SQUARES (FIRST_ROW + LAST_ROW)

#define EVEN_ROWS (FIRST_ROW + (FIRST_ROW<<8) + (FIRST_ROW<<16) + (FIRST_ROW<<24))
#define ODD_ROWS (~EVEN_ROWS)

#define LEFT_EDGE (1U + (1U<<8) + (1U<<16) + (1U<<24))
#define RIGHT_EDGE (LEFT_EDGE<<7)

uint32_t transableBits(uint32_t bit, bool left, bool down) {
    return bit & ~(RIGHT_EDGE>>(left*7)) & ~(FIRST_ROW<<(down*28));
}

uint32_t transformBits(uint32_t bit, bool left, bool down) {
    uint32_t transableBits = bit & ~(RIGHT_EDGE>>(left*7)) & ~(FIRST_ROW<<(down*28));
    return ((transableBits & EVEN_ROWS)
            <<  (4*(down))//modify vertical direction of jump (down the board)
            >> (4 + left)//evaluate horizontal direction of jump (up the board)
            <<  (4*(down)))//finish vertical correction (to not overflow)
        + ((transableBits & ODD_ROWS)
            <<  (4*(down))
            >> (3 + left)
            <<  (4*(down)));
}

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
        square.row = '8' - str.data()[1];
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

    Square transform(bool left, bool down) {
        return Square::fromBit(
            transformBits(
                getBit(),
                left,
                down
            ));

    }
};

class Board {
    uint32_t pieces[2] = {(1<<12)-1, (4293918720U)};//trust ig - used to be ~((1<<20)-1) but gnu got mad
    uint32_t kings = 0;
    int activePlayer = WHITE;
    std::string stringRep = "";

    public:
    Board() { };
    Board(uint32_t white, uint32_t black, uint32_t kings, int activePlayer) {
        this->pieces[WHITE] = white;
        this->pieces[BLACK] = black;
        this->kings = kings;
        this->activePlayer = activePlayer;
    }

    static Board fromData(uint32_t white, uint32_t black, uint32_t kings, int activePlayer) {
        return Board(white, black, kings, activePlayer);
    }

    std::string toString() {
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
                str += ((i & 1) && j==3 ? "" : "  -  ");

                //advance bits
                tempWhite = tempWhite>>1;
                tempBlack = tempBlack>>1;
                tempKings = tempKings>>1;
            }
        }
        
        str += "\n\n     a  b  c  d  e  f  g  h\n\n";
        return str;
    }

    bool isValidStart(Square square) {
        return (pieces[activePlayer] & square.getBit()) > 0;
    }

    bool isValidPartialMove(std::vector<Square> partialMove) {
        //if the move is a valid slide, return true.
        if (partialMove.size() < 2) return false;

        bool isValidSlide = (((transformBits(
                        partialMove[0].getBit(),
                        true, 
                        activePlayer == WHITE) 
                    + transformBits(
                        partialMove[0].getBit(),
                        false, 
                        activePlayer == WHITE))
                + ((transformBits(
                        partialMove[0].getBit(),
                        true, 
                        activePlayer != WHITE) 
                    + transformBits(
                        partialMove[0].getBit(),
                        false, 
                        activePlayer != WHITE))
                    * ((partialMove[0].getBit() & kings) > 0)))
            & ~pieces[0]
            & ~pieces[1]
            & partialMove[1].getBit())
            > 0;
        //cycle the board through each move.
        Board branchedBoard = branch();
        bool isValidJump = true;

        for (int i = 0; i < partialMove.size() - 1; i++) {

            //after a6 b5, d3 c4, b5 d3, b3 a4, e6 d5, e2 c4 e6, g6 h5, f3 e4, b7 a6, h3 g4, f7    d5    f3, d1 e2, f3 d1 b3

            uint32_t forwardDests = (
                    transformBits(
                        transformBits(
                            partialMove[i].getBit(),
                            true, 
                            activePlayer == WHITE),
                        true,
                        activePlayer == WHITE) 
                    + 
                    transformBits(
                        transformBits(
                            partialMove[i].getBit(),
                            false, 
                            activePlayer == WHITE),
                        false,
                        activePlayer == WHITE)
                    );

            uint32_t backwardsDests = (
                    transformBits(
                        transformBits(
                            partialMove[i].getBit(),
                            true, 
                            activePlayer != WHITE),
                        true,
                        activePlayer != WHITE) 
                    + 
                    transformBits(
                        transformBits(
                            partialMove[i].getBit(),
                            false, 
                            activePlayer != WHITE),
                        false,
                        activePlayer != WHITE)
                    );

            uint32_t isKing = (partialMove[i].getBit() & branchedBoard.kings);

            uint32_t possibleDests = forwardDests
                + (backwardsDests * (isKing > 0));

            uint32_t emptyDests = ~branchedBoard.pieces[0] & ~branchedBoard.pieces[1];

            uint32_t validDests = possibleDests & emptyDests;

            uint32_t dest = partialMove[i+1].getBit();

            bool isValidJumpDest = 
                (validDests
                & dest)
                > 0;

            bool hasValidTarget = (getJumpedSq(partialMove[i], partialMove[i+1]).getBit()
                & branchedBoard.pieces[(activePlayer+1)&1])
                > 0;

            isValidJump &= isValidJumpDest && hasValidTarget;
            branchedBoard.doMove(partialMove[i], partialMove[i+1]);
        }

        return isValidSlide || isValidJump;

    }

    bool isValidMove(std::vector<Square> move) {
        Square lastEnd = move[move.size()-1];

        if (move.size() < 2 || !isJump(move[move.size()-2], lastEnd)) {
            return isValidPartialMove(move);
        }

        Board branchedBoard = branch(move);

        bool canJumpLeft = 
            //destination is empty
                (transformBits(
                    transformBits(
                        lastEnd.getBit(),
                        true,
                        activePlayer == WHITE),
                    true,
                    activePlayer == WHITE) 
                & ~branchedBoard.pieces[0] 
                & ~branchedBoard.pieces[1])
                > 0
            && // has jumpable piece
                (transformBits(
                    lastEnd.getBit(),
                    true,
                    activePlayer == WHITE) 
                & branchedBoard.pieces[(activePlayer+1)&1])
                > 0;

        bool canJumpRight = 
            //destination is empty
                (transformBits(
                    transformBits(
                        lastEnd.getBit(),
                        false,
                        activePlayer == WHITE),
                    false,
                    activePlayer == WHITE) 
                & ~branchedBoard.pieces[0] 
                & ~branchedBoard.pieces[1])
                > 0
            && // has jumpable piece
                (transformBits(
                    lastEnd.getBit(),
                    false,
                    activePlayer == WHITE) 
                & branchedBoard.pieces[(activePlayer+1)&1])
                > 0;

        bool canJumpBackLeft = 
            // is king
            ((lastEnd.getBit() & branchedBoard.kings) > 0)
            && // destination is empty
                (transformBits(
                    transformBits(
                        lastEnd.getBit(),
                        true,
                        activePlayer != WHITE),
                    true,
                    activePlayer != WHITE) 
                & ~branchedBoard.pieces[0] 
                & ~branchedBoard.pieces[1])
                > 0
            && // has jumpable piece
                (transformBits(
                    lastEnd.getBit(),
                    true,
                    activePlayer != WHITE) 
                & branchedBoard.pieces[(activePlayer+1)&1])
                > 0;

        bool canJumpBackRight =
            // is king
            ((lastEnd.getBit() & branchedBoard.kings) > 0)
            && // destination is empty
                (transformBits(
                    transformBits(
                        lastEnd.getBit(),
                        false,
                        activePlayer != WHITE),
                    false,
                    activePlayer != WHITE) 
                & ~branchedBoard.pieces[0] 
                & ~branchedBoard.pieces[1])
                > 0
            && // has jumpable piece
                (transformBits(
                    lastEnd.getBit(),
                    false,
                    activePlayer != WHITE) 
                & branchedBoard.pieces[(activePlayer+1)&1])
                > 0;

        return !(canJumpLeft || canJumpRight || canJumpBackLeft || canJumpBackRight) && isValidPartialMove(move);
    }

    static bool isJump(Square start, Square end) {
        return (3 + start.row - end.row) & 1;
    }

    
    static Square getJumpedSq(Square start, Square end) {
        
        return Square::fromBit(
            start.getBit() 
            <<  (4*(start.row < end.row))//modify vertical direction of jump (down the board)
            >> (3 + ((1*(start.col >= end.col))) + (((start.row+1)&1)*(start.col != end.col)))//evaluate horizontal direction of jump (up the board)
            <<  (4*(start.row < end.row)));//finish vertical correction (to not overflow)

    }

    void doMove(std::vector<Square> move) {
        for (int i = 0; i < move.size()-1; i++) {
            doMove(move[i], move[i+1]);
        }
        activePlayer = (activePlayer+1)&1;
    }

    void doMove (Square start, Square end) {
        //sets new pose to old pose
        pieces[activePlayer] 
                = pieces[activePlayer] 
                 | (end.getBit() * ((pieces[activePlayer] & start.getBit()) > 0)); 
                 
            stringRep = toString();
            
            //Create king in new pose if...
            kings = kings | (end.getBit() * 
                                (((kings & start.getBit()) //...old pose is a king, or
                                | (end.getBit() & PROMOTION_SQUARES)) > 0));//..if destination square is a promotion
                                
            stringRep = toString();

            pieces[activePlayer] = ~(~pieces[activePlayer] | start.getBit()); //sets old pose to 0
            
            stringRep = toString();
            kings = ~(~kings | start.getBit()); 
            
            stringRep = toString();

            //remove jumped piece. If not a jump, removes opponent piece from destination square.
            pieces[(activePlayer+1)&1] = ~(~pieces[(activePlayer+1)&1] | getJumpedSq(start, end).getBit());

            stringRep = toString();
    }

    Board branch(std::vector<Square> move) {
        Board branchedBoard(pieces[WHITE], pieces[BLACK], kings, activePlayer);
        branchedBoard.doMove(move);
        return branchedBoard;
    }

    Board branch() {
        Board branchedBoard(pieces[WHITE], pieces[BLACK], kings, activePlayer);
        return branchedBoard;
    }

    bool gameOver() {
        return pieces[activePlayer] == 0; // || moves().size() == 0;
    }

    int toMove() {return activePlayer;}

};

int gameLoop() {
    Board board;
    std::string in;
    std::vector<Square> userMove;
    
    while (!board.gameOver()) {
        std::cout << board.toString();
        in = "";
        userMove.clear();

        std::cout << (board.toMove() == WHITE ? "X" : "O") << " TO MOVE\n";
        std::cout << "Pick a piece to move: ";
        std::cin >> in;
        while (!board.isValidStart(Square::fromStr(in))) {
            std::cout << "Pick a moveable piece: ";
            std::cin >> in;
        }
        userMove.emplace_back(Square::fromStr(in));

        std::cout << "Pick a destination: ";
        std::cin >> in;
        userMove.emplace_back(Square::fromStr(in));
        while (!board.isValidPartialMove(userMove)) {
            std::cout << "Pick a valid destination: ";
            std::cin >> in;
            userMove[1] = Square::fromStr(in);
        }

        while (!board.isValidMove(userMove)) {
            std::cout << board.branch(userMove).toString();
            std::cout << "Jump! Pick another destination: ";
            std::cin >> in;
            userMove.emplace_back(Square::fromStr(in));

            while (!board.isValidPartialMove(userMove)) {
                std::cout << "Pick a valid destination: ";
                std::cin >> in;
                userMove[userMove.size()-1] = Square::fromStr(in);
            }
        }
        board.doMove(userMove);
    }
    std::cout << board.toString()
              << "\n\n|---------------------------|\n"
              << "|     GAME OVER: " << (board.toMove() == WHITE ? "O" : "X") << " WINS     |" 
              << "\n|---------------------------|\n";
    return 0;
}

void transformUnitTesting() {
    for (uint32_t i = 1 + (1<<4); i > i<<1; i = i<<1) {
        std::cout 
            << "-------LEFT UP-------"
            << Board::fromData(i, transformBits(i, true, false), transableBits(i, true, false), 0).toString()
            << "-------RIGHT UP------"
            << Board::fromData(i, transformBits(i, false, false), transableBits(i, false, false), 0).toString()
            << "------LEFT DOWN------"
            << Board::fromData(i, transformBits(i, true, true), transableBits(i, true, true), 0).toString()
            << "------RIGHT DOWN-----"
            << Board::fromData(i, transformBits(i, false, true), transableBits(i, false, true), 0).toString()
            << "---------------------------------";
            std::cout << '\n';
    }
}
    
int main() {
    gameLoop();
}