#pragma once
#include "Common.h"
#include "History.h"
#include "Rules.h" 
#include <optional>
#include <vector>
#include <string>

enum class GameStatus { Playing, Promoting, WhiteWins, BlackWins, Stalemate };

class Board {
public:
    Board();

    int grid[8][8];
    bool isWhiteTurn;
    GameStatus status;
    History history;
    bool isInCheck = false;
    std::string initialBaseFen;

    // Castling flags
    bool wKingMoved = false; bool bKingMoved = false;
    bool wRookLMoved = false; bool wRookRMoved = false;
    bool bRookLMoved = false; bool bRookRMoved = false;

    Coord promotionStart;
    Coord promotionEnd;

    int getPieceAt(int x, int y) const;
    std::optional<MoveRecord> getLastMove() const;
    bool hasKingMoved(bool white) const;
    bool hasRookMoved(bool white, bool right) const;
    Coord findKing(bool isWhite) const;

    void reset();
    void rebuild();
    void loadFen(const std::string& fen);
    std::string getFen() const;
    void setPieceAt(int x, int y, int piece);

    std::string getValidMovesStr(int x, int y);
    std::vector<Coord> getValidMoves(Coord start);

    // 尝试移动，如果成功返回 true，并填充 SAN 字符串供前端显示
    bool tryMove(Coord start, Coord end, std::string& outSan);

    void finalizePromotion(int pieceCode, std::string& outSan);

    void stepForward();
    void stepBackward();

    // [新增] 生成标准代数记谱法 (SAN)
    std::string generateSan(Coord start, Coord end, int piece, bool isCapture, bool isPromo, int promoPiece);

private:
    void applyMoveInternal(const MoveRecord& move);
    void applyFenInternal(const std::string& fen);
    char pieceToChar(int p) const;
};