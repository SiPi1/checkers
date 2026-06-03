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
#define PROMOTION_SQUARES (FIRST_ROW | LAST_ROW)

#define EVEN_ROWS (FIRST_ROW + (FIRST_ROW<<8) + (FIRST_ROW<<16) + (FIRST_ROW<<24))
#define ODD_ROWS (~EVEN_ROWS)

#define LEFT_EDGE (1U + (1U<<8) + (1U<<16) + (1U<<24))
#define RIGHT_EDGE (LEFT_EDGE<<7)

#define CENTRAL_SQS (~(FIRST_ROW | LAST_ROW | LEFT_EDGE | RIGHT_EDGE))
#define CENTRALER_SQS

// TODO: write 'input' function. Takes in a list of possible inputs and waits for one. If possible inputs are 1, takes in an input to nowhere.
// TODO: Consider replacing addition with or operators? Comes into play in finding moveable pieces, but might also come up elsewhere
class Board;
const static int nibbleLookupTable[16] = {0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4};
static std::hash<std::string> hasher;
static std::unordered_map<uint64_t, Board*> allSearchedPositions;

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
            if (board&1 == 1) squares.push_back(fromCoords(r, c));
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
  public:
    uint32_t pieces[2] = {(1<<12)-1, (4293918720U)};//trust ig - used to be ~((1<<20)-1) but gnu got mad
    uint32_t kings = 0;
    int activePlayer = WHITE;

    std::vector<Board*> continuations;
    int evaluation;
    int depth = 0;
    
    Board() {};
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

    uint64_t hash() {
        return (pieces[0] | (((uint64_t)pieces[1])<<31)) ^ hasher(std::to_string(kings)) ^ (activePlayer == WHITE);
    }

    bool isEquivalent(Board b) {
        return (pieces[0] == b.pieces[0]) && (pieces[1] == b.pieces[1]) && (kings == b.kings);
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

    
    uint32_t getPossibleMoves(Square piece) {
        uint32_t emptySquares = ~pieces[0] & ~pieces[1];        

        if (getJumps() > 0) {
            uint32_t frontJumps
             = (transformBits(
                transformBits(
                    piece.getBit(),
                    true,
                    activePlayer == WHITE)
                    & pieces[(activePlayer+1)&1],
                true,
                activePlayer == WHITE)
            | transformBits(
                transformBits(
                    piece.getBit(),
                    false,
                    activePlayer == WHITE)
                    & pieces[(activePlayer+1)&1],
                false,
                activePlayer == WHITE))
            & emptySquares;
            
            uint32_t backJumps
             = ((piece.getBit() & kings) > 0)
             * (transformBits(
                transformBits(
                    piece.getBit(),
                    true,
                    activePlayer != WHITE)
                    & pieces[(activePlayer+1)&1],
                true,
                activePlayer != WHITE)
            | transformBits(
                transformBits(
                    piece.getBit(),
                    false,
                    activePlayer != WHITE)
                    & pieces[(activePlayer+1)&1],
                false,
                activePlayer != WHITE))
            & emptySquares;

            return frontJumps | backJumps;
        }

        uint32_t frontSlides
         = (transformBits(
            piece.getBit(),
            true,
            activePlayer == WHITE)
        | transformBits(
            piece.getBit(),
            false,
            activePlayer == WHITE)
        & emptySquares);

        uint32_t backSlides
         = ((piece.getBit() & kings) > 0)
         * (transformBits(
            piece.getBit(),
            true,
            activePlayer != WHITE)
        | transformBits(
            piece.getBit(),
            false,
            activePlayer != WHITE))
        & emptySquares;

        return frontSlides | backSlides;
    }

    std::vector<std::vector<Square>> getSlides(Square piece) {
        std::vector<std::vector<Square>> moves;
        uint32_t emptySquares = ~pieces[0] & ~pieces[1];

        
        uint32_t slideFL
         = transformBits(
            piece.getBit(),
            true,
            activePlayer == WHITE)
        & emptySquares;

        if (slideFL > 0) {
            std::vector<Square> move({piece, Square::fromBit(slideFL)});
            moves.push_back(move);
        }

        uint32_t slideFR
         = transformBits(
            piece.getBit(),
            false,
            activePlayer == WHITE)
        & emptySquares;

        if (slideFR > 0) {
            std::vector<Square> move({piece, Square::fromBit(slideFR)});
            moves.push_back(move);
        }

        if ((piece.getBit() & kings) > 0) {
            uint32_t slideBL
            = transformBits(
                piece.getBit(),
                true,
                activePlayer != WHITE)
            & emptySquares;

            if (slideBL > 0) {
                std::vector<Square> move({piece, Square::fromBit(slideBL)});
                moves.push_back(move);
            }

            uint32_t slideBR
            = transformBits(
                piece.getBit(),
                false,
                activePlayer != WHITE)
            & emptySquares;

            if (slideBR > 0) {
                std::vector<Square> move({piece, Square::fromBit(slideBR)});
                moves.push_back(move);
            }
        }

        return moves;
    }

    std::vector<std::vector<Square>> getJumps(Square piece) {
        std::vector<std::vector<Square>> moves;
        uint32_t emptySquares = ~pieces[0] & ~pieces[1];


        uint32_t jumpFL
         = transformBits(
            transformBits(
                piece.getBit(),
                true,
                activePlayer == WHITE)
            & pieces[(activePlayer+1)&1],
            true,
            activePlayer == WHITE)
        & emptySquares;

        if (jumpFL > 0) {
            Square dest = Square::fromBit(jumpFL);
            std::vector<std::vector<Square>> branchedJumps = branch(piece, dest).getJumps(dest);
            if (branchedJumps.size() == 0) {
                std::vector<Square> noExt({piece, dest});
                moves.push_back(noExt);
            }

            else 
                for (std::vector<Square> cont : branchedJumps) {
                    cont.insert(cont.begin(), piece);
                    moves.push_back(cont);
                }
        }

        uint32_t jumpFR
         = transformBits(
            transformBits(
                piece.getBit(),
                false,
                activePlayer == WHITE)
            & pieces[(activePlayer+1)&1],
            false,
            activePlayer == WHITE)
        & emptySquares;

        if (jumpFR > 0) {
            Square dest = Square::fromBit(jumpFR);
            std::vector<std::vector<Square>> branchedJumps = branch(piece, dest).getJumps(dest);
            if (branchedJumps.size() == 0) {
                std::vector<Square> noExt({piece, dest});
                moves.push_back(noExt);
            }

            else 
                for (std::vector<Square> cont : branchedJumps) {
                    cont.insert(cont.begin(), piece);
                    moves.push_back(cont);
                }
        }

        if ((piece.getBit() & kings) > 0) {
            uint32_t jumpBL
            = transformBits(
                transformBits(
                    piece.getBit(),
                    true,
                    activePlayer != WHITE)
                & pieces[(activePlayer+1)&1],
                true,
                activePlayer != WHITE)
            & emptySquares;

            if (jumpBL > 0) {
                Square dest = Square::fromBit(jumpBL);
                std::vector<std::vector<Square>> branchedJumps = branch(piece, dest).getJumps(dest);
                if (branchedJumps.size() == 0) {
                    std::vector<Square> noExt({piece, dest});
                    moves.push_back(noExt);
                }

                else 
                    for (std::vector<Square> cont : branchedJumps) {
                        cont.insert(cont.begin(), piece);
                        moves.push_back(cont);
                    }
            }

            uint32_t jumpBR
            = transformBits(
                transformBits(
                    piece.getBit(),
                    false,
                    activePlayer != WHITE)
                & pieces[(activePlayer+1)&1],
                false,
                activePlayer != WHITE)
            & emptySquares;

            if (jumpBR > 0) {
                Square dest = Square::fromBit(jumpBR);
                std::vector<std::vector<Square>> branchedJumps = branch(piece, dest).getJumps(dest);
                if (branchedJumps.size() == 0) {
                    std::vector<Square> noExt({piece, dest});
                    moves.push_back(noExt);
                }

                else 
                    for (std::vector<Square> cont : branchedJumps) {
                        cont.insert(cont.begin(), piece);
                        moves.push_back(cont);
                    }
            }
        }

        return moves;
    }    

    std::vector<std::vector<Square>> getAllMoves() {
        Square square;
        uint32_t jumps = getJumps();
        std::vector<std::vector<Square>> moves;
        if (jumps > 0)
            for (square.row = 0; square.row < 8; square.row++) {
                for (square.col = 0; square.col < 4; square.col++) {
                    if ((square.getBit() & jumps) > 0) {
                        std::vector<std::vector<Square>> toAdd = getJumps(square);
                        moves.insert(moves.end(), toAdd.begin(), toAdd.end());
                    }
                }
            }
        
        else {
            uint32_t slides = getSlides();
            for (square.row = 0; square.row < 8; square.row++) {
                for (square.col = 0; square.col < 4; square.col++) {
                    if ((square.getBit() & slides) > 0) {
                        std::vector<std::vector<Square>> toAdd = getSlides(square);
                        moves.insert(moves.end(), toAdd.begin(), toAdd.end());
                    }
                }
            }
        }
        return moves;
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
        //promote pieces
        kings = kings | (move[move.size()-1].getBit() 
                                * ((move[move.size()-1].getBit() & PROMOTION_SQUARES) > 0));
 
        activePlayer = (activePlayer+1)&1;
    }

    void doMove(Square start, Square end) {
        //sets new pose to old pose
        pieces[activePlayer] 
                = pieces[activePlayer] 
                 | (end.getBit() * ((pieces[activePlayer] & start.getBit()) > 0));                                 

            pieces[activePlayer] = ~(~pieces[activePlayer] | start.getBit()); //sets old pose to 0
            

            //remove jumped piece. If not a jump, removes opponent piece from destination square.
            pieces[(activePlayer+1)&1] = ~(~pieces[(activePlayer+1)&1] | getJumpedSq(start, end).getBit());
            kings = ~(~kings | getJumpedSq(start, end).getBit());
            
            //Create king in new pose if...
            kings = kings | (end.getBit() * 
                                ((kings & start.getBit()) > 0));//...old pose is a king. Promotion happens outside of normal moving.
            kings = ~(~kings | start.getBit()); 


    }

    Board commitMove(std::vector<Square> move) {
        Board result = branch(move);
        for (Board* cont : continuations) {
            if (result.pieces[0] == (*cont).pieces[0]
                && result.pieces[1] == (*cont).pieces[1]
                && result.kings == (*cont).kings) {
                return (*cont);
            }
        }
        return result;
    }

    Board branch(std::vector<Square> move) {
        Board branchedBoard(pieces[WHITE], pieces[BLACK], kings, activePlayer);
        branchedBoard.doMove(move);
        return branchedBoard;
    }

    Board branch(Square start, Square end) {
        Board branchedBoard(pieces[WHITE], pieces[BLACK], kings, activePlayer);
        branchedBoard.doMove(start, end);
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

    //+ is white winning, - is black winning
    int evaluate() {
        if (gameOver()) return 1000000 * (1 - (2 * (activePlayer == WHITE)));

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

    

    //+ is white winning, - is black winning
    int evalWeird() {
        if (gameOver()) return 1000000 * (1 - (2 * (activePlayer == WHITE)));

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
            (nibbleLookupTable[tempWhite&15] - nibbleLookupTable[tempBlack&15])
            //kings
            + (nibbleLookupTable[tempWhite&kings&15] - nibbleLookupTable[tempBlack&kings&15]);

            // totalPieces += (tempWhite&1) + (tempBlack&1) + (tempKings&1);

            tempWhite = tempWhite>>4;
            tempBlack = tempBlack>>4;
            tempKings = tempKings>>4;
        }

        // double weightedDifference = (
        //     (materialBalance != 0) 
        //     * (pieces[0] - pieces[1]) 
        //     * (1.0 - (2*(pieces[0] > pieces[1]))))
        //     / (1U<<30);

        return (materialBalance);//<<2) + (weightedDifference * (1 - (2*(materialBalance < 0))));
    }

    int iterateMax(int depth, int alpha, int beta) {
        if (evaluation == 1000000 || evaluation == -1000000) return evaluation;
        while (this->depth < depth) {
            int maxEval = -100000000;
            if (this->depth == 0) {
                std::vector<std::vector<Square>> allMoves = getAllMoves();
                std::vector<Board> allConts;
                for (std::vector<Square> move : allMoves) {
                    allConts.push_back(branch(move));
                }
                for (int i = 0; i < allConts.size(); i++) {
                    if (allSearchedPositions.count(allConts[i].hash()) == 0) {
                        allConts[i].evaluation = allConts[i].evaluate();
                        allSearchedPositions.insert({allConts[i].hash(), &allConts[i]});
                    }
                    else {
                        if (allConts[i].isEquivalent(*allSearchedPositions[allConts[i].hash()]))
                            allConts[i] = *allSearchedPositions[allConts[i].hash()];
                        else {
                            allConts[i].evaluation = evaluate();
                            std::cout 
                            << "\nTRANSPOSE MISS: w:" << allConts[i].pieces[0] 
                            << " b:" << allConts[i].pieces[1] 
                            << " k: " << allConts[i].kings 
                            << " h:" << allConts[i].hash() 
                            << " hk:" << hasher(std::to_string(allConts[i].kings));
                        }
                    }

                    if (allConts[i].evaluation > maxEval) {
                        maxEval = allConts[i].evaluation;
                    }
                    continuations.emplace_back(&(allConts[i]));
                }// allConts vector goes out of scope here - continuations data corrupts, and causes memory issues later.
            }
            else {
                for (int i = 0; i < continuations.size(); i++) {
                    int eval = (*continuations[i]).iterateMin(depth-1, alpha, beta);
                    if (eval > maxEval) {
                        maxEval = eval;
                        if (eval > alpha) {
                            alpha = eval;
                        }
                    }
                    if (eval >= beta) {
                        i = continuations.size();
                    }
                }
            }
            //sort positions here?
            this->depth++;
            this->evaluation = maxEval;
        }
        return this->evaluation;
    }

    int iterateMin(int depth, int alpha, int beta) {
        if (gameOver()) return evaluation;
        while (this->depth < depth) {
            int minEval = 100000000;
            if (this->depth == 0) {
                std::vector<std::vector<Square>> allMoves = getAllMoves();
                std::vector<Board> allConts;
                for (std::vector<Square> move : allMoves) {
                    allConts.push_back(branch(move));
                }
                for (int i = 0; i < allConts.size(); i++) {
                    if (allSearchedPositions.count(allConts[i].hash()) == 0) {
                        allConts[i].evaluation = allConts[i].evaluate();
                        allSearchedPositions.insert({allConts[i].hash(), &allConts[i]});
                    }
                    else {
                        if (allConts[i].isEquivalent(*allSearchedPositions[allConts[i].hash()]))
                            allConts[i] = *allSearchedPositions[allConts[i].hash()];
                        else {
                            allConts[i].evaluation = evaluate();
                            std::cout 
                            << "\nTRANSPOSE MISS: w:" << allConts[i].pieces[0] 
                            << " b:" << allConts[i].pieces[1] 
                            << " k: " << allConts[i].kings 
                            << " h:" << allConts[i].hash() 
                            << " hk:" << hasher(std::to_string(allConts[i].kings));
                        }
                    }

                    if (allConts[i].evaluation < minEval) {
                        minEval = allConts[i].evaluation;
                    }
                    continuations.emplace_back(&(allConts[i]));
                }
            }
            else {
                for (int i = 0; i < continuations.size(); i++) {
                    int eval = (*continuations[i]).iterateMax(depth-1, alpha, beta);
                    if (eval < minEval) {
                        minEval = eval;
                        if (eval < beta) {
                            beta = eval;
                        }
                    }
                    if (eval <= alpha) {
                        i = continuations.size();
                    }
                }
            }
            //sort positions here?
            this->depth++;
            this->evaluation = minEval;
        }
        return this->evaluation;
    }

    Board findBestContinuation(int depth) {
        std::cout << "\nBranched Iterations: " << depth - this->depth;

        if (activePlayer == WHITE) iterateMax(depth, -100000000, 100000000);
        else iterateMin(depth, -100000000, 100000000);

        Board bestCont;
        double bestEval = 100000000 * (1-(2*(activePlayer==WHITE)));

        if (activePlayer == WHITE) {
            for (Board* cont : continuations) {
                double eval = (*cont).evaluation;
                if (eval > bestEval) {
                    bestEval = eval;
                    bestCont = (*cont);
                }
            }
        }
        else {
            for (Board* cont : continuations) {
                double eval = (*cont).evaluation;
                if (eval < bestEval) {
                    bestEval = eval;
                    bestCont = (*cont);
                }
            }
        }
        
        std::cout << "\nBranched Eval: " << bestEval
                  << "\nBranched Depth: " << this->depth;

        return bestCont;
    }
};

class BotNoAB {
  public:
    int evalNoAB(int depth, Board board) {
        if (depth <= 0 || board.gameOver()) return board.evaluate();
        else 
            return 
                evalNoAB(
                    depth-1,
                    board.branch(
                        findBestMoveNoAB(depth, board)));
    }

    std::vector<Square> findBestMoveNoAB(int depth, Board board) {
        std::vector<std::vector<Square>> allMoves = board.getAllMoves();
        std::vector<Square> bestMove = allMoves[0];
        int bestEval = evalNoAB(depth-1, board.branch(bestMove)) * (1 - (2*(board.toMove() == BLACK)));
        for (std::vector<Square> move : allMoves) {
            int score = evalNoAB(depth-1, board.branch(bestMove)) * (1 - (2*(board.toMove() == BLACK)));
            if (score > bestEval) {
                bestEval = score;
                bestMove = move;
            }
        }
        return bestMove;
    }

    std::vector<Square> findBestMoveNoAB(Board board) { return findBestMoveNoAB(4, board); }

};

class BotAB {
        int miniMin(Board board, int depth, int bestFound[2]) {
        if (depth <= 0 || board.gameOver()) return board.evaluate();
        
        std::vector<std::vector<Square>> allMoves = board.getAllMoves();
        int bestEval = 1000000;

        for (std::vector<Square> move : allMoves) {
            int score = miniMax(board.branch(move), depth-1, bestFound);
            if (score < bestEval) {
                bestEval = score;
                if (score < bestFound[BLACK]) {
                    bestFound[BLACK] = score;
                }
            }
            if (score > bestFound[WHITE]) {
                return score;
            }
        }
        return bestEval;
    }

    int miniMax(Board board, int depth, int bestFound[2]) {
        if (depth <= 0 || board.gameOver()) return board.evaluate();
        
        std::vector<std::vector<Square>> allMoves = board.getAllMoves();
        int bestEval = -1000000;

        for (std::vector<Square> move : allMoves) {
            int score = miniMin(board.branch(move), depth-1, bestFound);
            if (score > bestEval) {
                bestEval = score;
                if (score > bestFound[WHITE]) {
                    bestFound[WHITE] = score;
                }
            }
            if (score < bestFound[BLACK]) {
                return score;
            }
        }
        return bestEval;
        
    }

    public:

    std::vector<Square> findBestMove(int depth, Board board) {
        int bestFoundInits[2] = {-1000000, 1000000};
        std::vector<std::vector<Square>> allMoves = board.getAllMoves();

        std::vector<Square> bestMove = allMoves[0];
        if (board.toMove() == WHITE) {
            int bestEval = -1000000;

            for (std::vector<Square> move : allMoves) {
                int score = miniMin(board.branch(move), depth-1, bestFoundInits);// * (1 - (2*(activePlayer == BLACK)));
                if (score > bestEval) {
                    bestEval = score;
                    bestMove = move;
                }
            }
            std::cout << "\nAB Eval: " << bestEval;
        }
        else {
            int bestEval = 1000000;

            for (std::vector<Square> move : allMoves) {
                int score = miniMax(board.branch(move), depth-1, bestFoundInits);// * (1 - (2*(activePlayer == BLACK)));
                if (score < bestEval) {
                    bestEval = score;
                    bestMove = move;
                }
            }
            std::cout << "\nAB Eval: " << bestEval;
        }

        return bestMove;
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

        std::cout 
            << (board.toMove() == WHITE ? "X" : "O") << " TO MOVE\n"
            << "\nPick a piece to move: ";
        std::cin >> in;
        while (!board.isValidStart(Square::fromStr(in))) {
            std::cout << "Pick a moveable piece: ";
            std::cin >> in;
        }
        userMove.push_back(Square::fromStr(in));

        std::cout << "Pick a destination: ";
        std::cin >> in;
        userMove.push_back(Square::fromStr(in));
        while (!board.isValidPartialMove(userMove)) {
            std::cout << "Pick a valid destination: ";
            std::cin >> in;
            userMove[1] = Square::fromStr(in);
        }

        while (!board.isValidMove(userMove)) {
            std::cout << board.branch(userMove).toString();
            std::cout << "Jump! Pick another destination: ";
            std::cin >> in;
            userMove.push_back(Square::fromStr(in));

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

int botABVbotNoAB() {
    Board board;
    BotNoAB botNoAB;
    BotAB botAB;
    
    while (!board.gameOver()) {
        std::cout << "-----------------------------"
            << board.toString(board.getMoveablePieces())
            << (board.toMove() == WHITE ? "NO AB" : "NewAB") << " TO MOVE\n"
            << "Thinking...\n";
        std::vector<Square> botMove = board.toMove() == WHITE ? botNoAB.findBestMoveNoAB(5, board) : botAB.findBestMove(7, board);
        board.doMove(botMove);
        std::cout << board.toString(botMove[0].getBit() + botMove[botMove.size()-1].getBit())
            << "Move played!\n";
    }
    std::cout << board.toString()
              << "\n\n|---------------------------|\n"
              << "|   GAME OVER: " << (board.toMove() == WHITE ? "NewAB" : "NO AB") << " WINS   |" 
              << "\n|---------------------------|\n";
    return 0;
}

int branchedvbranchless() {
    Board board;
    BotAB botAB;
    
    while (!board.gameOver()) {
        std::cout << "-----------------------------\n"
            << (board.toMove() == WHITE ? "BRANCHLESS" : "BRANCHED") << " TO MOVE\n"
            << "Thinking...\n";

        if (board.toMove() != WHITE) {
            std::vector<Square> botMove = botAB.findBestMove(6, board);
            board = board.commitMove(botMove);
            std::cout << board.toString(botMove[0].getBit() + botMove[botMove.size()-1].getBit())
                << "Move played!\n";
        }
        else {
            Board newBoard = board.findBestContinuation(board.depth == 0 ? 6 : 8);
            std::cout << newBoard.toString(newBoard.pieces[board.toMove()] ^ board.pieces[board.toMove()])
                << "Move played!\n";
            board = newBoard;
        }
    }
    std::cout << board.toString()
              << "\n\n|---------------------------|\n"
              << "|  GAME OVER: " << (board.toMove() == WHITE ? "BRANCH" : "NO BRA") << " WINS   |" 
              << "\n|---------------------------|\n";
    return 0;
}
    
int main() {

    branchedvbranchless();
}