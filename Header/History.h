#pragma once
#include <vector>
#include <string>
#include <SFML/System/Vector2.hpp>
#include <optional>

struct MoveRecord {
    sf::Vector2i start;
    sf::Vector2i end;
    int pieceMoved;
    int pieceCaptured; // 0 if none
    std::string san;   // Standard Algebraic Notation (e.g. "Nf3")

    // Flags
    bool isCastleShort = false;
    bool isCastleLong = false;
    bool isEnPassant = false;
    int promotionPiece = 0; // if != 0, promoted to this

    bool isCheck = false;
    bool isMate = false;
};

struct Variation {
    int startMoveIndex; // At which move number (0-based) this variation starts
    std::vector<MoveRecord> moves;
};

class History {
public:
    std::vector<MoveRecord> mainLine;
    std::vector<Variation> variations;
    int playbackIndex = 0; // 0 = start, 1 = after move 1
    int activeVariation = -1; // -1 = main line

    void addMove(const MoveRecord& move);
    const MoveRecord* getLastMove() const; // Helper to get move before current state

    // Branching Logic
    void createVariationFrom(int index); // "Force variation"
    void deleteHistoryFrom(int index);   // "Delete from here"
    void deleteVariation(int varIndex);
    void promoteVariation(int varIndex); // "Make the mainline"

    // Navigation
    void stepForward();
    void stepBackward();
    void jumpToMain(int index);

    void clear();
};