#pragma once
#include "../../entity/entity.hpp"

class Player;

class Perch : public Entity
{
public:
    Perch(Player& player, sf::Vector2f position, float patrolDistance, float speed);

    void Update(float deltaTime, const Level& level) override;
    int GetLayer() const override { return -1; }
    sf::FloatRect GetHitbox() const override;
    bool IsShootable() const override { return m_entityState == EntityState::Active; }
    bool IsVictoryTarget() const override { return true; }
    void OnHarpoonHit() override;
    EntityState GetEntityState() const override { return m_entityState; }
    float GetCatchWeight() const override;

private:
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;
    bool IsGroundAhead(sf::Vector2f position, const Level& level) const;

    sf::Sprite m_sprite;
    Player& m_player;
    float m_leftX;
    float m_rightX;
    float m_baseY;
    float m_speed;
    float m_direction = 1.f;
    float m_time = 0.f;
    float m_stateTimer = 0.f;
    float m_floatOriginX = 0.f;
    EntityState m_entityState = EntityState::Active;
};
