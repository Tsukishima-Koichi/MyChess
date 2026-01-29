#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <map>
#include <string>
#include <optional>

class ResourceManager {
public:
    ResourceManager();

    // [修改] 返回 const 引用
    const sf::Texture& getTexture(int pieceCode);
    const sf::Texture& getBoardTexture();

    void playSound(bool isCapture);

private:
    sf::Texture m_boardTexture;
    std::map<int, sf::Texture> m_pieceTextures;

    // [修改] SFML 3.0 中 SoundBuffer 也没有 loadFromFile，所以也建议用 optional 延迟构造
    std::optional<sf::SoundBuffer> m_bufMove;
    std::optional<sf::SoundBuffer> m_bufCapture;

    std::optional<sf::Sound> m_sndMove;
    std::optional<sf::Sound> m_sndCapture;

    std::string getPieceFileName(int pieceCode);
};