#pragma once

#include "../entity/entity.hpp"

class Harpoon : public Entity
{
  public:
    Harpoon(sf::Vector2f position, sf::Vector2f direction);

    void Update(float deltaTime, const Level &level) override;
    sf::FloatRect GetHitbox() const override;
    sf::Vector2f GetPreviousPosition() const
    {
        return m_previousPosition;
    }

  private:
    void draw(sf::RenderTarget &target, sf::RenderStates states) const override;
    static const sf::Texture &GetTexture();

    sf::Sprite m_sprite;
    sf::Vector2f m_direction{1.f, 0.f};
    sf::Vector2f m_previousPosition;
    sf::FloatRect m_localHitbox;
    float m_tipOffset = 0.f;
    float m_traveledDistance = 0.f;
};
