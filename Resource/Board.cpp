#include "../Header/Board.h"
#include <iostream>
#include <sstream>
#include <cmath>
#include <algorithm>

Board::Board() { reset(); }

int Board::getPieceAt(int x, int y) const {
    if (x < 0 || x > 7 || y < 0 || y > 7) return 0;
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

Coord Board::findKing(bool isWhite) const {
    int target = isWhite ? 6 : -6;
    for (int r = 0; r < 8; ++r) for (int c = 0; c < 8; ++c) if (grid[r][c] == target) return { c, r };
    return { -1, -1 };
}

void Board::reset() {
    loadFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    history.clear();
}

void Board::loadFen(const std::string& fen) {
    initialBaseFen = fen;
    history.clear();
    rebuild();
}

void Board::setPieceAt(int x, int y, int piece) {
    if (x >= 0 && x < 8 && y >= 0 && y < 8) grid[y][x] = piece;
}

std::string Board::getValidMovesStr(int x, int y) {
    std::vector<Coord> moves = getValidMoves({ x, y });
    std::stringstream ss;
    for (size_t i = 0; i < moves.size(); ++i) {
        ss << moves[i].x << "," << moves[i].y;
        if (i < moves.size() - 1) ss << ";";
    }
    return ss.str();
}

void Board::applyFenInternal(const std::string& fen) {
    for (auto& r : grid) for (int& c : r) c = 0;
    std::stringstream ss(fen);
    std::string segment;
    std::vector<std::string> parts;
    while (std::getline(ss, segment, ' ')) parts.push_back(segment);

    if (parts.empty()) return;
    int r = 0, c = 0;
    for (char ch : parts[0]) {
        if (ch == '/') { r++; c = 0; }
        else if (isdigit(ch)) { c += (ch - '0'); }
        else {
            int p = 0;
            char lower = tolower(ch);
            if (lower == 'p') p = 1; else if (lower == 'n') p = 2; else if (lower == 'b') p = 3;
            else if (lower == 'r') p = 4; else if (lower == 'q') p = 5; else if (lower == 'k') p = 6;
            if (r < 8 && c < 8) grid[r][c] = isupper(ch) ? p : -p;
            c++;
        }
    }
    if (parts.size() > 1) isWhiteTurn = (parts[1] == "w"); else isWhiteTurn = true;
    wKingMoved = bKingMoved = wRookLMoved = wRookRMoved = bRookLMoved = bRookRMoved = false;
    status = GameStatus::Playing;
}

void Board::rebuild() {
    applyFenInternal(initialBaseFen);
    int limit = history.playbackIndex;
    std::vector<MoveRecord> movesToPlay;

    if (history.activeVariation == -1) {
        for (int i = 0; i < limit && i < (int)history.mainLine.size(); ++i) movesToPlay.push_back(history.mainLine[i]);
    }
    else {
        const auto& var = history.variations[history.activeVariation];
        for (int i = 0; i < var.startMoveIndex && i < (int)history.mainLine.size(); ++i) movesToPlay.push_back(history.mainLine[i]);
        int rel = limit - var.startMoveIndex;
        for (int i = 0; i < rel && i < (int)var.moves.size(); ++i) movesToPlay.push_back(var.moves[i]);
    }

    for (const auto& m : movesToPlay) applyMoveInternal(m);

    isInCheck = Rules::isSquareAttacked(*this, findKing(isWhiteTurn), !isWhiteTurn);
    bool hasLegal = false;
    for (int i = 0; i < 8; i++) for (int j = 0; j < 8; j++) {
        int p = grid[i][j];
        if (p != 0 && (p > 0) == isWhiteTurn) {
            if (!getValidMoves({ j,i }).empty()) { hasLegal = true; break; }
        }
    }

    if (!hasLegal) {
        if (isInCheck) status = isWhiteTurn ? GameStatus::BlackWins : GameStatus::WhiteWins;
        else status = GameStatus::Stalemate;
    }
    else {
        status = GameStatus::Playing;
    }
}

void Board::applyMoveInternal(const MoveRecord& m) {
    int p = (m.promotionPiece != 0) ? m.promotionPiece : m.pieceMoved;
    grid[m.end.y][m.end.x] = p;
    grid[m.start.y][m.start.x] = 0;
    if (m.isEnPassant) grid[m.start.y][m.end.x] = 0;
    if (m.isCastleShort) { int row = m.start.y; grid[row][5] = grid[row][7]; grid[row][7] = 0; }
    if (m.isCastleLong) { int row = m.start.y; grid[row][3] = grid[row][0]; grid[row][0] = 0; }

    int t = std::abs(m.pieceMoved);
    if (t == 6) { if (m.pieceMoved > 0) wKingMoved = true; else bKingMoved = true; }
    if (t == 4) {
        if (m.start.x == 0 && m.start.y == 7) wRookLMoved = true;
        if (m.start.x == 7 && m.start.y == 7) wRookRMoved = true;
        if (m.start.x == 0 && m.start.y == 0) bRookLMoved = true;
        if (m.start.x == 7 && m.start.y == 0) bRookRMoved = true;
    }
    isWhiteTurn = !isWhiteTurn;
}

std::vector<Coord> Board::getValidMoves(Coord start) {
    std::vector<Coord> moves;
    if (status != GameStatus::Playing) return moves;
    int p = grid[start.y][start.x];
    if (p == 0 || (p > 0) != isWhiteTurn) return moves;

    for (int i = 0; i < 8; i++) for (int j = 0; j < 8; j++) {
        Coord end = { j,i };
        if (Rules::isPseudoLegal(*this, start, end)) {
            int backupGrid[8][8];
            for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) backupGrid[r][c] = grid[r][c];
            grid[end.y][end.x] = grid[start.y][start.x];
            grid[start.y][start.x] = 0;
            if (!Rules::isSquareAttacked(*this, findKing(isWhiteTurn), !isWhiteTurn)) moves.push_back(end);
            for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) grid[r][c] = backupGrid[r][c];
        }
    }
    return moves;
}

std::string Board::generateSan(Coord start, Coord end, int piece, bool isCapture, bool isPromo, int promoPiece) {
    int absPiece = std::abs(piece);
    std::string san = "";

    if (absPiece == 6 && std::abs(start.x - end.x) > 1) {
        return (end.x > start.x) ? "O-O" : "O-O-O";
    }

    if (absPiece == 1) {
        if (isCapture) { san += (char)('a' + start.x); san += "x"; }
    }
    else {
        san += toupper(pieceToChar(piece));
        bool conflictFile = false;
        bool conflictRank = false;
        bool hasConflict = false;

        for (int r = 0; r < 8; r++) {
            for (int c = 0; c < 8; c++) {
                if (c == start.x && r == start.y) continue;
                if (grid[r][c] == piece) {
                    auto moves = getValidMoves({ c, r });
                    bool canReach = false;
                    for (auto m : moves) if (m.x == end.x && m.y == end.y) canReach = true;

                    if (canReach) {
                        hasConflict = true;
                        if (c == start.x) conflictRank = true;
                        else conflictFile = true;
                    }
                }
            }
        }

        if (hasConflict) {
            if (conflictFile || !conflictRank) san += (char)('a' + start.x);
            if (conflictRank) san += std::to_string(8 - start.y);
        }

        if (isCapture) san += "x";
    }

    san += (char)('a' + end.x);
    san += std::to_string(8 - end.y);

    if (isPromo) {
        san += "=";
        san += toupper(pieceToChar(promoPiece));
    }

    return san;
}

bool Board::tryMove(Coord start, Coord end, std::string& outSan) {
    auto valid = getValidMoves(start);
    bool found = false;
    for (auto m : valid) if (m == end) found = true;
    if (!found) return false;

    int p = grid[start.y][start.x];
    bool isCapture = (grid[end.y][end.x] != 0);
    if (std::abs(p) == 1 && start.x != end.x && grid[end.y][end.x] == 0) isCapture = true;

    bool isPromo = (std::abs(p) == 1 && (end.y == 0 || end.y == 7));
    if (!isPromo) {
        outSan = generateSan(start, end, p, isCapture, false, 0);
    }
    else {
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
    if (std::abs(p) == 1 && start.x != end.x && grid[end.y][end.x] == 0) rec.isEnPassant = true;

    rec.san = outSan; // 初始 san
    history.addMove(rec);
    rebuild();

    if (status == GameStatus::WhiteWins || status == GameStatus::BlackWins) outSan += "#";
    else if (isInCheck) outSan += "+";

    // [关键修复] 使用 const_cast
    MoveRecord* last = const_cast<MoveRecord*>(history.getLastMove());
    if (last) last->san = outSan;

    return true;
}

void Board::finalizePromotion(int pieceCode, std::string& outSan) {
    if (status != GameStatus::Promoting) return;

    int p = grid[promotionStart.y][promotionStart.x];
    bool isCapture = (grid[promotionEnd.y][promotionEnd.x] != 0);
    outSan = generateSan(promotionStart, promotionEnd, p, isCapture, true, pieceCode);

    MoveRecord rec;
    rec.start = promotionStart; rec.end = promotionEnd;
    rec.pieceMoved = grid[promotionStart.y][promotionStart.x];
    rec.pieceCaptured = grid[promotionEnd.y][promotionEnd.x];
    rec.promotionPiece = pieceCode;
    rec.san = outSan;

    history.addMove(rec);
    status = GameStatus::Playing;
    rebuild();

    if (status == GameStatus::WhiteWins || status == GameStatus::BlackWins) outSan += "#";
    else if (isInCheck) outSan += "+";

    // [关键修复] 使用 const_cast
    MoveRecord* last = const_cast<MoveRecord*>(history.getLastMove());
    if (last) last->san = outSan;
}

std::string Board::getFen() const {
    std::stringstream ss;
    for (int y = 0; y < 8; ++y) {
        int empty = 0;
        for (int x = 0; x < 8; ++x) {
            int p = grid[y][x];
            if (p == 0) empty++;
            else {
                if (empty > 0) { ss << empty; empty = 0; }
                ss << pieceToChar(p);
            }
        }
        if (empty > 0) ss << empty;
        if (y < 7) ss << "/";
    }
    ss << (isWhiteTurn ? " w " : " b ");
    ss << "KQkq - 0 1";
    return ss.str();
}

char Board::pieceToChar(int p) const {
    char map[] = " pnbrqk";
    char c = map[std::abs(p)];
    return (p > 0) ? toupper(c) : c;
}