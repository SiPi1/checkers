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

// TODO: write 'input' function. Takes in a list of possible inputs and waits for one. If possible inputs are 1, takes in an input to nowhere.
// TODO: Consider replacing addition with or operators? Comes into play in finding moveable pieces, but might also come up elsewhere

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

    static std::vector<Square> fromBits(uint32_t board) {
        std::vector<Square> squares;
        int r = 0;
        int c = 0;

        while (board != 0) {
            if (board&1 == 1) squares.emplace_back(fromCoords(r, c));
            c++;
            if (c == 4) {
                c = 0;
                r++;
            }
        }
        return squares;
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

    uint32_t getJumps() {
        // first, find pieces that can jump.
        uint32_t emptySquares = ~pieces[0] & ~pieces[1];

        //filters active pieces thru empty squares bitboard shifted in the opposite direction of a legal jump
        uint32_t piecesWithJumps

        //left jumps
         = (pieces[activePlayer]
            & transformBits(
                transformBits(
                    emptySquares,
                    false,
                    activePlayer != WHITE)
                //filters thru opponent pieces to find valid targets. Saves one transform operation.
                & pieces[(activePlayer+1)&1],
                false,
                activePlayer != WHITE))

            //right jumps
            | (pieces[activePlayer]
            & transformBits(
                transformBits(
                    emptySquares,
                    true,
                    activePlayer != WHITE
                )
                & pieces[(activePlayer+1)&1],
                true,
                activePlayer != WHITE));

        uint32_t kingsWithJumps
        //left jumps
         = (pieces[activePlayer] & kings
            & transformBits(
                transformBits(
                    emptySquares,
                    false,
                    activePlayer == WHITE)
                & pieces[(activePlayer+1)&1],
                false,
                activePlayer == WHITE))
        //right jumps
        | (pieces[activePlayer] & kings
            & transformBits(
                transformBits(
                    emptySquares,
                    true,
                    activePlayer == WHITE)
                & pieces[(activePlayer+1)&1],
                true,
                activePlayer == WHITE));
        
        return piecesWithJumps | kingsWithJumps;
    }

    uint32_t getSlides() {
        uint32_t emptySquares = ~pieces[0] & ~pieces[1];

        uint32_t piecesWithSlides
        = pieces[activePlayer]

            & (transformBits(
                emptySquares,
                false,
                activePlayer != WHITE)
            | transformBits(
                emptySquares,
                true,
                activePlayer != WHITE));

        uint32_t kingsWithSlides
        = pieces[activePlayer]
            & kings
            & (transformBits(
                emptySquares,
                false,
                activePlayer == WHITE)
            | transformBits(
                emptySquares,
                true,
                activePlayer == WHITE));

        return piecesWithSlides | kingsWithSlides;
    }

    uint32_t getMoveablePieces() {

        uint32_t jumps = getJumps();
        if (jumps > 0) return jumps;
        return getSlides();
    }

    //maybe write - if it comes up later
    uint32_t getMoves(Square piece) {
        if (getJumps() > 0) {
            //left jump
            //right jump
            //back jumps
        }
        //left slide
        //right slide
        //back slides
        return piece.getBit();
    }

    bool isValidStart(Square square) {
        return (getMoveablePieces() & square.getBit()) > 0;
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
            
            //Create king in new pose if...
            kings = kings | (end.getBit() * 
                                (((kings & start.getBit()) //...old pose is a king, or
                                | (end.getBit() & PROMOTION_SQUARES)) > 0));//..if destination square is a promotion
                                

            pieces[activePlayer] = ~(~pieces[activePlayer] | start.getBit()); //sets old pose to 0
            
            kings = ~(~kings | start.getBit()); 

            //remove jumped piece. If not a jump, removes opponent piece from destination square.
            pieces[(activePlayer+1)&1] = ~(~pieces[(activePlayer+1)&1] | getJumpedSq(start, end).getBit());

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
        return getMoveablePieces() == 0;
    }

    int toMove() {return activePlayer;}

    int evaluate() {

    }

    int evaluate(int depth) {

    }

    std::vector<Square> findBestMove(int depth) {

    }

};

int gameLoop() {
    Board board;
    std::string in;
    std::vector<Square> userMove;
    
    while (!board.gameOver()) {
        std::cout << board.toString(board.getMoveablePieces());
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
    
int main() {
    gameLoop();
}