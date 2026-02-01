#pragma once
#include <string>
#include <cmath>

// 替代 sf::Vector2i
struct Coord {
    int x;
    int y;
    bool operator==(const Coord& other) const { return x == other.x && y == other.y; }
    bool operator!=(const Coord& other) const { return !(*this == other); }
};

enum PieceType {
    None = 0,
    W_Pawn = 1, W_Knight = 2, W_Bishop = 3, W_Rook = 4, W_Queen = 5, W_King = 6,
    B_Pawn = -1, B_Knight = -2, B_Bishop = -3, B_Rook = -4, B_Queen = -5, B_King = -6
};

// 移动记录
struct MoveRecord {
    Coord start;
    Coord end;
    int pieceMoved = 0;
    int pieceCaptured = 0;
    int promotionPiece = 0;
    bool isEnPassant = false;
    bool isCastleShort = false;
    bool isCastleLong = false;
    std::string san;

    // 用于分支判断
    bool operator==(const MoveRecord& other) const {
        return start == other.start && end == other.end && promotionPiece == other.promotionPiece;
    }
};

inline bool isWhitePiece(int p) { return p > 0; }
inline bool isSameColor(int p1, int p2) {
    if (p1 == 0 || p2 == 0) return false;
    return (p1 > 0) == (p2 > 0);
}