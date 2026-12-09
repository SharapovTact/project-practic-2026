#pragma once

#include "fish.hpp"
#include <vector>

class Player;

class Pike : public Fish
{
public:
    Pike(Player& player, float homeX, sf::Vector2f patrolPosition, float patrolDistance,
        float speedMultiplier, std::vector<sf::Vector2f> escapeRoute);
};
