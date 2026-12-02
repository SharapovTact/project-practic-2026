#include "perch.hpp"
#include "../../level/level.hpp"
#include "../../config.hpp"
#include <cmath>
#include <iostream>

namespace {
    constexpr const char* PERCH_TEXTURE_PATH = "../../assets/fish/perch.png";
    constexpr int FRAME_WIDTH    = 64;
    constexpr int FRAME_HEIGHT   = 36;
    constexpr float PERCH_SPEED  = 60.f;
    constexpr float TAIL_FPS     = 4.f;
    constexpr float BOB_HEIGHT   = 3.f;
    constexpr float BOB_SPEED    = 2.f;
    constexpr sf::Vector2f PERCH_HITBOX = {54.f, 26.f};

    const sf::Texture& PerchTexture()
    {
        static sf::Texture texture;
        static bool loaded = false;
        if (!loaded) {
            loaded = true;
            if (!texture.loadFromFile(PERCH_TEXTURE_PATH)) {
                std::cerr << ConsoleUtf8(std::string("Ошибка: не удалось загрузить текстуру '") + PERCH_TEXTURE_PATH + "'\n");
            }
        }
        return texture;
    }
}

Perch::Perch(sf::Vector2f position, float patrolDistance)
    : m_sprite(PerchTexture()),
      m_leftX(position.x - patrolDistance),
      m_rightX(position.x + patrolDistance),
      m_baseY(position.y)
{
    m_sprite.setTextureRect(sf::IntRect({0, 0}, {FRAME_WIDTH, FRAME_HEIGHT}));
    m_sprite.setOrigin({FRAME_WIDTH / 2.f, FRAME_HEIGHT / 2.f});
    setPosition(position);
}

sf::FloatRect Perch::GetHitbox() const
{
    const sf::FloatRect local({-PERCH_HITBOX.x / 2.f, -PERCH_HITBOX.y / 2.f}, PERCH_HITBOX);
    return getTransform().transformRect(local);
}

bool Perch::IsGroundAhead(sf::Vector2f position, const Level& level) const
{
    const float noseX = position.x + m_direction * FRAME_WIDTH / 2.f;
    const int tileX = static_cast<int>(noseX / level.GetTileSize());
    const int tileY = static_cast<int>(position.y / level.GetTileSize());
    return level.GetTile(tileX, tileY) == TileType::Ground;
}

void Perch::Update(float deltaTime, const Level& level)
{
    m_time += deltaTime;

    sf::Vector2f position = getPosition();
    position.x += m_direction * PERCH_SPEED * deltaTime;

    if (position.x < m_leftX || position.x > m_rightX || IsGroundAhead(position, level)) {
        m_direction = -m_direction;
        position.x = getPosition().x;
    }

    position.y = m_baseY + std::sin(m_time * BOB_SPEED) * BOB_HEIGHT;
    setPosition(position);

    const int frame = static_cast<int>(m_time * TAIL_FPS) % 2;
    m_sprite.setTextureRect(sf::IntRect({frame * FRAME_WIDTH, 0}, {FRAME_WIDTH, FRAME_HEIGHT}));
    m_sprite.setScale({m_direction, 1.f});
}

void Perch::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    states.transform *= getTransform();
    target.draw(m_sprite, states);
}
