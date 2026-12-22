#pragma once
#include <SFML/Graphics.hpp>

class LevelTextures
{
  public:
    bool Load();

    bool IsLoaded() const
    {
        return m_loaded;
    }

    const sf::Texture &Surface() const
    {
        return m_surface;
    }
    const sf::Texture &Water() const
    {
        return m_water;
    }
    const sf::Texture &Ground() const
    {
        return m_ground;
    }
    const sf::Texture &Sand() const
    {
        return m_sand;
    }
    const sf::Texture &Snag() const
    {
        return m_snag;
    }
    const sf::Texture &Seaweed() const
    {
        return m_seaweed;
    }
    const sf::Texture &Boat() const
    {
        return m_boat;
    }
    const sf::Texture &BoatStart() const
    {
        return m_boatStart;
    }

  private:
    sf::Texture m_surface;
    sf::Texture m_water;
    sf::Texture m_ground;
    sf::Texture m_sand;
    sf::Texture m_snag;
    sf::Texture m_seaweed;
    sf::Texture m_boat;
    sf::Texture m_boatStart;

    bool m_loaded = false;
};
