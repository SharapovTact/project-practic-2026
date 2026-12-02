#include "shark.hpp"
#include "../../config.hpp"
#include "../../level/level.hpp"
#include "../../player/player.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

namespace {
    constexpr const char* SHARK_TEXTURE_PATH = "../../assets/shark/shark.png";
    constexpr int FRAME_WIDTH = 128;
    constexpr int FRAME_HEIGHT = 64;
    constexpr float DETECTION_RADIUS = 700.f;
    constexpr float FLEE_DURATION = 5.f;
    constexpr float ANIMATION_FPS = 4.f;
    constexpr sf::Vector2f HITBOX_SIZE = {108.f, 42.f};

    const sf::Texture& SharkTexture()
    {
        static sf::Texture texture;
        static bool loaded = false;
        if (!loaded) {
            loaded = true;
            if (!texture.loadFromFile(SHARK_TEXTURE_PATH)) {
                std::cerr << ConsoleUtf8(std::string("Ошибка: не удалось загрузить текстуру '") + SHARK_TEXTURE_PATH + "'\n");
            }
        }
        return texture;
    }

    float Length(sf::Vector2f value)
    {
        return std::sqrt(value.x * value.x + value.y * value.y);
    }

    sf::Vector2f Normalize(sf::Vector2f value)
    {
        const float length = Length(value);
        if (length <= 0.0001f) {
            return {1.f, 0.f};
        }
        return value / length;
    }
}

Shark::Shark(Player& player, sf::Vector2f position, float patrolDistance)
    : m_player(player),
      m_sprite(SharkTexture()),
      m_spawnPosition(position),
      m_patrolDistance(patrolDistance)
{
    m_sprite.setOrigin({FRAME_WIDTH / 2.f, FRAME_HEIGHT / 2.f});
    setPosition(position);
    UpdateSprite();
}

sf::FloatRect Shark::GetHitbox() const
{
    const sf::FloatRect local({-HITBOX_SIZE.x / 2.f, -HITBOX_SIZE.y / 2.f}, HITBOX_SIZE);
    return getTransform().transformRect(local);
}

bool Shark::CanOccupy(sf::Vector2f position, const Level& level) const
{
    const sf::FloatRect bounds(
        {position.x - HITBOX_SIZE.x / 2.f, position.y - HITBOX_SIZE.y / 2.f},
        HITBOX_SIZE
    );
    const int startX = static_cast<int>(std::floor(bounds.position.x / level.GetTileSize()));
    const int endX = static_cast<int>(std::floor((bounds.position.x + bounds.size.x) / level.GetTileSize()));
    const int startY = static_cast<int>(std::floor(bounds.position.y / level.GetTileSize()));
    const int endY = static_cast<int>(std::floor((bounds.position.y + bounds.size.y) / level.GetTileSize()));

    for (int y = startY; y <= endY; y++) {
        for (int x = startX; x <= endX; x++) {
            if (level.GetTile(x, y) != TileType::Water) {
                return false;
            }
        }
    }
    return true;
}

void Shark::MoveWithCollisions(sf::Vector2f movement, const Level& level)
{
    sf::Vector2f position = getPosition();
    const sf::Vector2f horizontal = {position.x + movement.x, position.y};
    if (CanOccupy(horizontal, level)) {
        position.x = horizontal.x;
    }

    const sf::Vector2f vertical = {position.x, position.y + movement.y};
    if (CanOccupy(vertical, level)) {
        position.y = vertical.y;
    }
    setPosition(position);
}

sf::Vector2f Shark::FindFleeDirection(const Level& level) const
{
    const sf::Vector2f away = Normalize(getPosition() - m_player.getPosition());
    const sf::Vector2f perpendicular = {-away.y, away.x};
    const float probeDistance = 45.f;

    if (CanOccupy(getPosition() + away * probeDistance, level)) {
        return away;
    }
    if (CanOccupy(getPosition() + perpendicular * probeDistance, level)) {
        return perpendicular;
    }
    if (CanOccupy(getPosition() - perpendicular * probeDistance, level)) {
        return -perpendicular;
    }
    return -away;
}

void Shark::OnHarpoonHit()
{
    m_health--;
    if (m_health <= 0) {
        m_player.SetSharkChasing(false);
        Kill();
        return;
    }
    m_wounded = true;
    m_state = State::Flee;
    m_fleeTimer = FLEE_DURATION;
    UpdateSprite();
}

void Shark::UpdateSprite()
{
    const int frame = static_cast<int>(m_time * ANIMATION_FPS) % 2;
    const int row = m_wounded ? 1 : 0;
    m_sprite.setTextureRect(sf::IntRect({frame * FRAME_WIDTH, row * FRAME_HEIGHT}, {FRAME_WIDTH, FRAME_HEIGHT}));
    m_sprite.setScale({m_facingDirection, 1.f});
}

void Shark::Update(float deltaTime, const Level& level)
{
    m_time += deltaTime;
    const sf::Vector2f toPlayer = m_player.getPosition() - getPosition();
    const float distance = Length(toPlayer);
    sf::Vector2f direction;
    float speed = SHARK_PATROL_SPEED;

    if (m_state == State::Flee) {
        m_player.SetSharkChasing(false);
        m_fleeTimer -= deltaTime;
        direction = FindFleeDirection(level);
        speed = SHARK_FLEE_SPEED;
        if (m_fleeTimer <= 0.f) {
            m_state = State::Patrol;
        }
    } else if (!m_player.IsDead() && distance <= DETECTION_RADIUS) {
        m_state = State::Chase;
        m_player.SetSharkChasing(true);
        direction = Normalize(toPlayer);
        speed = SHARK_CHASE_SPEED;
    } else {
        m_state = State::Patrol;
        m_player.SetSharkChasing(false);
        if (getPosition().x <= m_spawnPosition.x - m_patrolDistance) {
            m_patrolDirection = 1.f;
        } else if (getPosition().x >= m_spawnPosition.x + m_patrolDistance) {
            m_patrolDirection = -1.f;
        }
        direction = {m_patrolDirection, 0.f};
    }

    if (direction.x != 0.f) {
        m_facingDirection = direction.x > 0.f ? 1.f : -1.f;
    }
    MoveWithCollisions(direction * speed * deltaTime, level);
    UpdateSprite();

    if (!m_player.IsDead() && GetHitbox().findIntersection(m_player.GetHitbox()).has_value()) {
        m_player.Die(DeathCause::Shark);
    }
}

void Shark::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    states.transform *= getTransform();
    target.draw(m_sprite, states);
}
