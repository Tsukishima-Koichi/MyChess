#include "Board.h"
#include "Rules.h"
#include <iostream>
#include <sstream>
#include <cmath>

Board::Board() { reset(); }

int Board::getPieceAt(int x, int y) const {
    if (x < 0 || x>7 || y < 0 || y>7) return 0;
    return grid[y][x];
}

std::optional<MoveRecord> Board::getLastMove() const {
    auto* m = history.getLastMove();
    if (m) return *m;
    return std::nullopt;
}

bool Board::hasKingMoved(bool white) const { return white ? wKingMoved : bKingMoved; }
bool Board::hasRookMoved(bool white, bool right) const {
    if (white) return right ? wRookRMoved : wRookLMoved;
    return right ? bRookRMoved : bRookLMoved;
}

// [–ﬁ∏¥ C3861]  µœ÷ findKing
sf::Vector2i Board::findKing(bool isWhite) const {
    int target = isWhite ? 6 : -6;
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c)
            if (grid[r][c] == target) return { c, r };
    return { -1, -1 };
}

void Board::reset() {
    int initial[8][8] = {
        {-4, -2, -3, -5, -6, -3, -2, -4},
        {-1, -1, -1, -1, -1, -1, -1, -1},
        {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0},
        {1,1,1,1,1,1,1,1},
        {4, 2, 3, 5, 6, 3, 2, 4}
    };
    for (int i = 0; i < 8; i++) for (int j = 0; j < 8; j++) grid[i][j] = initial[i][j];
    isWhiteTurn = true;
    status = GameStatus::Playing;

    wKingMoved = bKingMoved = wRookLMoved = wRookRMoved = bRookLMoved = bRookRMoved = false;
}

void Board::applyMoveInternal(const MoveRecord& m) {
    int p = (m.promotionPiece != 0) ? m.promotionPiece : m.pieceMoved;
    grid[m.end.y][m.end.x] = p;
    grid[m.start.y][m.start.x] = 0;

    if (m.isEnPassant) {
        grid[m.start.y][m.end.x] = 0;
    }

    if (m.isCastleShort) {
        int row = m.start.y;
        grid[row][5] = grid[row][7];
        grid[row][7] = 0;
    }
    if (m.isCastleLong) {
        int row = m.start.y;
        grid[row][3] = grid[row][0];
        grid[row][0] = 0;
    }

    int t = std::abs(m.pieceMoved);
    if (t == 6) {
        if (m.pieceMoved > 0) wKingMoved = true; else bKingMoved = true;
    }
    if (t == 4) {
        if (m.start.x == 0 && m.start.y == 7) wRookLMoved = true;
        if (m.start.x == 7 && m.start.y == 7) wRookRMoved = true;
        if (m.start.x == 0 && m.start.y == 0) bRookLMoved = true;
        if (m.start.x == 7 && m.start.y == 0) bRookRMoved = true;
    }

    isWhiteTurn = !isWhiteTurn;
}

void Board::rebuild() {
    reset();
    int limit = history.playbackIndex;

    std::vector<MoveRecord> movesToPlay;

    if (history.activeVariation == -1) {
        for (int i = 0; i < limit && i < history.mainLine.size(); ++i) movesToPlay.push_back(history.mainLine[i]);
    }
    else {
        const auto& var = history.variations[history.activeVariation];
        for (int i = 0; i < var.startMoveIndex && i < history.mainLine.size(); ++i) movesToPlay.push_back(history.mainLine[i]);
        int rel = limit - var.startMoveIndex;
        for (int i = 0; i < rel && i < var.moves.size(); ++i) movesToPlay.push_back(var.moves[i]);
    }

    for (const auto& m : movesToPlay) applyMoveInternal(m);

    bool inCheck = Rules::isSquareAttacked(*this, findKing(isWhiteTurn), !isWhiteTurn);

    bool hasLegal = false;
    for (int i = 0; i < 8; i++) for (int j = 0; j < 8; j++) {
        int p = grid[i][j];
        if (p != 0 && (p > 0) == isWhiteTurn) {
            if (!getValidMoves({ j,i }).empty()) { hasLegal = true; break; }
        }
    }

    if (!hasLegal) {
        if (inCheck) status = isWhiteTurn ? GameStatus::BlackWins : GameStatus::WhiteWins;
        else status = GameStatus::Stalemate;
    }
    else {
        status = GameStatus::Playing;
    }
}

std::vector<sf::Vector2i> Board::getValidMoves(sf::Vector2i start) {
    std::vector<sf::Vector2i> moves;
    if (status != GameStatus::Playing) return moves;

    int p = grid[start.y][start.x];
    if (p == 0 || (p > 0) != isWhiteTurn) return moves;

    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            sf::Vector2i end = { j,i };
            if (Rules::isPseudoLegal(*this, start, end)) {
                int backupGrid[8][8];
                for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) backupGrid[r][c] = grid[r][c];

                grid[end.y][end.x] = grid[start.y][start.x];
                grid[start.y][start.x] = 0;

                if (!Rules::isSquareAttacked(*this, findKing(isWhiteTurn), !isWhiteTurn)) {
                    moves.push_back(end);
                }

                for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) grid[r][c] = backupGrid[r][c];
            }
        }
    }
    return moves;
}

bool Board::tryMove(sf::Vector2i start, sf::Vector2i end) {
    auto valid = getValidMoves(start);
    bool found = false;
    for (auto m : valid) if (m == end) found = true;
    if (!found) return false;

    int p = grid[start.y][start.x];

    if (std::abs(p) == 1 && (end.y == 0 || end.y == 7)) {
        status = GameStatus::Promoting;
        promotionStart = start;
        promotionEnd = end;
        return false;
    }

    MoveRecord rec;
    rec.start = start; rec.end = end;
    rec.pieceMoved = p;
    rec.pieceCaptured = grid[end.y][end.x];

    if (std::abs(p) == 6 && std::abs(start.x - end.x) > 1) {
        if (end.x > start.x) rec.isCastleShort = true; else rec.isCastleLong = true;
    }
    if (std::abs(p) == 1 && start.x != end.x && grid[end.y][end.x] == 0) {
        rec.isEnPassant = true;
    }

    bool capture = (rec.pieceCaptured != 0) || rec.isEnPassant;
    rec.san = generateSAN(start, end, p, capture, rec.isCastleShort, rec.isCastleLong);

    history.addMove(rec);
    rebuild();
    return true;
}

void Board::finalizePromotion(int pieceCode) {
    if (status != GameStatus::Promoting) return;

    MoveRecord rec;
    rec.start = promotionStart; rec.end = promotionEnd;
    rec.pieceMoved = grid[promotionStart.y][promotionStart.x];
    rec.pieceCaptured = grid[promotionEnd.y][promotionEnd.x];
    rec.promotionPiece = pieceCode;

    bool capture = (rec.pieceCaptured != 0);
    rec.san = generateSAN(promotionStart, promotionEnd, rec.pieceMoved, capture, false, false);

    char pChar = ' ';
    int t = std::abs(pieceCode);
    if (t == 5) pChar = 'Q'; else if (t == 4) pChar = 'R'; else if (t == 3) pChar = 'B'; else if (t == 2) pChar = 'N';
    rec.san += "=";
    rec.san += pChar;

    history.addMove(rec);
    status = GameStatus::Playing;
    rebuild();
}

std::string Board::generateSAN(sf::Vector2i start, sf::Vector2i end, int piece, bool capture, bool isCastleS, bool isCastleL) {
    if (isCastleS) return "O-O";
    if (isCastleL) return "O-O-O";

    std::stringstream ss;
    int type = std::abs(piece);
    char files[] = "abcdefgh";

    if (type != 1) {
        if (type == 2) ss << 'N'; else if (type == 3) ss << 'B'; else if (type == 4) ss << 'R';
        else if (type == 5) ss << 'Q'; else if (type == 6) ss << 'K';

        std::vector<sf::Vector2i> others;
        for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) {
            if (c == start.x && r == start.y) continue;
            if (grid[r][c] == piece) {
                if (Rules::isPseudoLegal(*this, { c,r }, end)) {
                    others.push_back({ c,r });
                }
            }
        }

        if (!others.empty()) {
            bool fileMatch = false;
            bool rankMatch = false;
            for (auto o : others) {
                if (o.x == start.x) fileMatch = true;
                if (o.y == start.y) rankMatch = true;
            }
            if (!fileMatch) ss << files[start.x];
            else if (!rankMatch) ss << (8 - start.y);
            else ss << files[start.x] << (8 - start.y);
        }
    }
    else {
        if (capture) ss << files[start.x];
    }

    if (capture) ss << 'x';
    ss << files[end.x] << (8 - end.y);

    int backupGrid[8][8];
    for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) backupGrid[r][c] = grid[r][c];

    int finalP = piece;
    grid[end.y][end.x] = finalP;
    grid[start.y][start.x] = 0;
    if (capture && grid[start.y][end.x] != 0 && type == 1 && start.x != end.x)
        grid[start.y][end.x] = 0;

    bool check = Rules::isSquareAttacked(*this, findKing(!isWhiteTurn), isWhiteTurn);

    if (check) {
        ss << "+";
    }

    for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) grid[r][c] = backupGrid[r][c];

    return ss.str();
}