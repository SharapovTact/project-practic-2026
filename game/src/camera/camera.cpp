#include "camera.hpp"

#include <algorithm>

#include "../config.hpp"
#include "../level/level.hpp"

constexpr float LOOK_DOWN_OFFSET = 250.f;
constexpr float LOOK_UP_OFFSET = 100.f;
constexpr float LOOK_SPEED = 3.f;

Camera::Camera()
{
    m_view.setSize({SCREEN_WIDTH, SCREEN_HEIGHT});
    m_view.setCenter({SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f});
}

void Camera::Update(float deltaTime, const sf::Vector2f &targetPos, const Level &level,
                    CameraLook look)
{
    float targetOffset = 0.f;
    if (look == CameraLook::Down)
    {
        targetOffset = LOOK_DOWN_OFFSET;
    }
    else if (look == CameraLook::Up)
    {
        targetOffset = -LOOK_UP_OFFSET;
    }
    m_offsetY += (targetOffset - m_offsetY) * std::min(1.f, LOOK_SPEED * deltaTime);

    sf::Vector2f cameraPos = targetPos;
    cameraPos.y += m_offsetY;

    float mapWidthPx = level.GetWidth() * level.GetTileSize();
    float mapHeightPx = level.GetHeight() * level.GetTileSize();

    float halfWinX = SCREEN_WIDTH / 2.f;
    float halfWinY = SCREEN_HEIGHT / 2.f;

    if (cameraPos.x < halfWinX)
    {
        cameraPos.x = halfWinX;
    }
    else if (cameraPos.x > mapWidthPx - halfWinX)
    {
        cameraPos.x = mapWidthPx - halfWinX;
    }

    if (cameraPos.y < halfWinY)
    {
        cameraPos.y = halfWinY;
    }
    else if (cameraPos.y > mapHeightPx - halfWinY)
    {
        cameraPos.y = mapHeightPx - halfWinY;
    }

    if (mapWidthPx < SCREEN_WIDTH)
    {
        cameraPos.x = mapWidthPx / 2.f;
    }
    if (mapHeightPx < SCREEN_HEIGHT)
    {
        cameraPos.y = mapHeightPx / 2.f;
    }

    m_view.setCenter(cameraPos);
}

const sf::View &Camera::GetView() const
{
    return m_view;
}