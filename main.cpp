#include <iostream>
#include <vector>
#include <stdint.h>
#include <string>
#include <unordered_map>
#include <random>
#include <chrono>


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

class Timer
{
private:
	// Type aliases to make accessing nested type easier
	using Clock = std::chrono::steady_clock;
	using Second = std::chrono::duration<double, std::ratio<1> >;

	std::chrono::time_point<Clock> m_beg { Clock::now() };

public:
	void reset()
	{
		m_beg = Clock::now();
	}

	double elapsed() const
	{
		return std::chrono::duration_cast<Second>(Clock::now() - m_beg).count();
	}
};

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
    uint32_t bit = 0;

    uint32_t getBit() {
        return bit;
    }

    int getRow() {
        return 
            (((bit&ROW_1) > 0) * 0)
            + (((bit&ROW_2) > 0) * 1)
            + (((bit&ROW_3) > 0) * 2)
            + (((bit&ROW_4) > 0) * 3)
            + (((bit&ROW_5) > 0) * 4)
            + (((bit&ROW_6) > 0) * 5)
            + (((bit&ROW_7) > 0) * 6)
            + (((bit&ROW_8) > 0) * 7);
    }

    int getCol() {
        return 
            (((bit&COL_1) > 0) * 0)
            + (((bit&COL_2) > 0) * 1)
            + (((bit&COL_3) > 0) * 2)
            + (((bit&COL_4) > 0) * 3)
            + (((bit&COL_5) > 0) * 4)
            + (((bit&COL_6) > 0) * 5)
            + (((bit&COL_7) > 0) * 6)
            + (((bit&COL_8) > 0) * 7);
    }

    static Square fromStr(std::string str) {

        return fromCoords('8' - str.data()[1], (str.data()[0] - 'a')/2);
    }

    static Square fromBit(uint32_t board) {
        Square square;

        square.bit = board;

        return square;
    }

    static Square fromCoords(int row, int col) {
        Square square;
        square.bit = (1<<(row*4 + col));
        return square;
    }

    Square transform(bool left, bool down) {
        return Square::fromBit(
            transformBits(
                bit,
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
        return 
            hasher(
                std::to_string(kings) 
                + std::to_string(pieces[0]) 
                + std::to_string(pieces[1]) 
                + std::to_string(activePlayer) 
                + std::to_string(activePlayer));
                
        //(pieces[0] | (((uint64_t)pieces[1])<<31)) ^ hasher(std::to_string(kings)) ^ (activePlayer == WHITE);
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
            for (square.bit = 1; square.bit > 0; square.bit = square.bit<<1) {
                if ((square.getBit() & jumps) > 0) {
                    std::vector<std::vector<Square>> toAdd = getJumps(square);
                    moves.insert(moves.end(), toAdd.begin(), toAdd.end());
                }
            }
        
        else {
            uint32_t slides = getSlides();
            for (square.bit = 1; square.bit > 0; square.bit = square.bit<<1) {
                if ((square.getBit() & slides) > 0) {
                    std::vector<std::vector<Square>> toAdd = getSlides(square);
                    moves.insert(moves.end(), toAdd.begin(), toAdd.end());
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
        return (3 + start.getRow() - end.getRow()) & 1;
    }

    
    static Square getJumpedSq(Square start, Square end) {
        return Square::fromBit(
            transformBits(
                start.bit, 
                start.getCol() >= end.getCol(), 
                start.getRow() < end.getRow()));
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
    int evalOld() {
        if (gameOver()) return 1000000 * (1 - (2 * (activePlayer == WHITE)));

        int materialBalance = 0;
        // int totalPieces = 0;
        uint32_t tempWhite = pieces[0];
        uint32_t tempBlack = pieces[1];
        uint32_t tempKings = kings;

        while ((tempWhite | tempBlack | tempKings) > 0) {
            materialBalance += 
            //pieces
            (nibbleLookupTable[tempWhite&15] - nibbleLookupTable[tempBlack&15])
            //kings
            + (nibbleLookupTable[tempWhite&tempKings&15] - nibbleLookupTable[tempBlack&tempKings&15]);

            // totalPieces += (tempWhite&1) + (tempBlack&1) + (tempKings&1);

            tempWhite = tempWhite>>4;
            tempBlack = tempBlack>>4;
            tempKings = tempKings>>4;
        }   

        return (materialBalance);
    }

    //+ is white winning, - is black winning
    int evaluate() {
        if (gameOver()) return 1000000 * (1 - (2 * (activePlayer == WHITE)));

        int whiteScore = 0;
        int blackScore = 0;
        // int totalPieces = 0;
        uint32_t tempWhite = pieces[0];
        uint32_t tempBlack = pieces[1];
        uint32_t tempKings = kings;

        uint32_t centralWhite = pieces[0] & CENTRAL_SQS;
        uint32_t centralBlack = pieces[1] & CENTRAL_SQS;
        
        uint32_t centralerWhite = pieces[0] & CENTRALER_SQS;
        uint32_t centralerBlack = pieces[1] & CENTRALER_SQS;

        while ((tempWhite | tempBlack) > 0) {
            whiteScore += 
            //material
            ((nibbleLookupTable[tempWhite&15] + nibbleLookupTable[tempWhite&tempKings&15])<<2)
            //central material
            + nibbleLookupTable[centralWhite&15] + nibbleLookupTable[centralerWhite&15];

            blackScore += 
            //material
            ((nibbleLookupTable[tempBlack&15] + nibbleLookupTable[tempBlack&tempKings&15])<<2)
            //central material
            + nibbleLookupTable[centralBlack&15] + nibbleLookupTable[centralerBlack&15];

            // totalPieces += (tempWhite&1) + (tempBlack&1) + (tempKings&1);

            tempWhite = tempWhite>>4;
            tempBlack = tempBlack>>4;
            tempKings = tempKings>>4;

            centralWhite = centralWhite>>4;
            centralBlack = centralBlack>>4;
            centralerWhite = centralerWhite>>4;
            centralerBlack = centralerBlack>>4;
        }   

        return (whiteScore - blackScore);
    }

    int iterateMax(int depth, int alpha, int beta) {
        if (evaluation == 1000000 || evaluation == -1000000) return evaluation;
        while (this->depth < depth) {
            int maxEval = -100000000;
            if (this->continuations.size() == 0) {
                std::vector<std::vector<Square>> allMoves = getAllMoves();
                
                for (int i = 0; i < allMoves.size(); i++) {
                    Board placeholder = branch(allMoves[i]);
                    Board* cont = new Board(placeholder.pieces[0], placeholder.pieces[1], placeholder.kings, placeholder.toMove());
                    if (allSearchedPositions.count(placeholder.hash()) == 0) {
                        cont->evaluation = cont->evaluate();
                        allSearchedPositions.insert({cont->hash(), cont});
                    }
                    else {
                        // if (cont->isEquivalent(*allSearchedPositions[cont->hash()]))
                        cont = allSearchedPositions[cont->hash()];
                        // else {
                        //     cont->evaluation = cont->evaluate();
                        //     std::cout 
                        //     << "\nTRANSPOSE MISS: w:" << cont->pieces[0] 
                        //     << " b:" << cont->pieces[1] 
                        //     << " k: " << cont->kings 
                        //     << " h:" << cont->hash() 
                        //     << " hk:" << hasher(std::to_string(cont->kings));
                        // }
                    }

                    if (cont->evaluation > maxEval) {
                        maxEval = cont->evaluation;
                        continuations.insert(continuations.begin(), cont);
                    }
                    else 
                        continuations.emplace_back(cont);
                }

            }
            else {
                for (int i = 0; i < continuations.size(); i++) {
                    int eval = continuations[i]->iterateMin(this->depth, alpha, beta);
                    if (eval > maxEval) {
                        maxEval = eval;
                        if (eval > alpha) {
                            alpha = eval;
                        }
                        std::iter_swap(continuations.begin(), continuations.begin() + i);
                    }
                    if (eval >= beta) {
                        i = continuations.size();
                    }
                }
            }

            this->depth++;
            this->evaluation = maxEval;
        }
        return this->evaluation;
    }

    int iterateMin(int depth, int alpha, int beta) {
        if (gameOver()) return evaluation;
        while (this->depth < depth) {
            int minEval = 100000000;
            if (this->continuations.size() == 0) {
                std::vector<std::vector<Square>> allMoves = getAllMoves();
                
                for (int i = 0; i < allMoves.size(); i++) {
                    Board placeholder = branch(allMoves[i]);
                    Board* cont = new Board(placeholder.pieces[0], placeholder.pieces[1], placeholder.kings, placeholder.toMove());
                    if (allSearchedPositions.count(placeholder.hash()) == 0) {
                        cont->evaluation = cont->evaluate();
                        allSearchedPositions.insert({cont->hash(), cont});
                    }
                    else {
                        // if (cont->isEquivalent(*allSearchedPositions[cont->hash()]))
                        cont = allSearchedPositions[cont->hash()];
                        // else {
                        //     cont->evaluation = cont->evaluate();
                        //     std::cout 
                        //     << "\nTRANSPOSE MISS: w:" << cont->pieces[0] 
                        //     << " b:" << cont->pieces[1] 
                        //     << " k: " << cont->kings 
                        //     << " h:" << cont->hash() 
                        //     << " hk:" << hasher(std::to_string(cont->kings));
                        // }
                    }

                    if (cont->evaluation < minEval) {
                        minEval = cont->evaluation;
                        continuations.insert(continuations.begin(), cont);
                    }
                    else 
                        continuations.emplace_back(cont);
                }

            }
            else {
                for (int i = 0; i < continuations.size(); i++) {
                    int eval = continuations[i]->iterateMax(this->depth, alpha, beta);
                    if (eval < minEval) {
                        minEval = eval;
                        if (eval < beta) {
                            beta = eval;
                        }
                        std::iter_swap(continuations.begin(), continuations.begin() + i);
                    }
                    if (eval <= alpha) {
                        i = continuations.size();
                    }
                }
            }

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
        
        std::cout << "\nBranched Eval: " << bestEval/4
                  << "\nBranched Depth: " << this->depth;

        return bestCont;
    }
};

class BotAB {

        int evaluate(Board b) {
            if (b.gameOver()) return 1000000 * (1 - (2 * (b.toMove() == WHITE)));

            int materialBalance = 0;
            // int totalPieces = 0;
            uint32_t tempWhite = b.pieces[0];
            uint32_t tempBlack = b.pieces[1];
            uint32_t tempKings = b.kings;

            while ((tempWhite | tempBlack | tempKings) > 0) {
                materialBalance += 
                //pieces
                (nibbleLookupTable[tempWhite&15] - nibbleLookupTable[tempBlack&15])
                //kings
                + (nibbleLookupTable[tempWhite&tempKings&15] - nibbleLookupTable[tempBlack&tempKings&15]);

                // totalPieces += (tempWhite&1) + (tempBlack&1) + (tempKings&1);

                tempWhite = tempWhite>>4;
                tempBlack = tempBlack>>4;
                tempKings = tempKings>>4;
            }   

            return (materialBalance);
        }

        int miniMin(Board board, int depth, int bestFound[2]) {
        if (depth <= 0 || board.gameOver()) return evaluate(board);
        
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
        if (depth <= 0 || board.gameOver()) return evaluate(board);
        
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

int branchedvbranchless() {
    Board board;
    BotAB botAB;
    
    while (!board.gameOver()) {
        std::cout << "-----------------------------\n"
            << (board.toMove() != WHITE ? "BRANCHLESS" : "BRANCHED") << " TO MOVE\n"
            << "Thinking...\n";

        if (board.toMove() != WHITE) {
            std::vector<Square> botMove = botAB.findBestMove(6, board);
            board = board.commitMove(botMove);
            std::cout << board.toString(botMove[0].getBit() + botMove[botMove.size()-1].getBit())
                << "Move played!\n";
        }
        else {
            Board newBoard = board.findBestContinuation(board.depth == 0 ? 8 : 12);
            std::cout << newBoard.toString(newBoard.pieces[board.toMove()] ^ board.pieces[board.toMove()])
                << "Move played!\n";
            board = newBoard;
        }
    }
    std::cout << board.toString()
              << "\n\n|---------------------------|\n"
              << "|  GAME OVER: " << (board.toMove() != WHITE ? "BRANCH" : "NO BRA") << " WINS   |" 
              << "\n|---------------------------|\n";
    return 0;
}

int branchlessConversionTest() {
    Board board;

    board.pieces[0] -= 1;
    
    while (!board.gameOver()) {
        std::cout << "-----------------------------\n"
            << (board.toMove() != WHITE ? "BRANCHLESS" : "BRANCHED") << " TO MOVE\n"
            << "Thinking...\n";

        Board newBoard = board.findBestContinuation(board.depth == 0 ? 12 : 14);
        std::cout << newBoard.toString(newBoard.pieces[board.toMove()] ^ board.pieces[board.toMove()])
            << "Move played!\n";
        board = newBoard;
        
    }
    std::cout << board.toString()
              << "\n\n|---------------------------|\n"
              << "|     GAME OVER: " << (board.toMove() == WHITE ? "O" : "X") << " WINS     |" 
              << "\n|---------------------------|\n";
    return 0;
}

void genRandomPos() {
    Board board;
    BotAB botAB;
    std::vector<Board> testPositions;
    testPositions.push_back(board);
    
    while (!board.gameOver()) {
        std::cout << "-----------------------------\n"
            << (board.toMove() == WHITE ? "BRANCHLESS" : "BRANCHED") << " TO MOVE\n"
            << "Thinking...\n";

        if (board.toMove() == WHITE) {
            std::vector<Square> botMove = botAB.findBestMove(4, board);
            board = board.commitMove(botMove);
            std::cout << board.toString(botMove[0].getBit() + botMove[botMove.size()-1].getBit())
                << "Move played!\n";
        }
        else {
            Board newBoard = board.findBestContinuation(board.depth == 0 ? 8 : 12);
            std::cout << newBoard.toString(newBoard.pieces[board.toMove()] ^ board.pieces[board.toMove()])
                << "Move played!\n";
            board = newBoard;
        }
    }

    while (testPositions.size() < 20) {
        srand(std::chrono::steady_clock::now().time_since_epoch().count());
        int selectPos = rand() % allSearchedPositions.size();
        for (std::pair<uint64_t, Board*> pos : allSearchedPositions) {
            if (selectPos == 0) {
                testPositions.push_back(*pos.second);
                break;
            }
            selectPos--;
        }
    }

    std::cout << board.toString()
              << "\n\n|----------------------------|\n"
              <<     "|  10 MOVE SAMPLE GENERATED  |" 
              <<   "\n|----------------------------|\n";

    std::cout << "CODE:\n\n"
              << "std::vector<Board> testPositions = {\n";

    for (Board pos : testPositions) {
        std::cout << "  Board::fromData("
                  << pos.pieces[0] << ", "
                  << pos.pieces[1] << ", "
                  << pos.kings << ", "
                  << pos.toMove() << "),\n";
    }
    std::cout << "  Board::fromData("
                << board.pieces[0] << ", "
                << board.pieces[1] << ", "
                << board.kings << ", "
                << board.toMove() << ")};";

}

std::vector<Board> random10Pos() {
    std::vector<Board> testPositions = {
        Board::fromData(4095, 4293918720, 0, 0),
        Board::fromData(34816000, 134217764, 1048612, 1),
        Board::fromData(672284672, 33026, 536870914, 0),
        Board::fromData(69664768, 1073743892, 67108868, 1),
        Board::fromData(605029376, 386, 603979778, 1),
        Board::fromData(1076428800, 134250576, 1073741840, 1),
        Board::fromData(2555904, 524420, 2097156, 1),
        Board::fromData(540278784, 4227108, 536870916, 0),
        Board::fromData(537920512, 295200, 536870944, 1),
        Board::fromData(1611662336, 4256, 1610612768, 0),
        Board::fromData(100745216, 134251012, 33554948, 0),
        Board::fromData(67567616, 134251010, 67108866, 0),
        Board::fromData(559940608, 134357120, 536879104, 1),  
        Board::fromData(4277248, 2228354, 4194306, 1),
        Board::fromData(2170880, 1077936256, 4202496, 1),
        Board::fromData(84164608, 134220304, 67109376, 1),
        Board::fromData(687865856, 67665920, 603979776, 0),
        Board::fromData(553648128, 2277376, 538968064, 0),
        Board::fromData(939524096, 2129984, 805306432, 1),
        Board::fromData(553779200, 6240, 536870944, 1),
        Board::fromData(536962048, 1075872256, 536871424, 0)};
    return testPositions;
}

void timeTest() {
    std::vector<Board> testPositions = random10Pos();
    Timer t;
    std::vector<std::pair<double, double>> timeDeltas;

    for (Board pos : testPositions) {
        std::cout << "-------------------------------------\n"
                  << "FINDING BEST MOVE:\n" << pos.toString();

        Board cleanBoard = pos;

        t.reset();
        std::cout << "\n OLD ALGORITHM:";
        Board newBoardOld = cleanBoard.findBestContinuation(12);
        std::cout << newBoardOld.toString(newBoardOld.pieces[pos.toMove()] ^ pos.pieces[pos.toMove()])
            << "Move found!\n";
        double oldTime = t.elapsed();
        allSearchedPositions.clear();

        t.reset();
        std::cout << "\n NEW ALGORITHM:";
        Board newBoard = pos.findBestContinuation(12);
        std::cout << newBoard.toString(newBoard.pieces[pos.toMove()] ^ pos.pieces[pos.toMove()])
            << "Move found!\n";
        double newTime = t.elapsed();
        allSearchedPositions.clear();

        timeDeltas.push_back({oldTime, newTime});
    }

    double average = 0;
    for (std::pair<double, double> p : timeDeltas) {
        average += p.first - p.second;
    }
    average /= timeDeltas.size();

    std::cout << "\n\n----------------------------\n"
              <<     "    DONE! Time Saved: " << average
              << "\nTRIALS:\n";
    for (std::pair<double, double> p : timeDeltas) {
        std::cout << "\n old: " << p.first << "\tnew: " << p.second << "\tdelta: " << p.first - p.second;
    }
    std::cout  <<   "\n\n----------------------------\n";

}

void timetest2() {
    genRandomPos();

    Timer t;

    std::cout << "\n\n\n\n-------------------------------------\n"
                << "EVALUATING POSITIONS:\n";


    t.reset();
    std::cout << "\n OLD ALGORITHM:";   
    for (std::pair<uint64_t, Board*> pos : allSearchedPositions) {
        pos.second->evalOld();
    }
    double oldTime = t.elapsed();

    t.reset();
    std::cout << "\n NEW ALGORITHM:";
    for (std::pair<uint64_t, Board*> pos : allSearchedPositions) {
        pos.second->evaluate();
    }
    double newTime = t.elapsed();


    
    std::cout << "\n\n----------------------------\n"
              <<     "    DONE! Time Saved: " << oldTime - newTime
              << "\nTRIALS:\n";
    std::cout << "\n old: " << oldTime << "\tnew: " << newTime;
    std::cout  <<   "\n\n----------------------------\n";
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

        while (true) {
            for (int i = 0; i < 4; i++) {
                jumped = Board::getJumpedSq(start, end);
                std::cout << Board::fromData(start.getBit() + end.getBit(), jumped.getBit(), jumped.getBit(), 1).toString();

                start.bit = start.bit << 1;
                end.bit = end.bit << 1;
            }
            std::cin >> in;
            std::cout << "---------------------------------\n";
        }
        // for (int i = 0; i < 4; i++) {
        //     jumped = Board::getJumpedSq(start, end);
        //     Board::fromData(start.getBit() + end.getBit(), jumped.getBit(), jumped.getBit()).print();

        //     start.col++;
        //     end.col++;
        // }
    }
}
        
int main() {
    jumpSqUnitTest();
}