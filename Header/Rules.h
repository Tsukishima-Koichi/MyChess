#pragma once
#include "Common.h"

class Board;

class Rules {
public:
    static bool isPseudoLegal(const Board& board, Coord start, Coord end);
    static bool canCastle(const Board& board, Coord start, Coord end);
    static bool canEnPassant(const Board& board, Coord start, Coord end);
    static bool isSquareAttacked(const Board& board, Coord square, bool byWhite);
    static bool isPathClear(const Board& board, Coord start, Coord end);
};