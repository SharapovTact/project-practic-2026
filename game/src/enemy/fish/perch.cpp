#include "perch.hpp"
#include "../../player/player.hpp"
#include <iostream>
#include <utility>

namespace {
    const sf::Texture& PerchTexture()
    {
        static sf::Texture texture;
        static bool loaded = false;
        if (!loaded) {
            loaded = true;
            if (!texture.loadFromFile("../../assets/fish/perch.png")) {
                std::cerr << "Failed to load perch texture\n";
            }
            texture.setSmooth(false);
        }
        return texture;
    }
}

Perch::Perch(Player& player, float homeX, sf::Vector2f patrolPosition,
    float patrolDistance, float speedMultiplier, std::vector<sf::Vector2f> escapeRoute)
    : Fish(player, PerchTexture(), {{54.f, 26.f}, 60.f, 150.f, 2.5f, 75.f, 100.f, 1.2f}, homeX,
        patrolPosition, patrolDistance, speedMultiplier, std::move(escapeRoute))
{}
