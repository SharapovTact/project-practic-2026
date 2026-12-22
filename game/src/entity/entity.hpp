#pragma once
#include <SFML/Graphics.hpp>

class Level;

enum class EntityState
{
    Active,
    BalloonInflating,
    Floating,
    Collected
};

class Entity : public sf::Transformable, public sf::Drawable
{
  public:
    virtual ~Entity() = default;
    virtual void Update(float deltaTime, const Level &level) = 0;
    virtual int GetLayer() const
    {
        return 0;
    }
    virtual sf::FloatRect GetHitbox() const
    {
        return {};
    }
    virtual bool IsShootable() const
    {
        return false;
    }
    virtual bool IsVictoryTarget() const
    {
        return false;
    }
    virtual void OnHarpoonHit()
    {
        Kill();
    }
    virtual EntityState GetEntityState() const
    {
        return EntityState::Active;
    }
    virtual float GetCatchWeight() const
    {
        return 0.f;
    }
    bool IsAlive() const
    {
        return m_alive;
    }
    void Kill()
    {
        m_alive = false;
    }

  protected:
    bool m_alive = true;
};
