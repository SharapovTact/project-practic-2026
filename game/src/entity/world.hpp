#pragma once
#include <memory>
#include <utility>
#include <vector>

#include "entity.hpp"

class Harpoon;

class World : public sf::Drawable
{
  public:
    template <class T, class... Args> T &Spawn(Args &&...args)
    {
        auto entity = std::make_unique<T>(std::forward<Args>(args)...);
        T &ref = *entity;
        m_pending.push_back(std::move(entity));
        return ref;
    }

    Harpoon &SpawnHarpoon(sf::Vector2f position, sf::Vector2f direction);

    void Update(float deltaTime, const Level &level);
    bool HasVictoryTargets() const;
    void ActivatePending();
    float GetCatchWeight() const
    {
        return m_catchWeight;
    }

  private:
    void draw(sf::RenderTarget &target, sf::RenderStates states) const override;

    std::vector<std::unique_ptr<Entity>> m_entities;
    std::vector<std::unique_ptr<Entity>> m_pending;
    float m_catchWeight = 0.f;
};
