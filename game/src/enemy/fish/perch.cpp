#include "perch.hpp"
#include "../../level/level.hpp"
#include "../../player/player.hpp"
#include "../../config.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>

namespace {
    constexpr const char* PERCH_TEXTURE_PATH = "../../assets/fish/perch.png";
    constexpr int FRAME_WIDTH    = 96;
    constexpr int FRAME_HEIGHT   = 96;
    constexpr float PERCH_FLEE_RADIUS = 320.f;
    constexpr float PERCH_FLEE_DIRECTION_DEAD_ZONE = 12.f;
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

Perch::Perch(Player& player, sf::Vector2f position, float patrolDistance, float speed)
    : m_sprite(PerchTexture()),
      m_player(player),
      m_leftX(position.x - patrolDistance),
      m_rightX(position.x + patrolDistance),
      m_baseY(position.y),
      m_speed(speed)
{
    m_sprite.setTextureRect(sf::IntRect({0, 0}, {FRAME_WIDTH, FRAME_HEIGHT}));
    m_sprite.setOrigin({FRAME_WIDTH / 2.f, FRAME_HEIGHT / 2.f});
    setPosition(position);
}

void Perch::OnHarpoonHit()
{
    if (m_entityState != EntityState::Active) {
        return;
    }
    m_entityState = EntityState::BalloonInflating;
    m_stateTimer = 0.f;
    m_floatOriginX = getPosition().x;
}

float Perch::GetCatchWeight() const
{
    return PERCH_CATCH_WEIGHT;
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

    if (m_entityState == EntityState::BalloonInflating) {
        m_stateTimer += deltaTime;
        const float progress = std::min(1.f, m_stateTimer / ENEMY_BALLOON_INFLATE_DURATION);
        const int frame = std::min(3, static_cast<int>(progress * 4.f));
        m_sprite.setTextureRect(sf::IntRect({frame * FRAME_WIDTH, FRAME_HEIGHT}, {FRAME_WIDTH, FRAME_HEIGHT}));
        if (m_stateTimer >= ENEMY_BALLOON_INFLATE_DURATION) {
            m_entityState = EntityState::Floating;
            m_stateTimer = 0.f;
        }
        return;
    }

    if (m_entityState == EntityState::Floating) {
        m_stateTimer += deltaTime;
        sf::Vector2f position = getPosition();
        position.x = m_floatOriginX + std::sin(m_stateTimer * ENEMY_FLOAT_SWAY_SPEED) * ENEMY_FLOAT_SWAY_DISTANCE;
        position.y -= PERCH_FLOAT_SPEED * deltaTime;
        setPosition(position);
        const int frame = static_cast<int>(m_time * TAIL_FPS) % 2;
        m_sprite.setTextureRect(sf::IntRect({frame * FRAME_WIDTH, FRAME_HEIGHT * 2}, {FRAME_WIDTH, FRAME_HEIGHT}));
        const int tileX = static_cast<int>(position.x / level.GetTileSize());
        const int tileY = static_cast<int>(position.y / level.GetTileSize());
        if (level.GetTile(tileX, tileY) == TileType::Surface) {
            m_entityState = EntityState::Collected;
        }
        return;
    }

    sf::Vector2f position = getPosition();
    const sf::Vector2f playerPosition = m_player.getPosition();
    const float distanceX = playerPosition.x - position.x;
    const float distanceY = playerPosition.y - position.y;
    const bool fleeing = distanceX * distanceX + distanceY * distanceY
        < PERCH_FLEE_RADIUS * PERCH_FLEE_RADIUS;
    const float direction = fleeing
        ? (std::abs(distanceX) < PERCH_FLEE_DIRECTION_DEAD_ZONE
            ? m_direction
            : (distanceX < 0.f ? 1.f : -1.f))
        : m_direction;
    if (fleeing) {
        m_direction = direction;
    }
    position.x += direction * m_speed * deltaTime;

    const bool reachedPatrolEdge = position.x < m_leftX || position.x > m_rightX;
    if ((!fleeing && reachedPatrolEdge) || IsGroundAhead(position, level)) {
        if (fleeing) {
            position.x = getPosition().x - direction * m_speed * deltaTime;
        } else {
            m_direction = -m_direction;
            position.x = getPosition().x;
        }
    }

    position.y = m_baseY + std::sin(m_time * BOB_SPEED) * BOB_HEIGHT;
    setPosition(position);

    const int frame = static_cast<int>(m_time * TAIL_FPS) % 2;
    m_sprite.setTextureRect(sf::IntRect({frame * FRAME_WIDTH, 0}, {FRAME_WIDTH, FRAME_HEIGHT}));
    m_sprite.setScale({direction, 1.f});
}

void Perch::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    states.transform *= getTransform();
    target.draw(m_sprite, states);
}
