#include "History.h"

// 辅助比较两步棋是否相同
bool isSameMove(const MoveRecord& a, const MoveRecord& b) {
    return a.start == b.start && a.end == b.end && a.promotionPiece == b.promotionPiece;
}

void History::addMove(const MoveRecord& move) {
    const MoveRecord* nextMove = nullptr;
    if (activeVariation == -1) {
        if (playbackIndex < mainLine.size()) nextMove = &mainLine[playbackIndex];
    }
    else {
        auto& var = variations[activeVariation];
        int rel = playbackIndex - var.startMoveIndex;
        if (rel < var.moves.size()) nextMove = &var.moves[rel];
    }

    if (nextMove && isSameMove(*nextMove, move)) {
        playbackIndex++;
        return;
    }

    if (nextMove != nullptr) {
        Variation newVar;
        newVar.startMoveIndex = playbackIndex;

        if (activeVariation != -1) {
            const auto& oldVar = variations[activeVariation];
            newVar.startMoveIndex = oldVar.startMoveIndex;
            int copyCount = playbackIndex - oldVar.startMoveIndex;
            for (int i = 0; i < copyCount; ++i) newVar.moves.push_back(oldVar.moves[i]);
        }

        newVar.moves.push_back(move);
        variations.push_back(newVar);
        activeVariation = (int)variations.size() - 1;
        playbackIndex++;
        return;
    }

    if (activeVariation == -1) {
        mainLine.push_back(move);
    }
    else {
        variations[activeVariation].moves.push_back(move);
    }
    playbackIndex++;
}

const MoveRecord* History::getLastMove() const {
    if (playbackIndex == 0) return nullptr;

    if (activeVariation == -1) {
        if (playbackIndex <= mainLine.size()) return &mainLine[playbackIndex - 1];
    }
    else {
        const auto& var = variations[activeVariation];
        int relIdx = playbackIndex - var.startMoveIndex;
        if (relIdx > 0 && relIdx <= var.moves.size()) return &var.moves[relIdx - 1];
        if (relIdx == 0 && var.startMoveIndex > 0) return &mainLine[var.startMoveIndex - 1];
    }
    return nullptr;
}

void History::stepForward() {
    int limit = 0;
    if (activeVariation == -1) limit = (int)mainLine.size();
    else limit = variations[activeVariation].startMoveIndex + (int)variations[activeVariation].moves.size();

    if (playbackIndex < limit) playbackIndex++;
}

void History::stepBackward() {
    if (playbackIndex > 0) {
        playbackIndex--;
        if (activeVariation != -1 && playbackIndex <= variations[activeVariation].startMoveIndex) {
            activeVariation = -1;
        }
    }
}

void History::jumpToMain(int index) {
    activeVariation = -1;
    if (index < 0) index = 0;
    if (index > mainLine.size()) index = (int)mainLine.size();
    playbackIndex = index;
}

void History::createVariationFrom(int index) {
    if (activeVariation != -1) return;
    if (index >= mainLine.size()) return;

    Variation var;
    var.startMoveIndex = index;
    for (size_t i = index; i < mainLine.size(); ++i) {
        var.moves.push_back(mainLine[i]);
    }
    mainLine.erase(mainLine.begin() + index, mainLine.end());

    variations.push_back(var);
    if (playbackIndex > index) playbackIndex = index;
}

void History::deleteHistoryFrom(int index) {
    if (activeVariation == -1) {
        if (index < mainLine.size()) {
            mainLine.erase(mainLine.begin() + index, mainLine.end());
            if (playbackIndex > index) playbackIndex = index;
        }
    }
    else {
        auto& var = variations[activeVariation];
        int rel = index - var.startMoveIndex;
        if (rel >= 0 && rel < var.moves.size()) {
            var.moves.erase(var.moves.begin() + rel, var.moves.end());
            if (playbackIndex > index) playbackIndex = index;
        }
    }
}

void History::deleteVariation(int varIndex) {
    if (varIndex >= 0 && varIndex < variations.size()) {
        if (activeVariation == varIndex) {
            activeVariation = -1;
            playbackIndex = variations[varIndex].startMoveIndex;
        }
        else if (activeVariation > varIndex) {
            activeVariation--;
        }
        variations.erase(variations.begin() + varIndex);
    }
}

void History::promoteVariation(int varIndex) {
    if (varIndex < 0 || varIndex >= variations.size()) return;

    // [修复] 创建本地副本，防止 vector 扩容导致引用失效
    Variation promotedVar = variations[varIndex];
    int start = promotedVar.startMoveIndex;

    // 1. 将当前主线被覆盖的部分保存为新的支线
    if (start < mainLine.size()) {
        Variation oldMain;
        oldMain.startMoveIndex = start;
        for (size_t i = start; i < mainLine.size(); ++i) oldMain.moves.push_back(mainLine[i]);

        // push_back 可能会导致 variations 重新分配内存，之前的引用会失效
        variations.push_back(oldMain);

        mainLine.erase(mainLine.begin() + start, mainLine.end());
    }

    // 2. 将选中的支线提升为主线
    // 使用本地副本 promotedVar 进行遍历，安全
    for (const auto& m : promotedVar.moves) {
        mainLine.push_back(m);
    }

    // 3. 删除原来的支线
    variations.erase(variations.begin() + varIndex);

    activeVariation = -1; // 切回主线
}

void History::clear() {
    mainLine.clear();
    variations.clear();
    playbackIndex = 0;
    activeVariation = -1;
}