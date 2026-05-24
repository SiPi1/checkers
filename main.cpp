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

    Square transform(bool left, bool down) {
        return Square::fromBit(
            getBit() 
            <<  (4*(down))//modify vertical direction of jump (down the board)
            >> (3 + left + ((row+1)&1))//evaluate horizontal direction of jump (up the board)
            <<  (4*(down)));//finish vertical correction (to not overflow)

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

    bool isValidStart(Square square) {
        return (pieces[activePlayer] & square.getBit()) > 0;
    }

    bool isValidPartialMove(std::vector<Square> partialMove) {
        //if the move is a valid slide, return true.
        if (partialMove.size() < 2) return false;

        bool isValidSlide = (((partialMove[0]
                        .transform(true, activePlayer == WHITE)
                        .getBit() 
                    + partialMove[0]
                        .transform(false, activePlayer == WHITE)
                        .getBit())
                + ((partialMove[0]
                        .transform(true, activePlayer != WHITE)
                        .getBit() 
                    + partialMove[0]
                        .transform(false, activePlayer != WHITE)
                        .getBit())
                    * ((partialMove[0].getBit() & kings) > 0)))
            & ~pieces[0]
            & ~pieces[1]
            & partialMove[1].getBit())
            > 0;
        //cycle the board through each move.
        Board branchedBoard = branch();
        bool isValidJump = true;

        for (int i = 0; i < partialMove.size() - 1; i++) {

            bool isValidJumpDest = (
                //is a place the piece can move
                ((partialMove[i]
                        .transform(true, activePlayer == WHITE)
                        .transform(true, activePlayer == WHITE)
                        .getBit() 
                    + partialMove[i]
                        .transform(false, activePlayer == WHITE)
                        .transform(false, activePlayer == WHITE)
                        .getBit())
                + ((partialMove[i]
                        .transform(true, activePlayer != WHITE)
                        .transform(true, activePlayer != WHITE)
                        .getBit() 
                    + partialMove[i]
                        .transform(false, activePlayer != WHITE)
                        .transform(false, activePlayer != WHITE)
                        .getBit())
                    * ((partialMove[i].getBit() & kings) > 0)))
            //is empty
            & ~pieces[0] 
            & ~pieces[1]
            & partialMove[i+1].getBit())
            > 0;

            bool hasValidTarget = (getJumpedSq(partialMove[i], partialMove[i+1]).getBit()
                & pieces[(activePlayer+1)&1])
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

        bool hasValidJumpDests = (((lastEnd
                        .transform(true, activePlayer == WHITE)
                        .transform(true, activePlayer == WHITE)
                        .getBit() 
                    + lastEnd
                        .transform(false, activePlayer == WHITE)
                        .transform(false, activePlayer == WHITE)
                        .getBit())
                + ((lastEnd
                        .transform(true, activePlayer != WHITE)
                        .transform(true, activePlayer != WHITE)
                        .getBit() 
                    + lastEnd
                        .transform(false, activePlayer != WHITE)
                        .transform(false, activePlayer != WHITE)
                        .getBit())
                    * ((lastEnd.getBit() & branchedBoard.kings) > 0)))
            & ~branchedBoard.pieces[0] 
            & ~branchedBoard.pieces[1])
            > 0;

        bool hasValidPiecesToJump = (((lastEnd
                        .transform(true, activePlayer == WHITE)
                        .getBit() 
                    + lastEnd
                        .transform(false, activePlayer == WHITE)
                        .getBit())
                + ((lastEnd
                        .transform(true, activePlayer != WHITE)
                        .getBit() 
                    + lastEnd
                        .transform(false, activePlayer != WHITE)
                        .getBit())
                    * ((lastEnd.getBit() & branchedBoard.kings) > 0)))
            & branchedBoard.pieces[(activePlayer+1)&1])
            > 0;

        return !(hasValidJumpDests && hasValidPiecesToJump) && isValidPartialMove(move);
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
        pieces[activePlayer] 
                = pieces[activePlayer] 
                 | (end.getBit() * ((pieces[activePlayer] & start.getBit()) > 0)); //sets new pose to old pose
            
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
        Board branchedBoard(pieces[WHITE], pieces[BLACK], kings);
        branchedBoard.doMove(move);
        return branchedBoard;
    }

    Board branch() {
        Board branchedBoard(pieces[WHITE], pieces[BLACK], kings);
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
        board.print();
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
            userMove.assign(1, Square::fromStr(in));
        }

        while (!board.isValidMove(userMove)) {
            board.branch(userMove).print();
            std::cout << "Jump! Pick another destination: ";
            std::cin >> in;
            userMove.emplace_back(Square::fromStr(in));

            while (!board.isValidPartialMove(userMove)) {
                std::cout << "Pick a valid destination: ";
                std::cin >> in;
                userMove.assign(userMove.size()-1, Square::fromStr(in));
            }
        }
        board.doMove(userMove);
    }
    std::cout << "\n\n|---------------------------|\n"
              << "|    GAME OVER: " << (board.toMove() == WHITE ? "O" : "X") << " WINS    |" 
              << "\n|---------------------------|\n";
    return 0;
}
    
int main() {
    gameLoop();
}