#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

class Level;

class ParallaxBackground
{
public:
    ParallaxBackground();

    void Update(float deltaTime);
    void Draw(sf::RenderTarget& target, const sf::View& view, const Level& level) const;

private:
    struct RidgeLayer
    {
        float parallaxX;
        float parallaxY;
        float depthOffset;
        float patternWidth;
        sf::Color topColor;
        sf::Color bottomColor;
        std::vector<sf::Vector2f> points;
    };

    struct SeaweedSpec
    {
        float x;
        float height;
        float width;
        float phase;
    };

    struct BubbleSpec
    {
        float x;
        float y;
        float radius;
        float speed;
        float phase;
    };

    static float FindWaterTopY(const Level& level);

    void DrawWaterGradient(sf::RenderTarget& target, float viewLeft, float viewRight, float waterTopY, float mapBottomY) const;
    void DrawLightRays(sf::RenderTarget& target, const sf::Vector2f& camCenter, float viewLeft, float viewRight, float waterTopY) const;
    void DrawRidgeLayer(sf::RenderTarget& target, const RidgeLayer& layer, const sf::Vector2f& camCenter, float viewLeft, float viewRight, float waterTopY, float mapBottomY) const;
    void DrawSeaweedLayer(sf::RenderTarget& target, const sf::Vector2f& camCenter, float viewLeft, float viewRight, float waterTopY, float mapBottomY) const;
    void DrawParticlesLayer(sf::RenderTarget& target, const sf::Vector2f& camCenter, float viewLeft, float viewRight, float waterTopY, float mapBottomY) const;

    float m_time = 0.f;
    std::vector<RidgeLayer> m_ridgeLayers;
    std::vector<SeaweedSpec> m_seaweeds;
    std::vector<BubbleSpec> m_bubbles;
};
