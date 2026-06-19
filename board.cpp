#include <vector>
#include <stdint.h>
#include <string>
#include <unordered_map>
#include <random>

#include "bitmanip.h"
#include "board.h"


std::hash<std::string> Board::hasher;

Board::Board() {};

Board::Board(uint32_t white, uint32_t black, uint32_t kings, int activePlayer) {
    this->pieces[WHITE] = white;
    this->pieces[BLACK] = black;
    this->kings = kings;
    this->activePlayer = activePlayer;
}


Board Board::fromData(uint32_t white, uint32_t black, uint32_t kings, int activePlayer) {
    return Board(white, black, kings, activePlayer);
}

uint64_t Board::hash() {
    return 
        hasher(
            std::to_string(kings) 
            + std::to_string(pieces[0]) 
            + std::to_string(pieces[1]) 
            + std::to_string(activePlayer)
            + std::to_string(activePlayer)
            + std::to_string(repetitionCode));
            
    //(pieces[0] | (((uint64_t)pieces[1])<<31)) ^ hasher(std::to_string(kings)) ^ (activePlayer == WHITE);
}

bool Board::isEquivalent(Board b) {//unused
    return (pieces[0] == b.pieces[0]) && (pieces[1] == b.pieces[1]) && (kings == b.kings) && (activePlayer = b.activePlayer);
}

uint32_t Board::getJumps() {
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

uint32_t Board::getSlides() {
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

uint32_t Board::getMoveablePieces() {

    uint32_t jumps = getJumps();
    if (jumps > 0) return jumps;
    return getSlides();
}


uint32_t Board::getPossibleMoves(Square piece) {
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

std::vector<std::vector<Square>> Board::getSlides(Square piece) {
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

std::vector<std::vector<Square>> Board::getJumps(Square piece) {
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

std::vector<std::vector<Square>> Board::getAllMoves() {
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

bool Board::isJump(Square start, Square end) {
    return (3 + start.getRow() - end.getRow()) & 1;
}

Square Board::getJumpedSq(Square start, Square end) {
    return Square::fromBit(
        transformBits(
            start.bit, 
            start.getCol() >= end.getCol(), 
            start.getRow() < end.getRow()));
}

void Board::doMove(std::vector<Square> move) {
    //execute full move
    for (int i = 0; i < move.size()-1; i++) {
        doMove(move[i], move[i+1]);
    }

    //promote pieces
    kings = kings | (move[move.size()-1].getBit() 
                            * ((move[move.size()-1].getBit() & PROMOTION_SQUARES) > 0));

    //swap active player
    activePlayer = (activePlayer+1)&1;
}

void Board::doMove(Square start, Square end) {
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

Board Board::commitMove(std::vector<Square> move) {
    Board result = branch(move);
    for (Board* cont : continuations) {
        if (result.pieces[0] == (*cont).pieces[0]
            && result.pieces[1] == (*cont).pieces[1]
            && result.kings == (*cont).kings) {

            // for safety
            result = *cont;
            result.history = this->history;
            Board* b = new Board();
            (*b) = *this;
            result.history.insert(result.history.begin(), b);

            return result;
        }
    }
    return result;//should never reach
}

Board Board::branch(std::vector<Square> move) {
    Board branchedBoard = *this;

    branchedBoard.doMove(move);

    Board* b = new Board();
    (*b) = *this;
    branchedBoard.history.insert(branchedBoard.history.begin(), b);

    branchedBoard.continuations.clear();
    return branchedBoard;
}

Board Board::branch(Square start, Square end) {
    Board branchedBoard = *this;
    branchedBoard.doMove(start, end);
    branchedBoard.continuations.clear();
    return branchedBoard;
}

Board Board::copy() {
    Board branchedBoard = *this;
    return branchedBoard;
}

bool Board::gameOver() {
    int repCounter = 0;
    for (Board* b : history) {
        repCounter += 1*isEquivalent(*b);

        //cheaty signal of almost-game-over, used in Board::iterate functions
        repetitionCode += repCounter*(repetitionCode==0);

        if (repCounter > 1) {
            evaluation = 0;
            return true;
        }
    }
    uint32_t pcs = getMoveablePieces();
    evaluation += (pcs == 0) * (1000000 * (1 - (2 * (activePlayer == WHITE))));
    return pcs == 0;
}

int Board::toMove() {return activePlayer;}
