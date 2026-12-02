#pragma once
#include <SFML/Graphics.hpp>
#include "diver-animations.hpp"
#include "../entity/entity.hpp"

enum class TileType;
class World;

constexpr sf::Vector2f HORIZONTAL_HITBOX = {100.f, 30.f};
constexpr sf::Vector2f VERTICAL_HITBOX   = {30.f, 100.f};
constexpr sf::Vector2f BIG_HITBOX        = {108.f, 108.f};

enum class HitboxOrientation {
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
    Shark,
    Suffocation
};

class Player : public Entity
{
public:
    static constexpr int   MAX_AMMO        = 1;
    static constexpr float RELOAD_DURATION = 1.12f;

    explicit Player(World& world);
    void Update(float deltaTime, const Level& level) override;
    void Reset(sf::Vector2f startPosition);
    void Die(DeathCause cause);
    bool IsDead() const { return m_isDead; }
    DeathCause GetDeathCause() const { return m_deathCause; }
    void SetSharkChasing(bool isChasing) { m_isSharkChasing = isChasing; }

    sf::FloatRect GetHitbox() const override;
    sf::FloatRect GetLocalHitbox() const { return m_hitbox; }
    sf::FloatRect GetGlobalBounds() const;

    void DrawDebug(sf::RenderTarget& target) const;

    void SetState(PlayerState newState);
    PlayerState GetState() const;
    diver::Anim GetAnim() const { return m_animator.current(); }
    float GetAnimSpeed() const { return m_animator.speed(); }
    float GetDepth(const Level& level) const;

    bool  CanShoot() const { return m_canShoot; }
    bool  IsReloading() const { return m_isReloading; }
    int   GetAmmo() const { return m_ammo; }
    float GetReloadProgress() const;

    static void LessOxygen(float deltaTime);
    static void MoreOxygen(float deltaTime);
    static float GetOxygen();

    HitboxOrientation GetHitboxOrientation() const { return m_hitboxOrientation; }

private:
    World& m_world;
    HitboxOrientation m_hitboxOrientation = HitboxOrientation::Horizontal;
    static float m_oxygen_percent;

    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

    void UpdateUnderWater(float deltaTime, const Level& level);
    void UpdateSurface(float deltaTime, const Level& level);
    void UpdateRelax(float deltaTime, const Level& level);
    void UpdateDive(float deltaTime, const Level& level);

    void UpdateShootAvailability();
    void TryShoot();
    void StartReload();
    void UpdateReload(float deltaTime);
    void CancelReload();

    void SetVerticalCollision(const Level& level);
    void SetHorizontalCollision(const Level& level);
    bool CanChangeHitbox(const sf::FloatRect& newHitbox, const Level& level) const;

    void SetRightSprite();
    void SetLeftSprite();
    void ApplyFacing();
    void SlowMovement(sf::Vector2f& movement, float speed, float deltaTime);
    void FastMovement(sf::Vector2f& movement, float speed, float deltaTime);

    float FindWaterSurfaceY(const Level& level) const;
    void  StickToSurface(const Level& level, diver::Anim anim, float deltaTime);

    bool CheckTileCollision(const sf::FloatRect& bounds, const Level& level, TileType type) const;

    sf::Texture     m_textureSheet;
    sf::Sprite      m_sprite;
    sf::Texture     m_deadTexture;
    sf::Sprite      m_deadSprite;
    sf::Texture     m_suffocatedTexture;
    sf::Sprite      m_suffocatedSprite;
    diver::Animator m_animator;
    sf::FloatRect   m_hitbox;

    bool m_lastHorizontalPositionIsRight = true;
    int  m_horizontalMovementBlockTicks  = 0;
    PlayerState m_currentState = PlayerState::UnderWater;

    int   m_ammo            = MAX_AMMO;
    bool  m_canShoot        = true;
    bool  m_isReloading     = false;
    float m_reloadTimer     = 0.f;
    bool  m_prevShootInput  = true;
    bool  m_prevReloadInput = false;
    bool  m_isDead          = false;
    bool  m_isSharkChasing  = false;
    DeathCause m_deathCause = DeathCause::None;
};
