#pragma once
#include <array>
#include <cstddef>

#include <SFML/Graphics.hpp>

class Level;

class BubbleBackground
{
  public:
    BubbleBackground();
    void Update(float deltaTime, const sf::View &view, const Level &level);
    void Draw(sf::RenderTarget &target, const sf::View &view, const Level &level) const;

  private:
    static constexpr std::size_t BUBBLE_COUNT = 45;

    struct Bubble
    {
        sf::Vector2f position;
        float radius = 0.f;
        float speed = 0.f;
        float sinAmplitude = 0.f;
        float phase = 0.f;
    };

    static float Random(float minimum, float maximum);
    void ResetBubble(Bubble &bubble, const sf::View &view, const Level &level);
    static float FindWaterTopY(const Level &level);

    std::array<Bubble, BUBBLE_COUNT> m_bubbles{};
    float m_time = 0.f;
    bool m_initialized = false;
};