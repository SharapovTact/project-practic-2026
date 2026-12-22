#include "vodyanoy.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>

#include "../../config.hpp"
#include "../../level/level.hpp"
#include "../../player/player.hpp"

namespace
{
constexpr const char *VODYANOY_TEXTURE_PATH = "../../assets/vodyanoy/vodyanoy.png";
constexpr int FRAME_WIDTH = 128;
constexpr int FRAME_HEIGHT = 128;
constexpr float DETECTION_RADIUS = 700.f;
constexpr float FLEE_DURATION = 5.f;
constexpr float ANIMATION_FPS = 4.f;
constexpr sf::Vector2f HORIZONTAL_HITBOX_SIZE = {88.f, 70.f};
constexpr sf::Vector2f VERTICAL_HITBOX_SIZE = {70.f, 104.f};

const sf::Texture &VodyanoyTexture()
{
    static sf::Texture texture;
    static bool loaded = false;
    if (!loaded)
    {
        loaded = true;
        if (!texture.loadFromFile(VODYANOY_TEXTURE_PATH))
        {
            std::cerr << ConsoleUtf8(std::string("Ошибка: не удалось загрузить текстуру '") +
                                     VODYANOY_TEXTURE_PATH + "'\n");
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
    if (length <= 0.0001f)
    {
        return {1.f, 0.f};
    }
    return value / length;
}
}

Vodyanoy::Vodyanoy(Player &player, sf::Vector2f position, float patrolDistance)
    : m_player(player), m_sprite(VodyanoyTexture()), m_spawnPosition(position),
      m_patrolDistance(patrolDistance)
{
    m_sprite.setOrigin({FRAME_WIDTH / 2.f, FRAME_HEIGHT / 2.f});
    setPosition(position);
    UpdateSprite({1.f, 0.f});
}

sf::Vector2f Vodyanoy::GetHitboxSize() const
{
    return m_vertical ? VERTICAL_HITBOX_SIZE : HORIZONTAL_HITBOX_SIZE;
}

sf::FloatRect Vodyanoy::GetHitbox() const
{
    const sf::Vector2f size = GetHitboxSize();
    const sf::FloatRect local({-size.x / 2.f, -size.y / 2.f}, size);
    return getTransform().transformRect(local);
}

bool Vodyanoy::CanOccupy(sf::Vector2f position, const Level &level) const
{
    const sf::Vector2f size = GetHitboxSize();
    const sf::FloatRect bounds({position.x - size.x / 2.f, position.y - size.y / 2.f}, size);
    const int startX = static_cast<int>(std::floor(bounds.position.x / level.GetTileSize()));
    const int endX =
        static_cast<int>(std::floor((bounds.position.x + bounds.size.x) / level.GetTileSize()));
    const int startY = static_cast<int>(std::floor(bounds.position.y / level.GetTileSize()));
    const int endY =
        static_cast<int>(std::floor((bounds.position.y + bounds.size.y) / level.GetTileSize()));

    for (int y = startY; y <= endY; y++)
    {
        for (int x = startX; x <= endX; x++)
        {
            if (!IsSwimmableTile(level.GetTile(x, y)))
            {
                return false;
            }
        }
    }
    return true;
}

void Vodyanoy::MoveWithCollisions(sf::Vector2f movement, const Level &level)
{
    sf::Vector2f position = getPosition();
    const sf::Vector2f horizontal = {position.x + movement.x, position.y};
    if (CanOccupy(horizontal, level))
    {
        position.x = horizontal.x;
    }

    const sf::Vector2f vertical = {position.x, position.y + movement.y};
    if (CanOccupy(vertical, level))
    {
        position.y = vertical.y;
    }
    setPosition(position);
}

sf::Vector2f Vodyanoy::FindFleeDirection(const Level &level) const
{
    const sf::Vector2f away = Normalize(getPosition() - m_player.getPosition());
    const sf::Vector2f perpendicular = {-away.y, away.x};
    const float probeDistance = 45.f;

    if (CanOccupy(getPosition() + away * probeDistance, level))
    {
        return away;
    }
    if (CanOccupy(getPosition() + perpendicular * probeDistance, level))
    {
        return perpendicular;
    }
    if (CanOccupy(getPosition() - perpendicular * probeDistance, level))
    {
        return -perpendicular;
    }
    return -away;
}

void Vodyanoy::OnHarpoonHit()
{
    if (m_entityState != EntityState::Active)
    {
        return;
    }
    m_health--;
    if (m_health <= 0)
    {
        m_player.SetVodyanoyChasing(false);
        m_player.SetVodyanoyDistance(std::numeric_limits<float>::infinity());
        m_entityState = EntityState::BalloonInflating;
        m_stateTimer = 0.f;
        m_floatOriginX = getPosition().x;
        return;
    }
    m_wounded = true;
    m_state = BehaviorState::Flee;
    m_fleeTimer = FLEE_DURATION;
    UpdateSprite({m_facingDirection, 0.f});
}

float Vodyanoy::GetCatchWeight() const
{
    return VODYANOY_CATCH_WEIGHT;
}

void Vodyanoy::UpdateSprite(sf::Vector2f direction)
{
    if (std::abs(direction.y) > std::abs(direction.x))
    {
        m_vertical = true;
        if (direction.y != 0.f)
        {
            m_verticalDirection = direction.y > 0.f ? -1.f : 1.f;
        }
    }
    else if (std::abs(direction.x) > 0.0001f)
    {
        m_vertical = false;
        m_facingDirection = direction.x > 0.f ? 1.f : -1.f;
    }

    const int frame = static_cast<int>(m_time * ANIMATION_FPS) % 2;
    const int row = (m_wounded ? 2 : 0) + (m_vertical ? 1 : 0);
    m_sprite.setTextureRect(
        sf::IntRect({frame * FRAME_WIDTH, row * FRAME_HEIGHT}, {FRAME_WIDTH, FRAME_HEIGHT}));
    m_sprite.setScale(m_vertical ? sf::Vector2f{m_facingDirection, m_verticalDirection}
                                 : sf::Vector2f{m_facingDirection, 1.f});
}

void Vodyanoy::Update(float deltaTime, const Level &level)
{
    m_time += deltaTime;

    if (m_entityState == EntityState::BalloonInflating)
    {
        m_player.SetVodyanoyChasing(false);
        m_player.SetVodyanoyDistance(std::numeric_limits<float>::infinity());
        m_stateTimer += deltaTime;
        const float progress = std::min(1.f, m_stateTimer / ENEMY_BALLOON_INFLATE_DURATION);
        const int frame = std::min(3, static_cast<int>(progress * 4.f));
        m_sprite.setTextureRect(
            sf::IntRect({frame * FRAME_WIDTH, FRAME_HEIGHT * 4}, {FRAME_WIDTH, FRAME_HEIGHT}));
        m_sprite.setScale({m_facingDirection, 1.f});
        if (m_stateTimer >= ENEMY_BALLOON_INFLATE_DURATION)
        {
            m_entityState = EntityState::Floating;
            m_stateTimer = 0.f;
        }
        return;
    }

    if (m_entityState == EntityState::Floating)
    {
        m_stateTimer += deltaTime;
        sf::Vector2f position = getPosition();
        position.x = m_floatOriginX +
                     std::sin(m_stateTimer * ENEMY_FLOAT_SWAY_SPEED) * ENEMY_FLOAT_SWAY_DISTANCE;
        position.y -= VODYANOY_FLOAT_SPEED * deltaTime;
        setPosition(position);
        const int frame = static_cast<int>(m_time * ANIMATION_FPS) % 2;
        m_sprite.setTextureRect(
            sf::IntRect({frame * FRAME_WIDTH, FRAME_HEIGHT * 5}, {FRAME_WIDTH, FRAME_HEIGHT}));
        m_sprite.setScale({m_facingDirection, 1.f});
        const int tileX = static_cast<int>(position.x / level.GetTileSize());
        const int tileY = static_cast<int>(position.y / level.GetTileSize());
        if (level.GetTile(tileX, tileY) == TileType::Surface)
        {
            m_entityState = EntityState::Collected;
        }
        return;
    }

    const sf::Vector2f toPlayer = m_player.getPosition() - getPosition();
    const float distance = Length(toPlayer);
    m_player.SetVodyanoyDistance(distance);
    sf::Vector2f direction;
    float speed = VODYANOY_PATROL_SPEED;

    if (m_state == BehaviorState::Flee)
    {
        m_player.SetVodyanoyChasing(false);
        m_fleeTimer -= deltaTime;
        direction = FindFleeDirection(level);
        speed = VODYANOY_FLEE_SPEED;
        if (m_fleeTimer <= 0.f)
        {
            m_state = BehaviorState::Patrol;
        }
    }
    else if (!m_player.IsDead() && distance <= DETECTION_RADIUS)
    {
        m_state = BehaviorState::Chase;
        m_player.SetVodyanoyChasing(true);
        direction = Normalize(toPlayer);
        speed = VODYANOY_CHASE_SPEED;
    }
    else
    {
        m_state = BehaviorState::Patrol;
        m_player.SetVodyanoyChasing(false);
        if (getPosition().x <= m_spawnPosition.x - m_patrolDistance)
        {
            m_patrolDirection = 1.f;
        }
        else if (getPosition().x >= m_spawnPosition.x + m_patrolDistance)
        {
            m_patrolDirection = -1.f;
        }
        direction = {m_patrolDirection, 0.f};
        if (!m_route.empty())
        {
            auto offset = m_route[m_nextPoint] - getPosition();
            if (offset.length() <= speed * deltaTime)
            {
                m_nextPoint = (m_nextPoint + 1) % m_route.size();
                offset = m_route[m_nextPoint] - getPosition();
            }
            direction = Normalize(offset);
        }
    }

    UpdateSprite(direction);
    MoveWithCollisions(direction * speed * deltaTime, level);

    if (!m_player.IsDead() && GetHitbox().findIntersection(m_player.GetHitbox()).has_value())
    {
        m_player.Die(DeathCause::Vodyanoy);
    }
}

void Vodyanoy::draw(sf::RenderTarget &target, sf::RenderStates states) const
{
    states.transform *= getTransform();
    target.draw(m_sprite, states);
}
