#include "../Header/History.h"

void History::addMove(const MoveRecord& move) {
    // 1. 当前在主线
    if (activeVariation == -1) {
        // 如果是在回放中间走棋
        if (playbackIndex < mainLine.size()) {
            // 如果走的棋和主线记录的一样，直接前进
            if (mainLine[playbackIndex] == move) {
                playbackIndex++;
                return;
            }
            // 产生新的变招 (Variation)
            Variation var;
            var.startMoveIndex = playbackIndex;
            var.moves.push_back(move);
            variations.push_back(var);
            activeVariation = (int)variations.size() - 1;
            playbackIndex++;
        }
        else {
            // 在末尾追加
            mainLine.push_back(move);
            playbackIndex++;
        }
    }
    // 2. 当前已经在分支上
    else {
        Variation& var = variations[activeVariation];
        int currentVarLen = (int)var.moves.size();
        int relIndex = playbackIndex - var.startMoveIndex;

        if (relIndex < currentVarLen) {
            if (var.moves[relIndex] == move) {
                playbackIndex++;
                return;
            }
            // 分支中的分支：简化处理，截断当前分支后续，改为新走法
            var.moves.resize(relIndex);
            var.moves.push_back(move);
            playbackIndex++;
        }
        else {
            var.moves.push_back(move);
            playbackIndex++;
        }
    }
}

const MoveRecord* History::getLastMove() const {
    if (playbackIndex == 0) return nullptr;

    if (activeVariation == -1) {
        return &mainLine[playbackIndex - 1];
    }
    else {
        // 注意：variations 是 const 的，所以需要确保逻辑不修改它
        const Variation& var = variations[activeVariation];
        if (playbackIndex > var.startMoveIndex) {
            int rel = playbackIndex - var.startMoveIndex - 1;
            if (rel >= 0 && rel < var.moves.size()) return &var.moves[rel];
        }
        return &mainLine[playbackIndex - 1];
    }
}

void History::stepForward() {
    if (activeVariation == -1) {
        if (playbackIndex < mainLine.size()) playbackIndex++;
    }
    else {
        int limit = variations[activeVariation].startMoveIndex + (int)variations[activeVariation].moves.size();
        if (playbackIndex < limit) playbackIndex++;
    }
}

void History::stepBackward() {
    if (playbackIndex > 0) playbackIndex--;
}

void History::clear() {
    mainLine.clear();
    variations.clear();
    activeVariation = -1;
    playbackIndex = 0;
}