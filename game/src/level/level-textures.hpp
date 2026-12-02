#pragma once
#include <SFML/Graphics.hpp>

class LevelTextures
{
public:
    bool Load();

    bool IsLoaded() const { return m_loaded; }

    const sf::Texture& Surface() const { return m_surface; }
    const sf::Texture& Water() const { return m_water; }
    const sf::Texture& Ground() const { return m_ground; }

private:
    sf::Texture m_surface;
    sf::Texture m_water;
    sf::Texture m_ground;

    bool m_loaded = false;
};
