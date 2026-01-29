#include "Rules.h"
#include "Board.h"
#include <cmath>
#include <algorithm>

bool Rules::isPathClear(const Board& board, sf::Vector2i start, sf::Vector2i end) {
    int dx = end.x - start.x;
    int dy = end.y - start.y;
    int steps = std::max(std::abs(dx), std::abs(dy));
    int xDir = (dx == 0) ? 0 : (dx / std::abs(dx));
    int yDir = (dy == 0) ? 0 : (dy / std::abs(dy));

    for (int i = 1; i < steps; i++) {
        if (board.getPieceAt(start.x + i * xDir, start.y + i * yDir) != 0) return false;
    }
    return true;
}

bool Rules::isPseudoLegal(const Board& board, sf::Vector2i start, sf::Vector2i end) {
    if (start == end) return false;

    int piece = board.getPieceAt(start.x, start.y);
    int target = board.getPieceAt(end.x, end.y);
    int type = std::abs(piece);
    int dx = end.x - start.x;
    int dy = end.y - start.y;
    int absDx = std::abs(dx);
    int absDy = std::abs(dy);

    // 不能吃己方
    if (target != 0 && (piece > 0) == (target > 0)) return false;

    bool isWhite = (piece > 0);
    int direction = isWhite ? -1 : 1;

    switch (type) {
    case 1: // Pawn
    {
        int startRow = isWhite ? 6 : 1;
        if (dx == 0) {
            if (dy == direction && target == 0) return true;
            if (start.y == startRow && dy == 2 * direction && target == 0 &&
                board.getPieceAt(start.x, start.y + direction) == 0) return true;
        }
        if (absDx == 1 && dy == direction) {
            if (target != 0) return true;
            if (canEnPassant(board, start, end)) return true;
        }
        return false;
    }
    case 2: // Knight
        return (absDx == 1 && absDy == 2) || (absDx == 2 && absDy == 1);
    case 3: // Bishop
        return (absDx == absDy) && isPathClear(board, start, end);
    case 4: // Rook
        return (dx == 0 || dy == 0) && isPathClear(board, start, end);
    case 5: // Queen
        return (dx == 0 || dy == 0 || absDx == absDy) && isPathClear(board, start, end);
    case 6: // King
        // [修复] 明确的国王移动逻辑
        // 普通移动 (包括斜向)
        if (absDx <= 1 && absDy <= 1) return true;

        // 王车易位
        if (canCastle(board, start, end)) return true;

        return false;
    }
    return false;
}

bool Rules::canCastle(const Board& board, sf::Vector2i start, sf::Vector2i end) {
    int piece = board.getPieceAt(start.x, start.y);
    if (std::abs(piece) != 6) return false;

    bool isWhite = (piece > 0);
    if (board.hasKingMoved(isWhite)) return false;

    int y = start.y;
    if (end.y != y) return false;

    bool isShort = (end.x == 6);
    bool isLong = (end.x == 2);
    if (!isShort && !isLong) return false;

    int rookX = isShort ? 7 : 0;
    int expectRook = isWhite ? 4 : -4;
    if (board.getPieceAt(rookX, y) != expectRook) return false;

    if (board.hasRookMoved(isWhite, isShort)) return false;

    if (!isPathClear(board, start, { rookX, y })) return false;

    if (isSquareAttacked(board, start, !isWhite)) return false;

    int step = isShort ? 1 : -1;
    if (isSquareAttacked(board, { start.x + step, y }, !isWhite)) return false;

    if (isSquareAttacked(board, end, !isWhite)) return false;

    return true;
}

bool Rules::canEnPassant(const Board& board, sf::Vector2i start, sf::Vector2i end) {
    auto lastMoveOpt = board.getLastMove();
    if (!lastMoveOpt.has_value()) return false;
    const auto& last = *lastMoveOpt;

    if (std::abs(last.pieceMoved) != 1) return false;
    if (std::abs(last.start.y - last.end.y) != 2) return false;

    if (last.end.y != start.y) return false;
    if (std::abs(last.end.x - start.x) != 1) return false;

    int dir = (board.getPieceAt(start.x, start.y) > 0) ? -1 : 1;
    if (end.x == last.end.x && end.y == start.y + dir) return true;

    return false;
}

bool Rules::isSquareAttacked(const Board& board, sf::Vector2i square, bool byWhite) {
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            int p = board.getPieceAt(j, i);
            if (p == 0) continue;
            bool isPieceWhite = (p > 0);

            if (isPieceWhite == byWhite) {
                // 简化判定，防止递归
                int type = std::abs(p);
                if (type == 6) { // King
                    if (std::abs(j - square.x) <= 1 && std::abs(i - square.y) <= 1) return true;
                }
                else if (type == 1) { // Pawn
                    int dir = isPieceWhite ? -1 : 1;
                    // 兵只能斜吃
                    if (i + dir == square.y && std::abs(j - square.x) == 1) return true;
                }
                else {
                    if (isPseudoLegal(board, { j, i }, square)) return true;
                }
            }
        }
    }
    return false;
}