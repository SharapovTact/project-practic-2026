#pragma once

#include "fish.hpp"
#include <vector>

class Player;

class Perch : public Fish
{
public:
    Perch(Player& player, float homeX, sf::Vector2f patrolPosition, float patrolDistance,
        float speedMultiplier, std::vector<sf::Vector2f> escapeRoute);
};
