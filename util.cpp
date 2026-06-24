#include "util.h"

void Timer::reset()
{
    m_beg = Clock::now();
}

double Timer::elapsed() const
{
    return std::chrono::duration_cast<Second>(Clock::now() - m_beg).count();
}

void Timer::wait(double secs) {
    std::chrono::time_point<Clock> m_beg { Clock::now() };

    while (std::chrono::duration_cast<Second>(Clock::now() - m_beg).count() < secs) {};
}

std::string BoardUI::toString(Board board, uint32_t highlight) {
    uint32_t tempWhite = board.pieces[WHITE];
    uint32_t tempBlack = board.pieces[BLACK];
    uint32_t tempKings = board.kings;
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

std::string BoardUI::toString(Board board) {
    return toString(board, 0);
}

std::string BoardUI::announce(std::string msg) {
    std::vector<std::string> submsgs;
    int maxSize = 0;

    //seperate lines in msg, find longest
    while (msg.find('\n') != -1) {
        if (msg.find('\n') > maxSize) {
            maxSize = msg.find('\n');
        }
        submsgs.push_back(msg.substr(0, msg.find('\n')));
        msg = msg.substr(msg.find('\n')+1);
    }
    if (msg.length() > maxSize) {
        maxSize = msg.length();
    }
    submsgs.push_back(msg);

    //define border
    std::string border = "|----------";

    while (border.length() < maxSize + 11) {
        border += "-";
    }
    border += "|";

    //build msg
    std::string announcement = border + "\n";
    for (std::string m : submsgs) {
        announcement += "|     " + m;
        for (int i = maxSize - m.length(); i > 0; i--) {
            announcement += " ";
        }
        announcement += "     |\n";
    }
    announcement += border + "\n";

    return announcement;
}

bool BoardUI::isValidStart(Board board, Square square) {
    return (board.getMoveablePieces() & square.getBit()) > 0;
}

bool BoardUI::isValidPartialMove(Board board, std::vector<Square> partialMove) {
    //if the move is a valid slide, return true.
    if (partialMove.size() < 2) return false;

    bool isValidSlide = (((transformBits(
                    partialMove[0].getBit(),
                    true, 
                    board.activePlayer == WHITE) 
                + transformBits(
                    partialMove[0].getBit(),
                    false, 
                    board.activePlayer == WHITE))
            + ((transformBits(
                    partialMove[0].getBit(),
                    true, 
                    board.activePlayer != WHITE) 
                + transformBits(
                    partialMove[0].getBit(),
                    false, 
                    board.activePlayer != WHITE))
                * ((partialMove[0].getBit() & board.kings) > 0)))
        & ~board.pieces[0]
        & ~board.pieces[1]
        & partialMove[1].getBit())
        > 0;
    //cycle the board through each move.
    Board branchedBoard = board.branch();
    bool isValidJump = true;

    for (int i = 0; i < partialMove.size() - 1; i++) {

        uint32_t forwardDests = (
                transformBits(
                    transformBits(
                        partialMove[i].getBit(),
                        true, 
                        board.activePlayer == WHITE),
                    true,
                    board.activePlayer == WHITE) 
                + 
                transformBits(
                    transformBits(
                        partialMove[i].getBit(),
                        false, 
                        board.activePlayer == WHITE),
                    false,
                    board.activePlayer == WHITE)
                );

        uint32_t backwardsDests = (
                transformBits(
                    transformBits(
                        partialMove[i].getBit(),
                        true, 
                        board.activePlayer != WHITE),
                    true,
                    board.activePlayer != WHITE) 
                + 
                transformBits(
                    transformBits(
                        partialMove[i].getBit(),
                        false, 
                        board.activePlayer != WHITE),
                    false,
                    board.activePlayer != WHITE)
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

        bool hasValidTarget = (Board::getJumpedSq(partialMove[i], partialMove[i+1]).getBit()
            & branchedBoard.pieces[(board.activePlayer+1)&1])
            > 0;

        isValidJump &= isValidJumpDest && hasValidTarget;
        branchedBoard.doMove(partialMove[i], partialMove[i+1]);
    }

    return isValidSlide || isValidJump;

}

bool BoardUI::isValidMove(Board board, std::vector<Square> move) {
    Square lastEnd = move[move.size()-1];

    if (move.size() < 2 || !Board::isJump(move[move.size()-2], lastEnd)) {
        return isValidPartialMove(board, move);
    }

    Board branchedBoard = board.branch(move);

    bool canJumpLeft = 
        //destination is empty
            (transformBits(
                transformBits(
                    lastEnd.getBit(),
                    true,
                    board.activePlayer == WHITE),
                true,
                board.activePlayer == WHITE) 
            & ~branchedBoard.pieces[0] 
            & ~branchedBoard.pieces[1])
            > 0
        && // has jumpable piece
            (transformBits(
                lastEnd.getBit(),
                true,
                board.activePlayer == WHITE) 
            & branchedBoard.pieces[(board.activePlayer+1)&1])
            > 0;

    bool canJumpRight = 
        //destination is empty
            (transformBits(
                transformBits(
                    lastEnd.getBit(),
                    false,
                    board.activePlayer == WHITE),
                false,
                board.activePlayer == WHITE) 
            & ~branchedBoard.pieces[0] 
            & ~branchedBoard.pieces[1])
            > 0
        && // has jumpable piece
            (transformBits(
                lastEnd.getBit(),
                false,
                board.activePlayer == WHITE) 
            & branchedBoard.pieces[(board.activePlayer+1)&1])
            > 0;

    bool canJumpBackLeft = 
        // is king
        ((lastEnd.getBit() & branchedBoard.kings) > 0)
        && // destination is empty
            (transformBits(
                transformBits(
                    lastEnd.getBit(),
                    true,
                    board.activePlayer != WHITE),
                true,
                board.activePlayer != WHITE) 
            & ~branchedBoard.pieces[0] 
            & ~branchedBoard.pieces[1])
            > 0
        && // has jumpable piece
            (transformBits(
                lastEnd.getBit(),
                true,
                board.activePlayer != WHITE) 
            & branchedBoard.pieces[(board.activePlayer+1)&1])
            > 0;

    bool canJumpBackRight =
        // is king
        ((lastEnd.getBit() & branchedBoard.kings) > 0)
        && // destination is empty
            (transformBits(
                transformBits(
                    lastEnd.getBit(),
                    false,
                    board.activePlayer != WHITE),
                false,
                board.activePlayer != WHITE) 
            & ~branchedBoard.pieces[0] 
            & ~branchedBoard.pieces[1])
            > 0
        && // has jumpable piece
            (transformBits(
                lastEnd.getBit(),
                false,
                board.activePlayer != WHITE) 
            & branchedBoard.pieces[(board.activePlayer+1)&1])
            > 0;

    return !(canJumpLeft || canJumpRight || canJumpBackLeft || canJumpBackRight) && isValidPartialMove(board, move);
}