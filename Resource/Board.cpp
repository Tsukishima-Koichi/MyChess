#include "Board.h"
#include <algorithm>
#include <iostream>

Board::Board() : m_isWhiteTurn(true), m_status(GameStatus::Playing), m_currentMoveIndex(0) {
    int initialBoard[8][8] = {
        {-4, -2, -3, -5, -6, -3, -2, -4},
        {-1, -1, -1, -1, -1, -1, -1, -1},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 1,  1,  1,  1,  1,  1,  1,  1},
        { 4,  2,  3,  5,  6,  3,  2,  4}
    };
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            m_grid[i][j] = initialBoard[i][j];
}

int Board::getPieceAt(int x, int y) const {
    if (x < 0 || x >= 8 || y < 0 || y >= 8) return 0;
    return m_grid[y][x];
}

bool Board::isValidGeometry(sf::Vector2i start, sf::Vector2i end) {
    int piece = m_grid[start.y][start.x];
    int target = m_grid[end.y][end.x];
    int type = std::abs(piece);

    if (start == end) return false;
    if (target != 0 && (piece > 0) == (target > 0)) return false;

    int dx = end.x - start.x;
    int dy = end.y - start.y;
    int absDx = std::abs(dx);
    int absDy = std::abs(dy);

    switch (type) {
    case 1: // Pawn
    {
        int direction = (piece > 0) ? -1 : 1;
        int startRow = (piece > 0) ? 6 : 1;
        if (dx == 0) {
            if (dy == direction && target == 0) return true;
            if (start.y == startRow && dy == 2 * direction && target == 0 && m_grid[start.y + direction][start.x] == 0) return true;
        }
        if (absDx == 1 && dy == direction && target != 0) return true;
        return false;
    }
    case 2: // Knight
        return (absDx == 1 && absDy == 2) || (absDx == 2 && absDy == 1);
    case 3: // Bishop
        if (absDx == absDy) return isPathClear(start, end);
        return false;
    case 4: // Rook
        if (dx == 0 || dy == 0) return isPathClear(start, end);
        return false;
    case 5: // Queen
        if (dx == 0 || dy == 0 || absDx == absDy) return isPathClear(start, end);
        return false;
    case 6: // King
        return absDx <= 1 && absDy <= 1;
    }
    return false;
}

bool Board::isPathClear(sf::Vector2i start, sf::Vector2i end) {
    int dx = end.x - start.x;
    int dy = end.y - start.y;
    int steps = std::max(std::abs(dx), std::abs(dy));
    int xDir = (dx == 0) ? 0 : (dx / std::abs(dx));
    int yDir = (dy == 0) ? 0 : (dy / std::abs(dy));

    for (int i = 1; i < steps; i++) {
        if (m_grid[start.y + i * yDir][start.x + i * xDir] != 0) return false;
    }
    return true;
}

bool Board::testMove(sf::Vector2i start, sf::Vector2i end) {
    int piece = m_grid[start.y][start.x];
    int target = m_grid[end.y][end.x];

    m_grid[end.y][end.x] = piece;
    m_grid[start.y][start.x] = 0;

    bool mySide = (piece > 0);
    bool safe = !isInCheck(mySide);

    m_grid[start.y][start.x] = piece;
    m_grid[end.y][end.x] = target;

    return safe;
}

std::vector<sf::Vector2i> Board::getValidMoves(sf::Vector2i start) {
    std::vector<sf::Vector2i> moves;
    if (m_status != GameStatus::Playing) return moves;

    int piece = m_grid[start.y][start.x];
    if (piece == 0) return moves;
    if ((piece > 0) != m_isWhiteTurn) return moves;

    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            sf::Vector2i end = { j, i };
            if (isValidGeometry(start, end)) {
                if (testMove(start, end)) {
                    moves.push_back(end);
                }
            }
        }
    }
    return moves;
}

bool Board::tryMove(sf::Vector2i start, sf::Vector2i end) {
    std::vector<sf::Vector2i> valid = getValidMoves(start);
    bool isLegal = false;
    for (auto& p : valid) { if (p == end) { isLegal = true; break; } }
    if (!isLegal) return false;

    if (m_currentMoveIndex < m_history.size()) {
        m_history.erase(m_history.begin() + m_currentMoveIndex, m_history.end());
    }

    int piece = m_grid[start.y][start.x];
    int target = m_grid[end.y][end.x];

    MoveRecord record;
    record.start = start;
    record.end = end;
    record.pieceMoved = piece;
    record.pieceCaptured = target;
    record.notation = generateNotation(start, end, piece);

    m_grid[end.y][end.x] = piece;
    m_grid[start.y][start.x] = 0;

    m_history.push_back(record);
    m_currentMoveIndex++;
    m_isWhiteTurn = !m_isWhiteTurn;

    updateGameStatus();
    return true;
}

void Board::undo() {
    if (!canUndo()) return;

    m_currentMoveIndex--;
    const MoveRecord& record = m_history[m_currentMoveIndex];

    m_grid[record.start.y][record.start.x] = record.pieceMoved;
    m_grid[record.end.y][record.end.x] = record.pieceCaptured;

    m_isWhiteTurn = !m_isWhiteTurn;
    m_status = GameStatus::Playing;
}

void Board::redo() {
    if (!canRedo()) return;

    const MoveRecord& record = m_history[m_currentMoveIndex];
    m_currentMoveIndex++;

    m_grid[record.end.y][record.end.x] = record.pieceMoved;
    m_grid[record.start.y][record.start.x] = 0;

    m_isWhiteTurn = !m_isWhiteTurn;
    updateGameStatus();
}

bool Board::canUndo() const { return m_currentMoveIndex > 0; }
bool Board::canRedo() const { return m_currentMoveIndex < m_history.size(); }

sf::Vector2i Board::findKing(bool isWhite) {
    int target = isWhite ? 6 : -6;
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 8; ++j)
            if (m_grid[i][j] == target) return { j, i };
    return { -1, -1 };
}

bool Board::isInCheck(bool isWhite) {
    sf::Vector2i kingPos = findKing(isWhite);
    if (kingPos.x == -1) return true;

    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            int piece = m_grid[i][j];
            if (piece == 0) continue;
            if ((isWhite && piece < 0) || (!isWhite && piece > 0)) {
                if (isValidGeometry({ j, i }, kingPos)) return true;
            }
        }
    }
    return false;
}

void Board::updateGameStatus() {
    bool hasLegalMove = false;
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            int piece = m_grid[i][j];
            if (piece != 0 && (piece > 0) == m_isWhiteTurn) {
                if (!getValidMoves({ j, i }).empty()) {
                    hasLegalMove = true;
                    goto CheckEnd;
                }
            }
        }
    }

CheckEnd:
    if (hasLegalMove) {
        m_status = GameStatus::Playing;
    }
    else {
        if (isInCheck(m_isWhiteTurn)) {
            m_status = m_isWhiteTurn ? GameStatus::BlackWins : GameStatus::WhiteWins;
        }
        else {
            m_status = GameStatus::Stalemate;
        }
    }
}

std::string Board::generateNotation(sf::Vector2i start, sf::Vector2i end, int piece) {
    char cols[] = "abcdefgh";
    std::string s = "";
    int type = std::abs(piece);
    if (type == 2) s += "N";
    else if (type == 3) s += "B";
    else if (type == 4) s += "R";
    else if (type == 5) s += "Q";
    else if (type == 6) s += "K";

    s += cols[start.x];
    s += std::to_string(8 - start.y);
    s += (m_grid[end.y][end.x] != 0 ? "x" : "-");
    s += cols[end.x];
    s += std::to_string(8 - end.y);
    return s;
}