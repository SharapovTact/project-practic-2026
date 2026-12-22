#pragma once
#include <vector>

#include "../../entity/entity.hpp"

class Player;

class Vodyanoy : public Entity
{
  public:
    Vodyanoy(Player &player, sf::Vector2f position, float patrolDistance);
    void SetPatrolRoute(std::vector<sf::Vector2f> route)
    {
        m_route = std::move(route);
    }

    void Update(float deltaTime, const Level &level) override;
    int GetLayer() const override
    {
        return -1;
    }
    sf::FloatRect GetHitbox() const override;
    bool IsShootable() const override
    {
        return m_entityState == EntityState::Active;
    }
    void OnHarpoonHit() override;
    EntityState GetEntityState() const override
    {
        return m_entityState;
    }
    float GetCatchWeight() const override;

  private:
    enum class BehaviorState
    {
        Patrol,
        Chase,
        Flee
    };

    void draw(sf::RenderTarget &target, sf::RenderStates states) const override;
    bool CanOccupy(sf::Vector2f position, const Level &level) const;
    void MoveWithCollisions(sf::Vector2f movement, const Level &level);
    sf::Vector2f FindFleeDirection(const Level &level) const;
    sf::Vector2f GetHitboxSize() const;
    void UpdateSprite(sf::Vector2f direction);

    Player &m_player;
    sf::Sprite m_sprite;
    sf::Vector2f m_spawnPosition;
    std::vector<sf::Vector2f> m_route;
    std::size_t m_nextPoint = 0;
    float m_patrolDistance;
    float m_patrolDirection = 1.f;
    float m_facingDirection = 1.f;
    float m_verticalDirection = 1.f;
    float m_fleeTimer = 0.f;
    float m_time = 0.f;
    int m_health = 2;
    bool m_wounded = false;
    bool m_vertical = false;
    float m_stateTimer = 0.f;
    float m_floatOriginX = 0.f;
    EntityState m_entityState = EntityState::Active;
    BehaviorState m_state = BehaviorState::Patrol;
};
