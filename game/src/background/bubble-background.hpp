#pragma once
#include <SFML/Graphics.hpp>
#include <array>
#include <cstdint>

class Level;

class BubbleBackground
{
public:
    BubbleBackground();
    void Update(float deltaTime, const sf::View& view, const Level& level);
    void Draw(sf::RenderTarget& target, const sf::View& view, const Level& level) const;

private:
    struct Bubble
    {
        sf::Vector2f position;
        float radius;
        float speed;
        float sway;
        float phase;
    };

    float Random(float minimum, float maximum);
    void ResetBubble(Bubble& bubble, const sf::View& view, const Level& level);
    static float FindWaterTopY(const Level& level);

    std::array<Bubble, 45> m_bubbles{};
    std::uint32_t m_randomState = 0x6D2B79F5u;
    float m_time = 0.f;
    bool m_initialized = false;
};
