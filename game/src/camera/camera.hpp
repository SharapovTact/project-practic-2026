#pragma once
#include <SFML/Graphics.hpp>

class Level;

enum class CameraLook
{
    Center,
    Down,
    Up
};

class Camera
{
  public:
    Camera();
    void Update(float deltaTime, const sf::Vector2f &targetPos, const Level &level,
                CameraLook look);
    const sf::View &GetView() const;

  private:
    sf::View m_view;
    float m_offsetY = 0.f;
};