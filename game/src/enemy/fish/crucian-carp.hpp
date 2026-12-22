#pragma once
#include "fish.hpp"

class CrucianCarp : public Fish
{
  public:
    CrucianCarp(Player &player, float homeX, sf::Vector2f patrolPosition, float patrolDistance,
                float speedMultiplier, std::vector<sf::Vector2f> escapeRoute);
};
