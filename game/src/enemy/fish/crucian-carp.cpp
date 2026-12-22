#include "crucian-carp.hpp"

#include <iostream>
#include <utility>

namespace
{
const sf::Texture &CarpTexture()
{
    static const sf::Texture texture = []
    {
        sf::Texture result;
        if (!result.loadFromFile("../../assets/fish/crucian_carp.png"))
        {
            std::cerr << "Failed to load crucian carp texture\n";
        }
        return result;
    }();
    return texture;
}
}

CrucianCarp::CrucianCarp(Player &player, float homeX, sf::Vector2f patrolPosition,
                         float patrolDistance, float speedMultiplier,
                         std::vector<sf::Vector2f> escapeRoute)
    : Fish(player, CarpTexture(), {{58.f, 34.f}, 48.f, 132.f, 2.f, 75.f, 90.f, 1.2f}, homeX,
           patrolPosition, patrolDistance, speedMultiplier, std::move(escapeRoute))
{
    setScale({0.5f, 0.5f});
}
