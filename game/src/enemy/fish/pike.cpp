#include "pike.hpp"
#include "../../player/player.hpp"
#include <iostream>
#include <utility>

namespace {
    const sf::Texture& PikeTexture()
    {
        static sf::Texture texture;
        static bool loaded = false;
        if (!loaded) {
            loaded = true;
            if (!texture.loadFromFile("../../assets/fish/pike.png")) {
                std::cerr << "Failed to load pike texture\n";
            }
            texture.setSmooth(false);
        }
        return texture;
    }
}

Pike::Pike(Player& player, float homeX, sf::Vector2f patrolPosition,
    float patrolDistance, float speedMultiplier, std::vector<sf::Vector2f> escapeRoute)
    : Fish(player, PikeTexture(), {{68.f, 22.f}, 105.f, 190.f, 4.f, 65.f, 78.f, 1.6f}, homeX,
        patrolPosition, patrolDistance, speedMultiplier, std::move(escapeRoute))
{}
