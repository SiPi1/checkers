#pragma once

#include <chrono>

class Timer
{
private:
	// Type aliases to make accessing nested type easier
	using Clock = std::chrono::steady_clock;
	using Second = std::chrono::duration<double, std::ratio<1> >;

	std::chrono::time_point<Clock> m_beg { Clock::now() };

public:
	void reset();

	double elapsed() const;

	static void wait(double secs);
};

#include <string>
#include <stdint.h>

#include "board.h"

class BoardUI {
public:
    static std::string toString(Board board, uint32_t highlight);

    static std::string toString(Board board);

	static std::string announce(std::string msg);

    static bool isValidStart(Board board, Square square);

    static bool isValidPartialMove(Board board, std::vector<Square> partialMove);

    static bool isValidMove(Board board, std::vector<Square> move);
};

#include "util.cpp"