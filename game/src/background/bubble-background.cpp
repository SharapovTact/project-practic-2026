#include "bubble-background.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>

#include "../level/level.hpp"

namespace
{
constexpr float VIEW_MARGIN_FACTOR = 0.15f;
constexpr float HALF_EXTENT = 0.5f;
constexpr float SURFACE_MARGIN = 8.f;

constexpr float MIN_RADIUS = 0.75f;
constexpr float MAX_RADIUS = 2.5f;

constexpr float MIN_SPEED = 18.f;
constexpr float MAX_SPEED = 52.f;

constexpr float MIN_SIN_AMPLITUDE = 5.f;
constexpr float MAX_SIN_AMPLITUDE = 16.f;
constexpr float SIN_FREQUENCY = 1.4f;
constexpr float TWO_PI = 6.2831853f;

constexpr std::size_t CIRCLE_POINT_COUNT = 14;
constexpr float OUTLINE_THICKNESS = 1.f;
const sf::Color BUBBLE_FILL_COLOR(125, 205, 235, 28);
const sf::Color BUBBLE_OUTLINE_COLOR(195, 235, 250, 125);
}

BubbleBackground::BubbleBackground()
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
}

float BubbleBackground::Random(float minimum, float maximum)
{
    const float t = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
    return minimum + (maximum - minimum) * t;
}

float BubbleBackground::FindWaterTopY(const Level &level)
{
    const int sampleX = std::max(0, level.GetWidth() / 2);
    for (int y = 0; y < level.GetHeight(); y++)
    {
        if (level.GetTile(sampleX, y) != TileType::Surface)
        {
            return static_cast<float>(y) * level.GetTileSize();
        }
    }
    return 0.f;
}

void BubbleBackground::ResetBubble(Bubble &bubble, const sf::View &view, const Level &level)
{
    const sf::Vector2f center = view.getCenter();
    const sf::Vector2f size = view.getSize();
    const float horizontalMargin = size.x * VIEW_MARGIN_FACTOR;
    const float verticalMargin = size.y * VIEW_MARGIN_FACTOR;

    const float left = center.x - size.x * HALF_EXTENT - horizontalMargin;
    const float right = center.x + size.x * HALF_EXTENT + horizontalMargin;

    const float waterTop = FindWaterTopY(level) + SURFACE_MARGIN;
    const float mapBottom = static_cast<float>(level.GetHeight()) * level.GetTileSize();
    const float top = std::max(waterTop, center.y - size.y * HALF_EXTENT - verticalMargin);
    const float bottom = std::max(top, std::min(mapBottom - SURFACE_MARGIN,
                                                center.y + size.y * HALF_EXTENT + verticalMargin));

    bubble.position.x = Random(left, right);
    bubble.position.y = Random(top, bottom);
    bubble.radius = Random(MIN_RADIUS, MAX_RADIUS);
    bubble.speed = Random(MIN_SPEED, MAX_SPEED);
    bubble.sinAmplitude = Random(MIN_SIN_AMPLITUDE, MAX_SIN_AMPLITUDE);
    bubble.phase = Random(0.f, TWO_PI);
}

void BubbleBackground::Update(float deltaTime, const sf::View &view, const Level &level)
{
    if (!m_initialized)
    {
        for (auto &bubble : m_bubbles)
        {
            ResetBubble(bubble, view, level);
        }
        m_initialized = true;
    }

    m_time += deltaTime;
    const sf::Vector2f center = view.getCenter();
    const sf::Vector2f size = view.getSize();
    const float horizontalMargin = size.x * VIEW_MARGIN_FACTOR;
    const float verticalMargin = size.y * VIEW_MARGIN_FACTOR;

    const float left = center.x - size.x * HALF_EXTENT - horizontalMargin;
    const float right = center.x + size.x * HALF_EXTENT + horizontalMargin;
    const float top = std::max(FindWaterTopY(level) + SURFACE_MARGIN,
                               center.y - size.y * HALF_EXTENT - verticalMargin);
    const float bottom = center.y + size.y * HALF_EXTENT + verticalMargin;

    for (auto &bubble : m_bubbles)
    {
        bubble.position.y -= bubble.speed * deltaTime;
        bubble.position.x +=
            std::sin(m_time * SIN_FREQUENCY + bubble.phase) * bubble.sinAmplitude * deltaTime;

        if (bubble.position.y <= top || bubble.position.y > bottom || bubble.position.x < left ||
            bubble.position.x > right)
        {
            ResetBubble(bubble, view, level);
        }
    }
}

void BubbleBackground::Draw(sf::RenderTarget &target, const sf::View &view,
                            const Level &level) const
{
    if (!m_initialized)
    {
        return;
    }

    const sf::Vector2f center = view.getCenter();
    const sf::Vector2f size = view.getSize();
    const float horizontalMargin = size.x * VIEW_MARGIN_FACTOR;
    const float verticalMargin = size.y * VIEW_MARGIN_FACTOR;

    const sf::FloatRect visible(
        {center.x - size.x * HALF_EXTENT - horizontalMargin,
         std::max(FindWaterTopY(level), center.y - size.y * HALF_EXTENT - verticalMargin)},
        {size.x + horizontalMargin * 2.f, size.y + verticalMargin * 2.f});

    sf::CircleShape shape;
    shape.setPointCount(CIRCLE_POINT_COUNT);
    shape.setFillColor(BUBBLE_FILL_COLOR);
    shape.setOutlineColor(BUBBLE_OUTLINE_COLOR);
    shape.setOutlineThickness(OUTLINE_THICKNESS);

    for (const auto &bubble : m_bubbles)
    {
        if (!visible.contains(bubble.position))
        {
            continue;
        }
        const int tileX = static_cast<int>(std::floor(bubble.position.x / level.GetTileSize()));
        const int tileY = static_cast<int>(std::floor(bubble.position.y / level.GetTileSize()));
        if (!IsSwimmableTile(level.GetTile(tileX, tileY)))
        {
            continue;
        }
        shape.setRadius(bubble.radius);
        shape.setOrigin({bubble.radius, bubble.radius});
        shape.setPosition(bubble.position);
        target.draw(shape);
    }
}
