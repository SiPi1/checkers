#include <iostream>
#include <vector>
#include <stdint.h>
#include <string>
#include <unordered_map>
#include <random>

#include "util.h"
#include "bitmanip.h"
#include "board.h"
#include "simplebot.h"

int gameLoop() {
    Board board;
    std::string in;
    std::vector<Square> userMove;
    
    while (!board.gameOver()) {
        std::cout << BoardUI::toString(board, board.getMoveablePieces());
        in = "";
        userMove.clear();

        std::cout 
            << (board.toMove() == WHITE ? "X" : "O") << " TO MOVE\n"
            << "\nPick a piece to move: ";
        std::cin >> in;
        while (!BoardUI::isValidStart(board, Square::fromStr(in))) {
            std::cout << "Pick a moveable piece: ";
            std::cin >> in;
        }
        userMove.push_back(Square::fromStr(in));

        std::cout << "Pick a destination: ";
        std::cin >> in;
        userMove.push_back(Square::fromStr(in));
        while (!BoardUI::isValidPartialMove(board, userMove)) {
            std::cout << "Pick a valid destination: ";
            std::cin >> in;
            userMove[1] = Square::fromStr(in);
        }

        while (!BoardUI::isValidMove(board, userMove)) {
            std::cout << BoardUI::toString(board.branch(userMove));
            std::cout << "Jump! Pick another destination: ";
            std::cin >> in;
            userMove.push_back(Square::fromStr(in));

            while (!BoardUI::isValidPartialMove(board, userMove)) {
                std::cout << "Pick a valid destination: ";
                std::cin >> in;
                userMove[userMove.size()-1] = Square::fromStr(in);
            }
        }
        board.doMove(userMove);
    }
    std::cout << BoardUI::toString(board)
              << "\n\n|---------------------------|\n"
              << "|     GAME OVER: " << (board.toMove() == WHITE ? "O" : "X") << " WINS     |" 
              << "\n|---------------------------|\n";
    return 0;
}

int gameLoopBot(bool hard) {
    Board board;
    std::string in;
    std::vector<Square> userMove;
    BotAB botAB;
    
    while (!board.gameOver()) {
        //Player's turn
        std::cout << BoardUI::toString(board, board.getMoveablePieces());
        in = "";
        userMove.clear();

        std::cout 
            << (board.toMove() == WHITE ? "X" : "O") << " TO MOVE\n"
            << "\nPick a piece to move: ";
        std::cin >> in;
        while (!BoardUI::isValidStart(board, Square::fromStr(in))) {
            std::cout << "Pick a moveable piece: ";
            std::cin >> in;
        }
        userMove.push_back(Square::fromStr(in));

        std::cout << "Pick a destination: ";
        std::cin >> in;
        userMove.push_back(Square::fromStr(in));
        while (!BoardUI::isValidPartialMove(board, userMove)) {
            std::cout << "Pick a valid destination: ";
            std::cin >> in;
            userMove[1] = Square::fromStr(in);
        }

        while (!BoardUI::isValidMove(board, userMove)) {
            std::cout << BoardUI::toString(board.branch(userMove));
            std::cout << "Jump! Pick another destination: ";
            std::cin >> in;
            userMove.push_back(Square::fromStr(in));

            while (!BoardUI::isValidPartialMove(board, userMove)) {
                std::cout << "Pick a valid destination: ";
                std::cin >> in;
                userMove[userMove.size()-1] = Square::fromStr(in);
            }
        }
        board.doMove(userMove);

        //Bot's turn
        if (hard) {
            Board newBoard = board.findBestContinuation(board.depth == 0 ? 8 : 12);
            std::cout << BoardUI::toString(newBoard, newBoard.pieces[board.toMove()] ^ board.pieces[board.toMove()])
                << "Move played!\n";
            board = newBoard;
        }
        else {
            std::vector<Square> botMove = botAB.findBestMove(6, board);
            board = board.commitMove(botMove);
            std::cout << BoardUI::toString(board, botMove[0].getBit() + botMove[botMove.size()-1].getBit())
                << "Move played!\n";
        }

    }
    std::cout << BoardUI::toString(board)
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
            std::cout << BoardUI::toString(board, botMove[0].getBit() + botMove[botMove.size()-1].getBit())
                << "Move played!\n";
        }
        else {
            Board newBoard = board.findBestContinuation(board.depth == 0 ? 8 : 12);
            std::cout << BoardUI::toString(newBoard, newBoard.pieces[board.toMove()] ^ board.pieces[board.toMove()])
                << "Move played!\n";
            board = newBoard;
        }
    }
    std::cout << BoardUI::toString(board)
              << "\n\n|---------------------------|\n"
              << "|  GAME OVER: " << (board.toMove() != WHITE ? "BRANCH" : "NO BRA") << " WINS   |" 
              << "\n|---------------------------|\n";
    return 0;
}

int conversionTest() {
    Board board;
    board.kings = 1;

    //board.pieces[0] -= 1;
    
    while (!board.gameOverCertain()) {
        std::cout << "-----------------------------\n"
            << (board.toMove() == WHITE ? "X" : "O") << " TO MOVE\n"
            << "Thinking...\n";

        Board newBoard = board.findBestContinuation(board.depth == 0 ? 12 : 14);
        std::cout << BoardUI::toString(newBoard, newBoard.pieces[board.toMove()] ^ board.pieces[board.toMove()])
            << "Move played!\n";
        board = newBoard;
        
    }
    
    std::cout << BoardUI::toString(board)
              << BoardUI::announce(
                board.evaluation == 0 
                ? "GAME OVER: DRAW" 
                : (board.evaluation > 0 
                    ? "GAME OVER: X WINS" 
                    : "GAME OVER: O WINS"));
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
            std::cout << BoardUI::toString(board, botMove[0].getBit() + botMove[botMove.size()-1].getBit())
                << "Move played!\n";
        }
        else {
            Board newBoard = board.findBestContinuation(board.depth == 0 ? 8 : 12);
            std::cout << BoardUI::toString(newBoard, newBoard.pieces[board.toMove()] ^ board.pieces[board.toMove()])
                << "Move played!\n";
            board = newBoard;
        }
    }

    while (testPositions.size() < 20) {
        srand(std::chrono::steady_clock::now().time_since_epoch().count());
        int selectPos = rand() % Board::allSearchedPositions.size();
        for (std::pair<uint64_t, Board*> pos : Board::allSearchedPositions) {
            if (selectPos == 0) {
                testPositions.push_back(*pos.second);
                break;
            }
            selectPos--;
        }
    }

    std::cout << BoardUI::toString(board)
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
                  << "FINDING BEST MOVE:\n" << BoardUI::toString(pos);

        Board cleanBoard = pos;

        t.reset();
        std::cout << "\n OLD ALGORITHM:";
        Board newBoardOld = cleanBoard.findBestContinuation(12);
        std::cout << BoardUI::toString(newBoardOld, newBoardOld.pieces[pos.toMove()] ^ pos.pieces[pos.toMove()])
            << "Move found!\n";
        double oldTime = t.elapsed();
        Board::allSearchedPositions.clear();

        t.reset();
        std::cout << "\n NEW ALGORITHM:";
        Board newBoard = pos.findBestContinuation(12);
        std::cout << BoardUI::toString(newBoard, newBoard.pieces[pos.toMove()] ^ pos.pieces[pos.toMove()])
            << "Move found!\n";
        double newTime = t.elapsed();
        Board::allSearchedPositions.clear();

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
    for (std::pair<uint64_t, Board*> pos : Board::allSearchedPositions) {
        pos.second->evalOld();
    }
    double oldTime = t.elapsed();

    t.reset();
    std::cout << "\n NEW ALGORITHM:";
    for (std::pair<uint64_t, Board*> pos : Board::allSearchedPositions) {
        pos.second->evaluate();
    }
    double newTime = t.elapsed();


    
    std::cout << "\n\n----------------------------\n"
              <<     "    DONE! Time Saved: " << oldTime - newTime
              << "\nTRIALS:\n";
    std::cout << "\n old: " << oldTime << "\tnew: " << newTime;
    std::cout  <<   "\n\n----------------------------\n";
}

int main() {
    std::cout << "WELCOME! Please select mode:\n"
            << "-------------------\n"
            << "1 : play against memory bot\n"
            << "2 : play against simple bot\n"
            << "3 : watch memory and simple bot play\n"
            << "4 : watch memory bot convert\n";
    int in;
    std::cin >> in;
    while (in < 1 || in > 4) {
        std::cout << "\nPlease enter a number 1-4: ";
        std::cin >> in;
    }
    switch(in) {
        case 1:
        gameLoopBot(false);
        break;
        case 2:
        gameLoopBot(true);
        break;
        case 3:
        branchedvbranchless();
        break;
        case 4:
        conversionTest();
        break;
    }
}