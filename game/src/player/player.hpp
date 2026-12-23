#pragma once
#include <limits>

#include <SFML/Graphics.hpp>

#include "../config.hpp"
#include "../entity/entity.hpp"
#include "diver-animations.hpp"

enum class TileType;
class World;

enum class HitboxOrientation
{
    Horizontal,
    Vertical
};

enum class PlayerState
{
    UnderWater,
    Surface,
    Relax,
    Dive
};

enum class DeathCause
{
    None,
    Vodyanoy,
    Suffocation
};

class Player : public Entity
{
  public:
    explicit Player(World &world);
    void Update(float deltaTime, const Level &level) override;
    void Reset(sf::Vector2f startPosition, int harpoonCount = PLAYER_MAX_HARPOONS);
    void Die(DeathCause cause);
    bool IsDead() const
    {
        return m_isDead;
    }
    DeathCause GetDeathCause() const
    {
        return m_deathCause;
    }
    void SetVodyanoyChasing(bool isChasing)
    {
        m_isVodyanoyChasing = isChasing;
    }
    bool IsVodyanoyChasing() const
    {
        return m_isVodyanoyChasing;
    }
    void SetVodyanoyDistance(float distance)
    {
        m_vodyanoyDistance = distance;
    }
    float GetVodyanoyDistance() const
    {
        return m_vodyanoyDistance;
    }
    void SetAimWorldX(float worldX);

    sf::FloatRect GetHitbox() const override;
    sf::FloatRect GetLocalHitbox() const
    {
        return m_hitbox;
    }
    sf::FloatRect GetGlobalBounds() const;

    void DrawDebug(sf::RenderTarget &target) const;

    void SetState(PlayerState newState);
    PlayerState GetState() const;
    diver::Anim GetAnim() const
    {
        return m_animator.current();
    }
    float GetAnimSpeed() const
    {
        return m_animator.speed();
    }
    float GetDepth(const Level &level) const;

    bool CanShoot() const
    {
        return m_canShoot;
    }
    bool IsReloading() const
    {
        return m_isReloading;
    }
    int GetAmmo() const
    {
        return m_ammo;
    }
    int GetHarpoonsRemaining() const
    {
        return m_harpoonsRemaining;
    }
    float GetReloadProgress() const;

    static void LessOxygen(float deltaTime, float drainSpeed = PLAYER_OXYGEN_DRAIN_SPEED);
    static void MoreOxygen(float deltaTime);
    static float GetOxygen();

    HitboxOrientation GetHitboxOrientation() const
    {
        return m_hitboxOrientation;
    }

  private:
    World &m_world;
    HitboxOrientation m_hitboxOrientation = HitboxOrientation::Horizontal;
    static float m_oxygen_percent;

    void draw(sf::RenderTarget &target, sf::RenderStates states) const override;

    void UpdateUnderWater(float deltaTime, const Level &level);
    void UpdateSurface(float deltaTime, const Level &level);
    void UpdateRelax(float deltaTime, const Level &level);
    void UpdateDive(float deltaTime, const Level &level);

    void UpdateShootAvailability();
    void TryShoot();
    void StartReload();
    void UpdateReload(float deltaTime);
    void CancelReload();

    void SetVerticalCollision(const Level &level);
    void SetHorizontalCollision(const Level &level);
    bool CanChangeHitbox(const sf::FloatRect &newHitbox, const Level &level) const;

    void SetRightSprite();
    void SetLeftSprite();
    void ApplyFacing();
    float FindWaterSurfaceY(const Level &level) const;
    void StickToSurface(const Level &level, diver::Anim anim, float deltaTime);

    bool CheckTileCollision(const sf::FloatRect &bounds, const Level &level, TileType type) const;

    sf::Texture m_textureSheet;
    sf::Sprite m_sprite;
    sf::Texture m_deadTexture;
    sf::Sprite m_deadSprite;
    sf::Texture m_suffocatedTexture;
    sf::Sprite m_suffocatedSprite;
    diver::Animator m_animator;
    sf::FloatRect m_hitbox;

    bool m_lastHorizontalPositionIsRight = true;
    PlayerState m_currentState = PlayerState::UnderWater;

    int m_ammo = PLAYER_MAX_AMMO;
    int m_harpoonsRemaining = PLAYER_MAX_HARPOONS;
    bool m_canShoot = true;
    bool m_isReloading = false;
    float m_reloadTimer = 0.f;
    bool m_prevShootInput = true;
    bool m_prevDashInput = true;
    bool m_surfaceDiveVertical = false;
    float m_dashTimer = 0.f;
    float m_dashCooldown = 0.f;
    sf::Vector2f m_dashDirection = {1.f, 0.f};
    bool m_isDead = false;
    bool m_isVodyanoyChasing = false;
    float m_vodyanoyDistance = std::numeric_limits<float>::infinity();
    DeathCause m_deathCause = DeathCause::None;
};
