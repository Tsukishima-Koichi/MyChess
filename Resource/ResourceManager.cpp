#include "ResourceManager.h"
#include "Config.h"
#include <iostream>
#include <cmath>

// [修复] m_boardTexture 和 SoundBuffer 必须在初始化列表中加载
ResourceManager::ResourceManager()
    : m_boardTexture(PATH_BOARD)
{
    // 1. Board Texture
    // SFML 3.0 Texture 构造时如果文件不存在会抛异常或创建空，不再返回 bool
    // 我们这里假设文件存在。

    // 2. Load Pieces
    int pieceTypes[] = { 1, 2, 3, 4, 5, 6, -1, -2, -3, -4, -5, -6 };
    for (int type : pieceTypes) {
        std::string path = getPieceFileName(type);
        // [修复] 直接调用构造函数加载
        try {
            sf::Texture t(path);
            t.setSmooth(true);
            m_pieceTextures[type] = t;
        }
        catch (...) {
            std::cerr << "Failed to load texture: " << path << std::endl;
        }
    }

    // 3. Load Sounds
    // [修复] 使用 emplace 或构造函数
    try {
        m_bufMove.emplace(PATH_SOUND_MOVE);
        m_sndMove.emplace(*m_bufMove);
    }
    catch (...) { std::cerr << "Warning: Failed to load move sound." << std::endl; }

    try {
        m_bufCapture.emplace(PATH_SOUND_CAPTURE);
        m_sndCapture.emplace(*m_bufCapture);
    }
    catch (...) { std::cerr << "Warning: Failed to load capture sound." << std::endl; }
}

const sf::Texture& ResourceManager::getTexture(int pieceCode) {
    return m_pieceTextures[pieceCode];
}

const sf::Texture& ResourceManager::getBoardTexture() {
    return m_boardTexture;
}

void ResourceManager::playSound(bool isCapture) {
    if (isCapture) {
        if (m_sndCapture.has_value()) m_sndCapture->play();
    }
    else {
        if (m_sndMove.has_value()) m_sndMove->play();
    }
}

std::string ResourceManager::getPieceFileName(int pieceCode) {
    if (pieceCode == 0) return "";
    std::string color = (pieceCode > 0) ? "w" : "b";
    int type = std::abs(pieceCode);
    std::string name;
    switch (type) {
    case 1: name = "P"; break; case 2: name = "N"; break;
    case 3: name = "B"; break; case 4: name = "R"; break;
    case 5: name = "Q"; break; case 6: name = "K"; break;
    }
    return PATH_PIECE_ROOT + color + name + ".png";
}