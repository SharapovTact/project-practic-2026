#pragma once
#include "../../entity/entity.hpp"

class Perch : public Entity
{
public:
    Perch(sf::Vector2f position, float patrolDistance);

    void Update(float deltaTime, const Level& level) override;
    int GetLayer() const override { return -1; }
    sf::FloatRect GetHitbox() const override;
    bool IsShootable() const override { return true; }
    bool IsVictoryTarget() const override { return true; }

private:
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;
    bool IsGroundAhead(sf::Vector2f position, const Level& level) const;

    sf::Sprite m_sprite;
    float m_leftX;
    float m_rightX;
    float m_baseY;
    float m_direction = 1.f;
    float m_time = 0.f;
};
