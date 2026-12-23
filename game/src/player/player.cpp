#include "player.hpp"

#include <algorithm>
#include <iostream>
#include <string>

#include "../config.hpp"
#include "../level/level.hpp"
#include "../state-manager/state-manager.hpp"

constexpr float OXYGEN_MORE_SPEED = 20.f;
constexpr float PIXELS_PER_METER = 64.f;

constexpr const char *spritesSrc = "../../assets/player/";
constexpr const char *sheetName = "diver_sheet.png";
constexpr const char *deadSpriteName = "dead_diver.png";
constexpr const char *suffocatedSpriteName = "suffocated_diver.png";

float Player::m_oxygen_percent = 100.f;

Player::Player(World &world)
    : m_world(world), m_sprite(m_textureSheet), m_deadSprite(m_deadTexture),
      m_suffocatedSprite(m_suffocatedTexture), m_animator(m_sprite),
      m_currentState(PlayerState::UnderWater)
{
    const std::string sheetPath = std::string(spritesSrc) + sheetName;
    if (!m_textureSheet.loadFromFile(sheetPath))
    {
        std::cerr << ConsoleUtf8("Ошибка: не удалось загрузить текстуру '" + sheetPath + "'\n");
    }
    m_sprite.setTexture(m_textureSheet);

    const std::string deadSpritePath = std::string(spritesSrc) + deadSpriteName;
    if (!m_deadTexture.loadFromFile(deadSpritePath))
    {
        std::cerr << ConsoleUtf8("Ошибка: не удалось загрузить текстуру '" + deadSpritePath +
                                 "'\n");
    }
    m_deadSprite.setTexture(m_deadTexture, true);
    const sf::Vector2u deadSize = m_deadTexture.getSize();
    m_deadSprite.setOrigin(
        {static_cast<float>(deadSize.x) / 2.f, static_cast<float>(deadSize.y) / 2.f});

    const std::string suffocatedSpritePath = std::string(spritesSrc) + suffocatedSpriteName;
    if (!m_suffocatedTexture.loadFromFile(suffocatedSpritePath))
    {
        std::cerr << ConsoleUtf8("Ошибка: не удалось загрузить текстуру '" + suffocatedSpritePath +
                                 "'\n");
    }
    m_suffocatedSprite.setTexture(m_suffocatedTexture, true);
    const sf::Vector2u suffocatedSize = m_suffocatedTexture.getSize();
    m_suffocatedSprite.setOrigin(
        {static_cast<float>(suffocatedSize.x) / 2.f, static_cast<float>(suffocatedSize.y) / 2.f});

    m_lastHorizontalPositionIsRight = true;
    ApplyFacing();
    m_animator.play(diver::Anim::Hover, true);

    m_hitbox = {-PLAYER_HORIZONTAL_HITBOX / 2.f, PLAYER_HORIZONTAL_HITBOX};
}

float Player::GetOxygen()
{
    return Player::m_oxygen_percent;
}

void Player::LessOxygen(float deltaTime, float drainSpeed)
{
    if (Player::m_oxygen_percent > 0.f)
    {
        Player::m_oxygen_percent -= drainSpeed * deltaTime;
    }
    if (Player::m_oxygen_percent < 0.f)
    {
        Player::m_oxygen_percent = 0.f;
    }
}

void Player::MoreOxygen(float deltaTime)
{
    if (Player::m_oxygen_percent < 100.f)
    {
        Player::m_oxygen_percent += OXYGEN_MORE_SPEED * deltaTime;
    }
    if (Player::m_oxygen_percent > 100.f)
    {
        Player::m_oxygen_percent = 100.f;
    }
}

sf::FloatRect Player::GetHitbox() const
{
    return getTransform().transformRect(m_hitbox);
}

sf::FloatRect Player::GetGlobalBounds() const
{
    return getTransform().transformRect(m_sprite.getGlobalBounds());
}

void Player::SetState(PlayerState newState)
{
    m_currentState = newState;
    UpdateShootAvailability();
}

PlayerState Player::GetState() const
{
    return m_currentState;
}

void Player::Die(DeathCause cause)
{
    if (m_isDead)
    {
        return;
    }
    m_isDead = true;
    m_deathCause = cause;
    m_isReloading = false;
    m_canShoot = false;
    m_deadSprite.setScale({m_lastHorizontalPositionIsRight ? 1.f : -1.f, 1.f});
    m_suffocatedSprite.setScale({m_lastHorizontalPositionIsRight ? 1.f : -1.f, 1.f});
    StateManager::SetGameState(GameState::GameOver);
}

float Player::GetReloadProgress() const
{
    if (!m_isReloading)
    {
        return m_ammo > 0 ? 1.f : 0.f;
    }
    return std::clamp(m_reloadTimer / PLAYER_RELOAD_DURATION, 0.f, 1.f);
}

void Player::ApplyFacing()
{
    m_sprite.setScale({m_lastHorizontalPositionIsRight ? 1.f : -1.f, 1.f});
}

void Player::SetRightSprite()
{
    m_lastHorizontalPositionIsRight = true;
    ApplyFacing();
}

void Player::SetLeftSprite()
{
    m_lastHorizontalPositionIsRight = false;
    ApplyFacing();
}

void Player::SetAimWorldX(float worldX)
{
    if (worldX < getPosition().x)
    {
        SetLeftSprite();
    }
    else if (worldX > getPosition().x)
    {
        SetRightSprite();
    }
}

float Player::GetDepth(const Level &level) const
{
    if (m_currentState == PlayerState::Surface || m_currentState == PlayerState::Relax)
    {
        return 0.f;
    }
    const float y = getPosition().y + m_animator.rootOffset().y;
    return std::max(0.f, (y - FindWaterSurfaceY(level)) / PIXELS_PER_METER);
}

void Player::Update(float deltaTime, const Level &level)
{
    if (m_isDead)
    {
        return;
    }
    switch (m_currentState)
    {
    case PlayerState::UnderWater:
        UpdateUnderWater(deltaTime, level);
        break;
    case PlayerState::Surface:
        UpdateSurface(deltaTime, level);
        break;
    case PlayerState::Relax:
        UpdateRelax(deltaTime, level);
        break;
    case PlayerState::Dive:
        UpdateDive(deltaTime, level);
        break;
    }

    UpdateShootAvailability();

    m_animator.update(sf::seconds(deltaTime));

    const float dir = m_lastHorizontalPositionIsRight ? 1.f : -1.f;
    sf::Vector2f offset = m_animator.rootOffset();
    offset.x *= dir;
    m_sprite.setPosition(offset);
    m_sprite.setRotation(sf::degrees(m_animator.reloadTiltDeg() * dir));

    if (Player::GetOxygen() == 0.f)
    {
        Die(DeathCause::Suffocation);
    }
}

void Player::draw(sf::RenderTarget &target, sf::RenderStates states) const
{
    states.transform *= getTransform();
    if (m_isDead)
    {
        if (m_deathCause == DeathCause::Suffocation)
        {
            target.draw(m_suffocatedSprite, states);
        }
        else
        {
            target.draw(m_deadSprite, states);
        }
        return;
    }
    target.draw(m_sprite, states);

    if (m_isReloading)
    {
        const float progress = GetReloadProgress();
        constexpr float BAR_W = 46.f;
        constexpr float BAR_H = 5.f;

        sf::RectangleShape barBg({BAR_W, BAR_H});
        barBg.setPosition({-BAR_W / 2.f, -48.f});
        barBg.setFillColor(sf::Color(0, 0, 0, 150));
        barBg.setOutlineThickness(1.f);
        barBg.setOutlineColor(sf::Color(255, 255, 255, 160));
        target.draw(barBg, states);

        sf::RectangleShape barFill({BAR_W * progress, BAR_H});
        barFill.setPosition({-BAR_W / 2.f, -48.f});
        barFill.setFillColor(sf::Color(110, 215, 255, 230));
        target.draw(barFill, states);
    }
}
