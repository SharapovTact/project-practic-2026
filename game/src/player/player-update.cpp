#include <algorithm>
#include <cmath>

#include "../config.hpp"
#include "../entity/world.hpp"
#include "../level/level.hpp"
#include "player.hpp"

namespace
{
bool IsUpPressed()
{
    return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
           sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up);
}
bool IsDownPressed()
{
    return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
           sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down);
}
bool IsLeftPressed()
{
    return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
           sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left);
}
bool IsRightPressed()
{
    return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
           sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right);
}
bool IsShiftPressed()
{
    return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) ||
           sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift);
}
bool IsShootPressed()
{
    return sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) ||
           sf::Keyboard::isKeyPressed(sf::Keyboard::Key::F);
}

sf::Vector2f MovementInput()
{
    sf::Vector2f input(0.f, 0.f);
    if (IsUpPressed())
    {
        input.y -= 1.f;
    }
    if (IsDownPressed())
    {
        input.y += 1.f;
    }
    if (IsLeftPressed())
    {
        input.x -= 1.f;
    }
    if (IsRightPressed())
    {
        input.x += 1.f;
    }
    const float length = std::sqrt(input.x * input.x + input.y * input.y);
    if (length > 0.f)
    {
        input /= length;
    }
    return input;
}
}

constexpr float SURFACE_STICK_SPEED = 8.f;

void Player::Reset(sf::Vector2f startPosition, int harpoonCount)
{
    m_oxygen_percent = 100.f;
    m_isDead = false;
    m_isVodyanoyChasing = false;
    m_vodyanoyDistance = std::numeric_limits<float>::infinity();
    m_deathCause = DeathCause::None;

    m_currentState = PlayerState::UnderWater;
    m_harpoonsRemaining = std::max(0, harpoonCount);
    m_ammo = m_harpoonsRemaining > 0 ? PLAYER_MAX_AMMO : 0;
    m_isReloading = false;
    m_reloadTimer = 0.f;
    m_canShoot = true;
    m_prevShootInput = true;
    m_prevDashInput = true;
    m_surfaceDiveVertical = false;
    m_dashTimer = 0.f;
    m_dashCooldown = 0.f;
    m_dashDirection = {1.f, 0.f};
    setPosition(startPosition);
    SetRightSprite();
    m_animator.play(diver::Anim::Hover, true);
    UpdateShootAvailability();
}

void Player::UpdateShootAvailability()
{
    m_canShoot = (m_currentState == PlayerState::UnderWater) && (m_ammo > 0) && !m_isReloading &&
                 (m_hitboxOrientation == HitboxOrientation::Horizontal);
}

void Player::TryShoot()
{
    UpdateShootAvailability();
    if (!m_canShoot)
    {
        return;
    }

    const float dirX = m_lastHorizontalPositionIsRight ? 1.f : -1.f;
    const sf::Vector2f muzzlePos = getTransform().transformPoint(m_animator.muzzlePosition());
    const sf::Vector2f spawnPos = muzzlePos + sf::Vector2f{dirX * PLAYER_HARPOON_HALF_LENGTH, 0.f};
    const sf::Vector2f direction = {dirX, 0.f};

    m_world.SpawnHarpoon(spawnPos, direction);

    m_ammo = 0;
    --m_harpoonsRemaining;
    UpdateShootAvailability();
}

void Player::StartReload()
{
    if (m_isReloading || m_ammo >= PLAYER_MAX_AMMO || m_harpoonsRemaining <= 0)
    {
        return;
    }
    if (m_currentState != PlayerState::UnderWater ||
        m_hitboxOrientation != HitboxOrientation::Horizontal)
    {
        return;
    }

    m_isReloading = true;
    m_reloadTimer = 0.f;
    UpdateShootAvailability();
    m_animator.play(diver::Anim::Reload, true);
}

void Player::UpdateReload(float deltaTime)
{
    if (!m_isReloading)
    {
        return;
    }

    m_reloadTimer += deltaTime;
    if (m_animator.finished() || m_reloadTimer >= PLAYER_RELOAD_DURATION)
    {
        m_isReloading = false;
        m_reloadTimer = 0.f;
        m_ammo = m_harpoonsRemaining > 0 ? PLAYER_MAX_AMMO : 0;
        UpdateShootAvailability();
        m_animator.play(diver::Anim::Hover, true);
    }
}

void Player::CancelReload()
{
    if (m_isReloading)
    {
        m_isReloading = false;
        m_reloadTimer = 0.f;
        UpdateShootAvailability();
    }
}

void Player::StickToSurface(const Level &level, diver::Anim anim, float deltaTime)
{
    const float targetY = diver::hipYOnSurface(anim, FindWaterSurfaceY(level));
    const float k = std::min(1.f, SURFACE_STICK_SPEED * deltaTime);
    sf::Vector2f pos = getPosition();
    pos.y += (targetY - pos.y) * k;
    setPosition(pos);
}

void Player::UpdateUnderWater(float deltaTime, const Level &level)
{
    const bool boostPressed = IsShiftPressed();
    const bool dashPressed = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);
    const sf::Vector2f input = MovementInput();
    if (m_surfaceDiveVertical && !IsDownPressed())
    {
        m_surfaceDiveVertical = false;
    }
    float speed = boostPressed ? PLAYER_SHIFT_SPEED : PLAYER_SPEED;
    const bool movingBackward = (input.x < 0.f && m_lastHorizontalPositionIsRight) ||
                                (input.x > 0.f && !m_lastHorizontalPositionIsRight);
    if (movingBackward)
    {
        speed *= PLAYER_BACKWARD_SPEED_FACTOR;
    }
    const bool shootPressed = IsShootPressed();
    if (m_dashCooldown > 0.f)
    {
        m_dashCooldown = std::max(0.f, m_dashCooldown - deltaTime);
    }
    if (dashPressed && !m_prevDashInput && m_dashCooldown == 0.f)
    {
        m_dashDirection = input;
        if (m_dashDirection.x == 0.f && m_dashDirection.y == 0.f)
        {
            m_dashDirection = {m_lastHorizontalPositionIsRight ? 1.f : -1.f, 0.f};
        }
        m_dashTimer = PLAYER_DASH_DURATION;
        m_dashCooldown = PLAYER_DASH_COOLDOWN;
    }

    const bool dashing = m_dashTimer > 0.f;
    const bool swimming = input != sf::Vector2f{};
    const float drainSpeed = (swimming || dashing) ? PLAYER_OXYGEN_DRAIN_SPEED
                                                  : PLAYER_OXYGEN_IDLE_DRAIN_SPEED;
    const float boostFactor = (boostPressed && swimming) ? PLAYER_OXYGEN_BOOST_FACTOR : 1.f;
    Player::LessOxygen(deltaTime, drainSpeed * boostFactor);

    const sf::Vector2f movementDirection = dashing ? m_dashDirection : input;
    const bool verticalPose =
        m_surfaceDiveVertical ||
        (boostPressed && std::abs(movementDirection.y) > std::abs(movementDirection.x));
    sf::Vector2f movement;
    if (dashing)
    {
        movement = m_dashDirection * PLAYER_DASH_SPEED * deltaTime;
        m_dashTimer = std::max(0.f, m_dashTimer - deltaTime);
    }
    else
    {
        movement = input * speed * deltaTime;
    }

    if (m_isReloading)
    {
        SetHorizontalCollision(level);
        if (!dashing)
        {
            const float reloadSpeed = PLAYER_SPEED * PLAYER_RELOAD_MOVE_FACTOR *
                                      (movingBackward ? PLAYER_BACKWARD_SPEED_FACTOR : 1.f);
            movement = input * reloadSpeed * deltaTime;
        }
        m_animator.play(diver::Anim::Reload);
        UpdateReload(deltaTime);
    }
    else
    {
        if (verticalPose)
        {
            SetVerticalCollision(level);
        }
        else
        {
            SetHorizontalCollision(level);
        }

        UpdateShootAvailability();

        if (shootPressed && !m_prevShootInput)
        {
            TryShoot();
        }
        StartReload();

        if (m_isReloading)
        {
            m_animator.play(diver::Anim::Reload);
        }
        else if (verticalPose)
        {
            m_animator.play(movementDirection.y < 0.f ? diver::Anim::VerticalUp
                                                      : diver::Anim::VerticalDown);
            m_animator.setSpeed(boostPressed ? PLAYER_FAST_SWIM_ANIM_SPEED : 1.f);
        }
        else if (movementDirection.x != 0.f)
        {
            m_animator.play(diver::Anim::Swim);
            m_animator.setSpeed(boostPressed ? PLAYER_FAST_SWIM_ANIM_SPEED : 1.f);
        }
        else
        {
            m_animator.play(diver::Anim::Hover);
        }
    }

    m_prevShootInput = shootPressed;
    m_prevDashInput = dashPressed;

    float currentDepth = GetHitbox().position.y;
    float pressureForce = currentDepth * PLAYER_PRESSURE_MODIFIER * deltaTime;
    movement.y += pressureForce;

    sf::FloatRect playerBounds = GetHitbox();
    playerBounds.position.x += movement.x;
    if (CheckTileCollision(playerBounds, level, TileType::Ground))
    {
        movement.x = 0.f;
    }

    playerBounds = GetHitbox();
    playerBounds.position.y += movement.y;
    if (CheckTileCollision(playerBounds, level, TileType::Ground))
    {
        movement.y = 0.f;
    }

    move(movement);

    sf::FloatRect currentBounds = GetHitbox();
    sf::FloatRect centerHitbox;
    centerHitbox.position.x = currentBounds.position.x + currentBounds.size.x / 3.f;
    centerHitbox.position.y = currentBounds.position.y + currentBounds.size.y / 3.f;
    centerHitbox.size = {1.f, 1.f};

    if (CheckTileCollision(centerHitbox, level, TileType::Surface))
    {
        CancelReload();
        SetHorizontalCollision(level);
        SetState(PlayerState::Surface);
        m_animator.play(diver::Anim::Idle);
    }
}

void Player::UpdateSurface(float deltaTime, const Level &level)
{
    Player::MoreOxygen(deltaTime);

    const float speed = IsShiftPressed() ? PLAYER_SHIFT_SPEED : PLAYER_SPEED;
    sf::Vector2f movement(0.f, 0.f);
    if (IsLeftPressed())
    {
        movement.x -= speed * deltaTime;
    }
    if (IsRightPressed())
    {
        movement.x += speed * deltaTime;
    }

    const bool isMoving = movement.x != 0.f;
    if (movement.x < 0.f)
    {
        SetLeftSprite();
    }
    if (movement.x > 0.f)
    {
        SetRightSprite();
    }
    const diver::Anim surfaceAnim = isMoving ? diver::Anim::Relax : diver::Anim::Idle;
    m_animator.play(surfaceAnim);
    m_animator.setSpeed(isMoving ? (IsShiftPressed() ? 2.5f : 1.8f) : 1.f);
    StickToSurface(level, surfaceAnim, deltaTime);

    sf::FloatRect playerBounds = GetHitbox();
    playerBounds.position.x += movement.x;
    if (!CheckTileCollision(playerBounds, level, TileType::Ground))
    {
        move(movement);
    }

    if (IsDownPressed())
    {
        SetVerticalCollision(level);
        m_surfaceDiveVertical = true;
        SetState(PlayerState::Dive);
        m_animator.play(diver::Anim::Dive, true);
    }

    m_prevShootInput = IsShootPressed();
    m_prevDashInput = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);
}

void Player::UpdateRelax(float deltaTime, const Level &level)
{
    m_animator.play(diver::Anim::Relax);

    float speed = IsShiftPressed() ? PLAYER_SHIFT_SPEED : PLAYER_SPEED;

    sf::Vector2f movement(0.f, 0.f);
    if (IsLeftPressed())
    {
        movement.x -= speed * deltaTime;
        SetLeftSprite();
    }
    if (IsRightPressed())
    {
        movement.x += speed * deltaTime;
        SetRightSprite();
    }

    sf::FloatRect playerBounds = GetHitbox();
    playerBounds.position.x += movement.x;
    if (CheckTileCollision(playerBounds, level, TileType::Ground))
    {
        movement.x = 0.f;
    }
    move(movement);

    m_animator.setSpeed(movement.x != 0.f ? (IsShiftPressed() ? 2.5f : 1.8f) : 1.f);

    StickToSurface(level, diver::Anim::Relax, deltaTime);
    Player::MoreOxygen(deltaTime);

    if (IsDownPressed())
    {
        SetVerticalCollision(level);
        m_surfaceDiveVertical = true;
        SetState(PlayerState::Dive);
        m_animator.play(diver::Anim::Dive, true);
    }

    m_prevShootInput = IsShootPressed();
    m_prevDashInput = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);
}

void Player::UpdateDive(float deltaTime, const Level &)
{
    Player::LessOxygen(deltaTime);

    if (m_animator.finished())
    {
        move({0.f, diver::kDiveRootDy.back()});
        SetState(PlayerState::UnderWater);
        m_animator.play(diver::Anim::VerticalDown, true);
    }

    m_prevShootInput = IsShootPressed();
    m_prevDashInput = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);
}
