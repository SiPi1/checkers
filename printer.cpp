#include <iostream>
#include <vector>
#include <stdint.h>
#include <string>
#include <unordered_map>
#include <random>

#include "bitmanip.h"
#include "util.h"
#include "board.h"

int main() {
    uint32_t white;
    uint32_t black;
    uint32_t kings;
    while (true) {
        std::cout << "\nEnter white: ";
        std::cin >> white;
        std::cout << "\nEnter black: ";
        std::cin >> black;
        std::cout << "\nEnter kings: ";
        std::cin >> kings;
        std::cout << BoardUI::toString(Board::fromData(white, black, kings, 0))
                 << "Material balance: " << Board::fromData(white, black, kings, 0).evaluate() << "\n";
    }
}