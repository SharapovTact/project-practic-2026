#include "bubble-background.hpp"
#include "../level/level.hpp"
#include <algorithm>
#include <cmath>

namespace {
    constexpr float VIEW_MARGIN_FACTOR = 0.15f;
    constexpr float SURFACE_MARGIN = 8.f;
}

BubbleBackground::BubbleBackground() = default;

float BubbleBackground::Random(float minimum, float maximum)
{
    m_randomState = m_randomState * 1664525u + 1013904223u;
    const float value = static_cast<float>(m_randomState & 0x00FFFFFFu) / 16777215.f;
    return minimum + (maximum - minimum) * value;
}

float BubbleBackground::FindWaterTopY(const Level& level)
{
    const int sampleX = std::max(0, level.GetWidth() / 2);
    for (int y = 0; y < level.GetHeight(); ++y) {
        if (level.GetTile(sampleX, y) != TileType::Surface) {
            return static_cast<float>(y) * level.GetTileSize();
        }
    }
    return 0.f;
}

void BubbleBackground::ResetBubble(Bubble& bubble, const sf::View& view, const Level& level)
{
    const sf::Vector2f center = view.getCenter();
    const sf::Vector2f size = view.getSize();
    const float horizontalMargin = size.x * VIEW_MARGIN_FACTOR;
    const float verticalMargin = size.y * VIEW_MARGIN_FACTOR;
    const float left = center.x - size.x * 0.5f - horizontalMargin;
    const float right = center.x + size.x * 0.5f + horizontalMargin;
    const float waterTop = FindWaterTopY(level) + SURFACE_MARGIN;
    const float mapBottom = static_cast<float>(level.GetHeight()) * level.GetTileSize();
    const float top = std::max(waterTop, center.y - size.y * 0.5f - verticalMargin);
    const float bottom = std::max(top, std::min(mapBottom - SURFACE_MARGIN, center.y + size.y * 0.5f + verticalMargin));

    bubble.position.x = Random(left, right);
    bubble.position.y = Random(top, bottom);
    bubble.radius = Random(0.75f, 2.5f);
    bubble.speed = Random(18.f, 52.f);
    bubble.sway = Random(5.f, 16.f);
    bubble.phase = Random(0.f, 6.2831853f);
}

void BubbleBackground::Update(float deltaTime, const sf::View& view, const Level& level)
{
    if (!m_initialized) {
        for (auto& bubble : m_bubbles) {
            ResetBubble(bubble, view, level);
        }
        m_initialized = true;
    }

    m_time += deltaTime;
    const sf::Vector2f center = view.getCenter();
    const sf::Vector2f size = view.getSize();
    const float horizontalMargin = size.x * VIEW_MARGIN_FACTOR;
    const float verticalMargin = size.y * VIEW_MARGIN_FACTOR;
    const float left = center.x - size.x * 0.5f - horizontalMargin;
    const float right = center.x + size.x * 0.5f + horizontalMargin;
    const float top = std::max(FindWaterTopY(level) + SURFACE_MARGIN, center.y - size.y * 0.5f - verticalMargin);
    const float bottom = center.y + size.y * 0.5f + verticalMargin;

    for (auto& bubble : m_bubbles) {
        bubble.position.y -= bubble.speed * deltaTime;
        bubble.position.x += std::sin(m_time * 1.4f + bubble.phase) * bubble.sway * deltaTime;
        if (bubble.position.y <= top || bubble.position.y > bottom
            || bubble.position.x < left || bubble.position.x > right) {
            ResetBubble(bubble, view, level);
        }
    }
}

void BubbleBackground::Draw(sf::RenderTarget& target, const sf::View& view, const Level& level) const
{
    if (!m_initialized) {
        return;
    }

    const sf::Vector2f center = view.getCenter();
    const sf::Vector2f size = view.getSize();
    const float horizontalMargin = size.x * VIEW_MARGIN_FACTOR;
    const float verticalMargin = size.y * VIEW_MARGIN_FACTOR;
    const sf::FloatRect visible(
        {center.x - size.x * 0.5f - horizontalMargin,
         std::max(FindWaterTopY(level), center.y - size.y * 0.5f - verticalMargin)},
        {size.x + horizontalMargin * 2.f, size.y + verticalMargin * 2.f}
    );

    sf::CircleShape shape;
    shape.setPointCount(14);
    shape.setFillColor(sf::Color(125, 205, 235, 28));
    shape.setOutlineColor(sf::Color(195, 235, 250, 125));
    shape.setOutlineThickness(1.f);

    for (const auto& bubble : m_bubbles) {
        if (!visible.contains(bubble.position)) {
            continue;
        }
        const int tileX = static_cast<int>(std::floor(bubble.position.x / level.GetTileSize()));
        const int tileY = static_cast<int>(std::floor(bubble.position.y / level.GetTileSize()));
        if (level.GetTile(tileX, tileY) != TileType::Water) {
            continue;
        }
        shape.setRadius(bubble.radius);
        shape.setOrigin({bubble.radius, bubble.radius});
        shape.setPosition(bubble.position);
        target.draw(shape);
    }
}
