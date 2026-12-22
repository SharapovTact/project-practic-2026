#include "fish.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "../../config.hpp"
#include "../../level/level.hpp"
#include "../../player/player.hpp"

namespace
{
constexpr int FRAME_WIDTH = 96;
constexpr int FRAME_HEIGHT = 96;
constexpr float FISH_NOTICE_RADIUS = 320.f;
constexpr float FISH_HIDE_RADIUS = 430.f;
constexpr float FISH_HOME_OFFSET = 42.f;
constexpr float HOME_WIDTH = 64.f;
constexpr float HOME_HEIGHT = 2.f * HOME_WIDTH;
constexpr float HOME_DRAW_LIFT = 6.f;
constexpr float FISH_FLOAT_SPEED = 75.f;
constexpr float FISH_TAIL_FPS = 4.f;
constexpr float FISH_BOB_HEIGHT = 3.f;
constexpr float FISH_BOB_SPEED = 2.f;

}

Fish::Fish(Player &player, const sf::Texture &texture, Species species, float homeX,
           sf::Vector2f patrolPosition, float patrolDistance, float speedMultiplier,
           std::vector<sf::Vector2f> escapeRoute)
    : m_sprite(texture), m_player(player), m_species(species), m_homeX(homeX),
      m_escapeRoute(std::move(escapeRoute)), m_leftX(patrolPosition.x - patrolDistance),
      m_rightX(patrolPosition.x + patrolDistance), m_baseY(patrolPosition.y),
      m_speedMultiplier(speedMultiplier)
{
    if (m_escapeRoute.size() < 2)
    {
        m_escapeRoute.resize(2);
    }
    m_escapeRoute.front() = patrolPosition;
    m_sprite.setTextureRect(sf::IntRect({0, 0}, {FRAME_WIDTH, FRAME_HEIGHT}));
    m_sprite.setOrigin({FRAME_WIDTH / 2.f, FRAME_HEIGHT / 2.f});
    setPosition(patrolPosition);
}

void Fish::OnHarpoonHit()
{
    if (!IsShootable())
    {
        return;
    }
    m_entityState = EntityState::BalloonInflating;
    m_stateTimer = 0.f;
    m_floatOriginX = getPosition().x;
}

bool Fish::IsNearHarpoonPath(sf::Vector2f start, sf::Vector2f end) const
{
    const sf::FloatRect hitbox = GetHitbox();
    const float left = hitbox.position.x - m_species.nearMissRadius;
    const float right = hitbox.position.x + hitbox.size.x + m_species.nearMissRadius;
    const float top = hitbox.position.y - m_species.nearMissRadius;
    const float bottom = hitbox.position.y + hitbox.size.y + m_species.nearMissRadius;
    return std::max(start.x, end.x) >= left && std::min(start.x, end.x) <= right &&
           std::max(start.y, end.y) >= top && std::min(start.y, end.y) <= bottom;
}

void Fish::EscapeToHome()
{
    if (m_entityState != EntityState::Active || m_behavior != BehaviorState::Patrol ||
        m_escapeCooldown > 0.f)
    {
        return;
    }
    m_escapeCooldown = m_species.escapeCooldown;
    m_behavior = BehaviorState::Escaping;
    m_routeIndex = 0;
}

sf::Vector2f Fish::FindGroundHome(const Level &level) const
{
    const int tileX = static_cast<int>(m_homeX / level.GetTileSize());
    int tileY = static_cast<int>(getPosition().y / level.GetTileSize());
    while (tileY < level.GetHeight() && IsSwimmableTile(level.GetTile(tileX, tileY)))
    {
        tileY++;
    }
    const float groundY = static_cast<float>(tileY) * level.GetTileSize();
    return {m_homeX, groundY - FISH_HOME_OFFSET};
}

void Fish::SetHome(sf::Vector2f position)
{
    m_homePosition = position;
    m_escapeRoute.back() = m_homePosition;
    setPosition(m_homePosition);
}

void Fish::MoveAlongRoute(float deltaTime, bool towardHome)
{
    const std::size_t index = towardHome ? m_routeIndex : m_escapeRoute.size() - 1 - m_routeIndex;
    const sf::Vector2f target = m_escapeRoute[index];
    sf::Vector2f offset = target - getPosition();
    const float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);
    if (distance <= m_species.routeSpeed * deltaTime)
    {
        setPosition(target);
        m_routeIndex++;
        if (m_routeIndex >= m_escapeRoute.size())
        {
            m_behavior = towardHome ? BehaviorState::Hiding : BehaviorState::Patrol;
            m_routeIndex = 0;
        }
        return;
    }

    offset /= distance;
    move(offset * m_species.routeSpeed * deltaTime);
    if (std::abs(offset.x) > 0.01f)
    {
        m_direction = offset.x > 0.f ? 1.f : -1.f;
    }
}

sf::FloatRect Fish::GetHitbox() const
{
    const sf::FloatRect local(-m_species.hitboxSize / 2.f, m_species.hitboxSize);
    return getTransform().transformRect(local);
}

void Fish::Update(float deltaTime, const Level &level)
{
    m_time += deltaTime;
    m_escapeCooldown = std::max(0.f, m_escapeCooldown - deltaTime);

    if (m_entityState == EntityState::Active && m_behavior == BehaviorState::LeavingHome)
    {
        MoveAlongRoute(deltaTime, false);
    }

    if (m_entityState == EntityState::BalloonInflating)
    {
        m_stateTimer += deltaTime;
        const float progress = std::min(1.f, m_stateTimer / ENEMY_BALLOON_INFLATE_DURATION);
        const int frame = std::min(3, static_cast<int>(progress * 4.f));
        m_sprite.setTextureRect(
            sf::IntRect({frame * FRAME_WIDTH, FRAME_HEIGHT}, {FRAME_WIDTH, FRAME_HEIGHT}));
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
        position.y -= m_species.floatSpeed * deltaTime;
        setPosition(position);
        const int frame = static_cast<int>(m_time * FISH_TAIL_FPS) % 2;
        m_sprite.setTextureRect(
            sf::IntRect({frame * FRAME_WIDTH, FRAME_HEIGHT * 2}, {FRAME_WIDTH, FRAME_HEIGHT}));
        const int tileX = static_cast<int>(position.x / level.GetTileSize());
        const int tileY = static_cast<int>(position.y / level.GetTileSize());
        if (level.GetTile(tileX, tileY) == TileType::Surface)
        {
            m_entityState = EntityState::Collected;
        }
        return;
    }

    UpdateBehavior();
    if (m_behavior == BehaviorState::Returning || m_behavior == BehaviorState::Escaping)
    {
        MoveAlongRoute(deltaTime, m_behavior == BehaviorState::Escaping);
    }

    if (m_behavior == BehaviorState::Patrol)
    {
        sf::Vector2f position = getPosition();
        position.x += m_direction * m_species.patrolSpeed * m_speedMultiplier * deltaTime;
        const int tileY = static_cast<int>(position.y / level.GetTileSize());
        if (position.x < m_leftX || position.x > m_rightX || IsGroundAhead(position, level))
        {
            m_direction = -m_direction;
            position.x = getPosition().x;
        }
        position.y = m_baseY + std::sin(m_time * FISH_BOB_SPEED) * FISH_BOB_HEIGHT;
        setPosition(position);
    }

    const int frame = static_cast<int>(m_time * FISH_TAIL_FPS) % 2;
    m_sprite.setTextureRect(sf::IntRect({frame * FRAME_WIDTH, 0}, {FRAME_WIDTH, FRAME_HEIGHT}));
    m_sprite.setScale({m_direction, 1.f});
}

void Fish::UpdateBehavior()
{
    const sf::Vector2f distance = m_player.getPosition() - getPosition();
    const float playerDistance = std::sqrt(distance.x * distance.x + distance.y * distance.y);
    if (m_behavior == BehaviorState::Patrol && playerDistance < FISH_NOTICE_RADIUS)
    {
        m_behavior = BehaviorState::Escaping;
        m_routeIndex = 0;
    }
    else if (m_behavior == BehaviorState::Hiding && playerDistance > FISH_HIDE_RADIUS)
    {
        m_behavior = BehaviorState::Returning;
        m_routeIndex = 0;
    }
}

bool Fish::IsGroundAhead(sf::Vector2f position, const Level &level) const
{
    const float noseX = position.x + m_direction * getScale().x * FRAME_WIDTH / 2.f;
    const int tileX = static_cast<int>(noseX / level.GetTileSize());
    const int tileY = static_cast<int>(position.y / level.GetTileSize());
    return IsSolidTile(level.GetTile(tileX, tileY));
}

bool Fish::IsInsideHome() const
{
    const sf::FloatRect bounds(
        {m_homePosition.x - HOME_WIDTH / 2.f, m_homePosition.y + FISH_HOME_OFFSET - HOME_HEIGHT},
        {HOME_WIDTH, HOME_HEIGHT});
    return bounds.contains(getPosition());
}

void FishHome::draw(sf::RenderTarget &target, sf::RenderStates states) const
{
    sf::Sprite home(m_texture);
    const int frame = static_cast<int>(m_time * 2.f) % 2;
    home.setTextureRect({{frame * FRAME_WIDTH, 3 * FRAME_HEIGHT}, {FRAME_WIDTH, 2 * FRAME_HEIGHT}});
    home.setOrigin({FRAME_WIDTH / 2.f, 2.f * FRAME_HEIGHT});
    home.setScale({HOME_WIDTH / FRAME_WIDTH, HOME_HEIGHT / (2 * FRAME_HEIGHT)});
    home.setPosition({0.f, FISH_HOME_OFFSET - HOME_DRAW_LIFT});
    states.transform *= getTransform();
    target.draw(home, states);
}

void Fish::draw(sf::RenderTarget &target, sf::RenderStates states) const
{
    if (m_entityState == EntityState::Active && IsInsideHome())
    {
        return;
    }
    states.transform *= getTransform();
    target.draw(m_sprite, states);
}
