#pragma once
#include <vector>

#include "../../entity/entity.hpp"

class Player;

class FishHome : public Entity
{
  public:
    FishHome(sf::Vector2f position, const sf::Texture &texture) : m_texture(texture)
    {
        setPosition(position);
    }
    int GetLayer() const override
    {
        return -1;
    }
    void Update(float deltaTime, const Level &) override
    {
        m_time += deltaTime;
    }

  private:
    void draw(sf::RenderTarget &target, sf::RenderStates states) const override;
    const sf::Texture &m_texture;
    float m_time = 0.f;
};

class Fish : public Entity
{
  public:
    void Update(float deltaTime, const Level &level) override;
    int GetLayer() const override
    {
        return -2;
    }
    sf::FloatRect GetHitbox() const override;
    bool IsShootable() const override
    {
        return m_entityState == EntityState::Active && !IsInsideHome();
    }
    bool IsVictoryTarget() const override
    {
        return true;
    }
    bool IsNearHarpoonPath(sf::Vector2f start, sf::Vector2f end) const;
    void EscapeToHome();
    void SetHome(sf::Vector2f position);
    sf::Vector2f FindGroundHome(const Level &level) const;
    void OnHarpoonHit() override;
    EntityState GetEntityState() const override
    {
        return m_entityState;
    }
    float GetCatchWeight() const override
    {
        return m_species.catchWeight;
    }

  protected:
    struct Species
    {
        sf::Vector2f hitboxSize;
        float patrolSpeed;
        float routeSpeed;
        float catchWeight;
        float floatSpeed;
        float nearMissRadius;
        float escapeCooldown;
    };

    Fish(Player &player, const sf::Texture &texture, Species species, float homeX,
         sf::Vector2f patrolPosition, float patrolDistance, float speedMultiplier,
         std::vector<sf::Vector2f> escapeRoute);

  private:
    enum class BehaviorState
    {
        LeavingHome,
        Patrol,
        Escaping,
        Hiding,
        Returning
    };

    void draw(sf::RenderTarget &target, sf::RenderStates states) const override;
    void UpdateBehavior();
    bool IsInsideHome() const;
    void MoveAlongRoute(float deltaTime, bool towardHome);
    bool IsGroundAhead(sf::Vector2f position, const Level &level) const;

    sf::Sprite m_sprite;
    Player &m_player;
    Species m_species;
    float m_homeX;
    sf::Vector2f m_homePosition;
    std::vector<sf::Vector2f> m_escapeRoute;
    float m_leftX;
    float m_rightX;
    float m_baseY;
    float m_speedMultiplier;
    float m_direction = 1.f;
    float m_time = 0.f;
    float m_stateTimer = 0.f;
    float m_floatOriginX = 0.f;
    float m_escapeCooldown = 0.f;
    std::size_t m_routeIndex = 0;
    BehaviorState m_behavior = BehaviorState::LeavingHome;
    EntityState m_entityState = EntityState::Active;
};
