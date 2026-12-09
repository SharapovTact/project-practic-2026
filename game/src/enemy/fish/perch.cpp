#include "perch.hpp"
#include "../../level/level.hpp"
#include "../../player/player.hpp"
#include "../../config.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>

namespace {
    constexpr const char* PERCH_TEXTURE_PATH = "../../assets/fish/perch.png";
    constexpr int FRAME_WIDTH    = 96;
    constexpr int FRAME_HEIGHT   = 96;
    constexpr float PERCH_NOTICE_RADIUS = 320.f;
    constexpr float PERCH_HIDE_RADIUS = 430.f;
    constexpr float PERCH_HOME_OFFSET = 42.f;
    constexpr float PERCH_ROUTE_SPEED = 150.f;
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

Perch::Perch(Player& player, float homeX, sf::Vector2f patrolPosition, float patrolDistance,
    float speedMultiplier, std::vector<sf::Vector2f> escapeRoute)
    : m_sprite(PerchTexture()),
      m_player(player),
      m_homeX(homeX),
      m_patrolPosition(patrolPosition),
      m_escapeRoute(std::move(escapeRoute)),
      m_leftX(patrolPosition.x - patrolDistance),
      m_rightX(patrolPosition.x + patrolDistance),
      m_baseY(patrolPosition.y),
      m_speedMultiplier(speedMultiplier)
{
    if (!m_escapeRoute.empty()) {
        m_escapeRoute.front() = patrolPosition;
    }
    m_sprite.setTextureRect(sf::IntRect({0, 0}, {FRAME_WIDTH, FRAME_HEIGHT}));
    m_sprite.setOrigin({FRAME_WIDTH / 2.f, FRAME_HEIGHT / 2.f});
    setPosition(patrolPosition);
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

bool Perch::IsNearHarpoonPath(sf::Vector2f start, sf::Vector2f end) const
{
    const sf::FloatRect hitbox = GetHitbox();
    const float left = hitbox.position.x - PERCH_HARPOON_NEAR_MISS_RADIUS;
    const float right = hitbox.position.x + hitbox.size.x + PERCH_HARPOON_NEAR_MISS_RADIUS;
    const float top = hitbox.position.y - PERCH_HARPOON_NEAR_MISS_RADIUS;
    const float bottom = hitbox.position.y + hitbox.size.y + PERCH_HARPOON_NEAR_MISS_RADIUS;
    const bool crossesHorizontally = std::max(start.x, end.x) >= left
        && std::min(start.x, end.x) <= right;
    const bool crossesVertically = std::max(start.y, end.y) >= top
        && std::min(start.y, end.y) <= bottom;
    return crossesHorizontally && crossesVertically;
}

void Perch::EscapeToHome()
{
    if (m_entityState != EntityState::Active || m_behavior != BehaviorState::Patrol
        || m_escapeCooldown > 0.f) {
        return;
    }
    m_escapeCooldown = PERCH_ESCAPE_COOLDOWN;
    m_behavior = BehaviorState::Escaping;
    m_routeIndex = 0;
}

void Perch::UpdateHome(const Level& level)
{
    const int tileX = static_cast<int>(m_homeX / level.GetTileSize());
    int tileY = static_cast<int>(m_patrolPosition.y / level.GetTileSize());
    while (tileY < level.GetHeight() && level.GetTile(tileX, tileY) == TileType::Water) {
        tileY++;
    }
    const float groundY = static_cast<float>(tileY) * level.GetTileSize();
    m_homePosition = {m_homeX, groundY - PERCH_HOME_OFFSET};
    if (!m_escapeRoute.empty()) {
        m_escapeRoute.back() = m_homePosition;
    }
    setPosition(m_homePosition);
    m_homeReady = true;
}

void Perch::MoveAlongRoute(float deltaTime, bool towardHome)
{
    if (m_escapeRoute.empty()) {
        m_behavior = towardHome ? BehaviorState::Hiding : BehaviorState::Patrol;
        return;
    }

    const std::size_t index = towardHome ? m_routeIndex : m_escapeRoute.size() - 1 - m_routeIndex;
    const sf::Vector2f target = m_escapeRoute[index];
    sf::Vector2f offset = target - getPosition();
    const float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);
    if (distance <= PERCH_ROUTE_SPEED * deltaTime) {
        setPosition(target);
        m_routeIndex++;
        if (m_routeIndex >= m_escapeRoute.size()) {
            m_behavior = towardHome ? BehaviorState::Hiding : BehaviorState::Patrol;
            m_routeIndex = 0;
        }
        return;
    }

    offset /= distance;
    move(offset * PERCH_ROUTE_SPEED * deltaTime);
    if (std::abs(offset.x) > 0.01f) {
        m_direction = offset.x > 0.f ? 1.f : -1.f;
    }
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
    m_escapeCooldown = std::max(0.f, m_escapeCooldown - deltaTime);
    if (!m_homeReady) {
        UpdateHome(level);
    }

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

    UpdateBehavior();
    if (m_behavior == BehaviorState::LeavingHome || m_behavior == BehaviorState::Returning
        || m_behavior == BehaviorState::Escaping) {
        MoveAlongRoute(deltaTime, m_behavior == BehaviorState::Escaping);
    }

    sf::Vector2f position = getPosition();
    if (m_behavior != BehaviorState::Patrol) {
        const int frame = static_cast<int>(m_time * TAIL_FPS) % 2;
        m_sprite.setTextureRect(sf::IntRect({frame * FRAME_WIDTH, 0}, {FRAME_WIDTH, FRAME_HEIGHT}));
        m_sprite.setScale({m_direction, 1.f});
        return;
    }

    position.x += m_direction * PERCH_PATROL_SPEED * m_speedMultiplier * deltaTime;

    const bool reachedPatrolEdge = position.x < m_leftX || position.x > m_rightX;
    if (reachedPatrolEdge || IsGroundAhead(position, level)) {
        m_direction = -m_direction;
        position.x = getPosition().x;
    }

    position.y = m_baseY + std::sin(m_time * BOB_SPEED) * BOB_HEIGHT;
    setPosition(position);

    const int frame = static_cast<int>(m_time * TAIL_FPS) % 2;
    m_sprite.setTextureRect(sf::IntRect({frame * FRAME_WIDTH, 0}, {FRAME_WIDTH, FRAME_HEIGHT}));
    m_sprite.setScale({m_direction, 1.f});
}

void Perch::UpdateBehavior()
{
    const sf::Vector2f playerPosition = m_player.getPosition();
    const sf::Vector2f position = getPosition();
    const float distanceX = playerPosition.x - position.x;
    const float distanceY = playerPosition.y - position.y;
    const float playerDistance = std::sqrt(distanceX * distanceX + distanceY * distanceY);

    if (m_behavior == BehaviorState::Patrol && playerDistance < PERCH_NOTICE_RADIUS) {
        m_behavior = BehaviorState::Escaping;
        m_routeIndex = 0;
    } else if (m_behavior == BehaviorState::Hiding && playerDistance > PERCH_HIDE_RADIUS) {
        m_behavior = BehaviorState::Returning;
        m_routeIndex = 0;
    }
}

void Perch::DrawSeaweed(sf::RenderTarget& target) const
{
    const sf::Vector2f base = m_homePosition;
    for (int stalk = -2; stalk <= 2; stalk++) {
        const float sway = std::sin(m_time * 2.f + stalk * 0.8f) * 7.f;
        sf::VertexArray stem(sf::PrimitiveType::LineStrip, 4);
        stem[0].position = {base.x + stalk * 7.f, base.y + 20.f};
        stem[1].position = {base.x + stalk * 5.f + sway * 0.25f, base.y + 4.f};
        stem[2].position = {base.x + stalk * 4.f + sway * 0.65f, base.y - 14.f};
        stem[3].position = {base.x + stalk * 2.f + sway, base.y - 32.f - (2 - std::abs(stalk)) * 5.f};
        for (std::size_t i = 0; i < stem.getVertexCount(); i++) {
            stem[i].color = (stalk % 2 == 0) ? sf::Color(37, 108, 83) : sf::Color(54, 137, 96);
        }
        target.draw(stem);
    }
}

void Perch::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    DrawSeaweed(target);
    states.transform *= getTransform();
    target.draw(m_sprite, states);
}
