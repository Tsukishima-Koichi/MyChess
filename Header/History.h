#pragma once
#include <vector>
#include "Common.h"

struct Variation {
    std::vector<MoveRecord> moves;
    int startMoveIndex;
};

class History {
public:
    std::vector<MoveRecord> mainLine;
    std::vector<Variation> variations;
    int activeVariation = -1;
    int playbackIndex = 0;

    void addMove(const MoveRecord& move);
    const MoveRecord* getLastMove() const;
    void stepForward();
    void stepBackward();
    void clear();
};