#include "player.hpp"
#include "../config.hpp"
#include "../entity/world.hpp"
#include "../level/level.hpp"
#include <algorithm>
#include <cmath>

namespace {
    bool lastSpaceState = false;
    bool isDivingFromSurface = false;

    bool IsUpPressed()     { return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up); }
    bool IsDownPressed()   { return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down); }
    bool IsLeftPressed()   { return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left); }
    bool IsRightPressed()  { return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right); }
    bool IsShiftPressed()  { return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift); }
    bool IsShootPressed()  { return sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::F); }
    bool IsReloadPressed() { return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::R); }
}

constexpr float RELOAD_MOVE_FACTOR = 0.55f;

constexpr float PRESSURE_MODIFIER         = 0.02f;
constexpr int   HORIZONTAL_MOVEMENT_DELAY = 50;

constexpr float FAST_SWIM_ANIM_SPEED = 1.7f;
constexpr float SURFACE_STICK_SPEED  = 8.f;

constexpr float HARPOON_HALF_LENGTH = 29.f;

void Player::Reset(sf::Vector2f startPosition) {
    m_oxygen_percent = 100.f;
    m_isDead = false;
    m_isSharkChasing = false;
    m_deathCause = DeathCause::None;

    m_currentState = PlayerState::UnderWater;
    m_horizontalMovementBlockTicks = 0;

    m_ammo            = MAX_AMMO;
    m_isReloading     = false;
    m_reloadTimer     = 0.f;
    m_canShoot        = true;
    m_prevShootInput  = true;
    m_prevReloadInput = false;

    lastSpaceState = false;
    isDivingFromSurface = false;
    setPosition(startPosition);
    SetRightSprite();
    m_animator.play(diver::Anim::Hover, true);
}

void Player::UpdateShootAvailability()
{
    m_canShoot = (m_currentState == PlayerState::UnderWater)
              && (m_ammo > 0)
              && !m_isReloading
              && (m_hitboxOrientation == HitboxOrientation::Horizontal);
}

void Player::TryShoot()
{
    UpdateShootAvailability();
    if (!m_canShoot) {
        return;
    }

    const float dirX = m_lastHorizontalPositionIsRight ? 1.f : -1.f;
    const sf::Vector2f muzzlePos = getTransform().transformPoint(m_animator.muzzlePosition());
    const sf::Vector2f spawnPos = muzzlePos + sf::Vector2f{dirX * HARPOON_HALF_LENGTH, 0.f};
    const sf::Vector2f direction = {dirX, 0.f};

    m_world.SpawnHarpoon(spawnPos, direction);

    m_ammo = 0;
    UpdateShootAvailability();
}

void Player::StartReload()
{
    if (m_isReloading || m_ammo >= MAX_AMMO) {
        return;
    }
    if (m_currentState != PlayerState::UnderWater || m_hitboxOrientation != HitboxOrientation::Horizontal) {
        return;
    }

    m_isReloading = true;
    m_reloadTimer = 0.f;
    UpdateShootAvailability();
    m_animator.play(diver::Anim::Reload, true);
}

void Player::UpdateReload(float deltaTime)
{
    if (!m_isReloading) {
        return;
    }

    m_reloadTimer += deltaTime;
    if (m_animator.finished() || m_reloadTimer >= RELOAD_DURATION) {
        m_isReloading = false;
        m_reloadTimer = 0.f;
        m_ammo = MAX_AMMO;
        UpdateShootAvailability();
        m_animator.play(diver::Anim::Hover, true);
    }
}

void Player::CancelReload()
{
    if (m_isReloading) {
        m_isReloading = false;
        m_reloadTimer = 0.f;
        UpdateShootAvailability();
    }
}

void Player::StickToSurface(const Level& level, diver::Anim anim, float deltaTime)
{
    const float targetY = diver::hipYOnSurface(anim, FindWaterSurfaceY(level));
    const float k = std::min(1.f, SURFACE_STICK_SPEED * deltaTime);
    sf::Vector2f pos = getPosition();
    pos.y += (targetY - pos.y) * k;
    setPosition(pos);
}

void Player::SlowMovement(sf::Vector2f& movement, float speed, float deltaTime) {
    if (IsUpPressed()) {
        movement.y -= speed * deltaTime;
    }
    if (IsDownPressed()) {
        movement.y += speed * deltaTime;
    }
    if ((m_horizontalMovementBlockTicks == 0) && IsLeftPressed()) {
        movement.x -= speed * deltaTime;
        SetLeftSprite();
    }
    if ((m_horizontalMovementBlockTicks == 0) && IsRightPressed()) {
        movement.x += speed * deltaTime;
        SetRightSprite();
    }
}

void Player::FastMovement(sf::Vector2f& movement, float speed, float deltaTime) {
    if ((m_horizontalMovementBlockTicks == 0) && IsLeftPressed()) {
        movement.x -= speed * deltaTime;
        SetLeftSprite();
    }
    if ((m_horizontalMovementBlockTicks == 0) && IsRightPressed()) {
        movement.x += speed * deltaTime;
        SetRightSprite();
    }
}

static void NormalizationMovementVector(sf::Vector2f& movement, const float speed, const float deltaTime) {
    float length = std::sqrt(movement.x * movement.x + movement.y * movement.y);
    if (length > 0.f) {
        movement.x = (movement.x / length) * (speed * deltaTime);
        movement.y = (movement.y / length) * (speed * deltaTime);
    }
}

void Player::UpdateUnderWater(float deltaTime, const Level& level)
{
    const float chaseSpeed = m_isSharkChasing ? PLAYER_CHASE_SPEED : PLAYER_SPEED;
    float speed = chaseSpeed;
    sf::Vector2f movement(0.f, 0.f);
    Player::LessOxygen(deltaTime);

    const bool shootPressed  = IsShootPressed();
    const bool reloadPressed = IsReloadPressed();
    bool currentSpaceState   = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);

    if (!currentSpaceState) {
        isDivingFromSurface = false;
    }

    if (m_isReloading) {
        SetHorizontalCollision(level);
        speed = m_isSharkChasing ? PLAYER_CHASE_SPEED : PLAYER_SPEED * RELOAD_MOVE_FACTOR;
        SlowMovement(movement, speed, deltaTime);
        m_animator.play(diver::Anim::Reload);
        UpdateReload(deltaTime);
    }
    else {
        if (currentSpaceState) {
            speed = m_isSharkChasing ? PLAYER_CHASE_SPEED : PLAYER_SHIFT_SPEED;
            m_horizontalMovementBlockTicks = HORIZONTAL_MOVEMENT_DELAY;
            SetVerticalCollision(level);
            if (isDivingFromSurface) {
                movement.y += speed * deltaTime;
            } else {
                movement.y -= speed * deltaTime;
            }

            if (IsLeftPressed()) {
                movement.x -= speed * deltaTime;
                SetLeftSprite();
            }
            if (IsRightPressed()) {
                movement.x += speed * deltaTime;
                SetRightSprite();
            }
        }
        else {
            SetHorizontalCollision(level);
            if (IsShiftPressed()) {
                speed = m_isSharkChasing ? PLAYER_CHASE_SPEED : PLAYER_SHIFT_SPEED;
                FastMovement(movement, speed, deltaTime);
            } else {
                speed = chaseSpeed;
                SlowMovement(movement, speed, deltaTime);
            }
        }

        UpdateShootAvailability();

        if (shootPressed && !m_prevShootInput) {
            TryShoot();
        }
        if (reloadPressed && !m_prevReloadInput) {
            StartReload();
        }

        if (m_isReloading) {
            m_animator.play(diver::Anim::Reload);
        } else if (currentSpaceState) {
            m_animator.play(isDivingFromSurface ? diver::Anim::VerticalDown : diver::Anim::VerticalUp);
        } else if (movement.x != 0.f) {
            m_animator.play(diver::Anim::Swim);
            m_animator.setSpeed(IsShiftPressed() ? FAST_SWIM_ANIM_SPEED : 1.f);
        } else {
            m_animator.play(diver::Anim::Hover);
        }
    }

    m_prevShootInput  = shootPressed;
    m_prevReloadInput = reloadPressed;
    lastSpaceState    = currentSpaceState;

    if (m_horizontalMovementBlockTicks != 0) {
        m_horizontalMovementBlockTicks--;
    }
    NormalizationMovementVector(movement, speed, deltaTime);

    float currentDepth = GetHitbox().position.y;
    float pressureForce = currentDepth * PRESSURE_MODIFIER * deltaTime;
    movement.y += pressureForce;

    sf::FloatRect playerBounds = GetHitbox();
    playerBounds.position.x += movement.x;
    if (CheckTileCollision(playerBounds, level, TileType::Ground)) {
        movement.x = 0.f;
    }

    playerBounds = GetHitbox();
    playerBounds.position.y += movement.y;
    if (CheckTileCollision(playerBounds, level, TileType::Ground)) {
        movement.y = 0.f;
    }

    move(movement);

    sf::FloatRect currentBounds = GetHitbox();
    sf::FloatRect centerHitbox;
    centerHitbox.position.x = currentBounds.position.x + currentBounds.size.x / 3.f;
    centerHitbox.position.y = currentBounds.position.y + currentBounds.size.y / 3.f;
    centerHitbox.size = {1.f, 1.f};

    if (CheckTileCollision(centerHitbox, level, TileType::Surface)) {
        CancelReload();
        SetHorizontalCollision(level);
        SetState(PlayerState::Surface);
        m_animator.play(diver::Anim::Idle);
    }
}

void Player::UpdateSurface(float deltaTime, const Level& level)
{
    m_animator.play(diver::Anim::Idle);
    StickToSurface(level, diver::Anim::Idle, deltaTime);
    Player::MoreOxygen(deltaTime);

    bool currentSpaceState = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);

    if (currentSpaceState && !lastSpaceState) {
        SetState(PlayerState::Relax);
        m_animator.play(diver::Anim::Relax, true);
    }

    m_prevShootInput  = IsShootPressed();
    m_prevReloadInput = IsReloadPressed();
    lastSpaceState    = currentSpaceState;
}

void Player::UpdateRelax(float deltaTime, const Level& level)
{
    m_animator.play(diver::Anim::Relax);

    float speed = m_isSharkChasing ? PLAYER_CHASE_SPEED : (IsShiftPressed() ? PLAYER_SHIFT_SPEED : PLAYER_SPEED);

    sf::Vector2f movement(0.f, 0.f);
    if (IsLeftPressed()) {
        movement.x -= speed * deltaTime;
        SetLeftSprite();
    }
    if (IsRightPressed()) {
        movement.x += speed * deltaTime;
        SetRightSprite();
    }

    sf::FloatRect playerBounds = GetHitbox();
    playerBounds.position.x += movement.x;
    if (CheckTileCollision(playerBounds, level, TileType::Ground)) {
        movement.x = 0.f;
    }
    move(movement);

    m_animator.setSpeed(movement.x != 0.f ? (IsShiftPressed() ? 2.5f : 1.8f) : 1.f);

    StickToSurface(level, diver::Anim::Relax, deltaTime);
    Player::MoreOxygen(deltaTime);

    bool currentSpaceState = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);

    if (currentSpaceState && !lastSpaceState) {
        SetState(PlayerState::Dive);
        m_animator.play(diver::Anim::Dive, true);
    } else if (IsUpPressed()) {
        SetState(PlayerState::Surface);
        m_animator.play(diver::Anim::Idle, true);
    }

    m_prevShootInput  = IsShootPressed();
    m_prevReloadInput = IsReloadPressed();
    lastSpaceState    = currentSpaceState;
}

void Player::UpdateDive(float deltaTime, const Level&)
{
    Player::LessOxygen(deltaTime);

    if (m_animator.finished()) {
        move({0.f, diver::kDiveRootDy.back()});
        isDivingFromSurface = true;
        SetState(PlayerState::UnderWater);
        m_animator.play(diver::Anim::VerticalDown, true);
    }

    m_prevShootInput  = IsShootPressed();
    m_prevReloadInput = IsReloadPressed();
    lastSpaceState    = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);
}
