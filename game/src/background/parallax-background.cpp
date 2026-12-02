#include "parallax-background.hpp"
#include "../level/level.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {
    constexpr float LIGHT_RAY_PARALLAX_X = 0.14f;
    constexpr float LIGHT_RAY_PATTERN_W  = 960.f;

    constexpr float SEAWEED_PARALLAX_X   = 0.65f;
    constexpr float SEAWEED_PARALLAX_Y   = 0.65f;
    constexpr float SEAWEED_PATTERN_W    = 680.f;

    constexpr float PARTICLE_PARALLAX_X  = 0.78f;
    constexpr float PARTICLE_PARALLAX_Y  = 0.78f;
    constexpr float PARTICLE_PATTERN_W   = 720.f;

    void AppendQuad(
        sf::VertexArray& va,
        sf::Vector2f p0, sf::Color c0,
        sf::Vector2f p1, sf::Color c1,
        sf::Vector2f p2, sf::Color c2,
        sf::Vector2f p3, sf::Color c3)
    {
        va.append(sf::Vertex{p0, c0});
        va.append(sf::Vertex{p1, c1});
        va.append(sf::Vertex{p2, c2});

        va.append(sf::Vertex{p0, c0});
        va.append(sf::Vertex{p2, c2});
        va.append(sf::Vertex{p3, c3});
    }
}

ParallaxBackground::ParallaxBackground()
{
    // Слой 1: Дальний подводный хребет (движется очень медленно)
    m_ridgeLayers.push_back(RidgeLayer{
        0.18f,
        0.22f,
        520.f,
        1200.f,
        sf::Color(16, 72, 118, 220),
        sf::Color(6, 30, 56, 255),
        {
            {   0.f,  -40.f},
            { 140.f, -155.f},
            { 280.f,  -90.f},
            { 430.f, -210.f},
            { 610.f,  -70.f},
            { 770.f, -175.f},
            { 940.f,  -60.f},
            {1080.f, -130.f},
            {1200.f,  -40.f}
        }
    });

    // Слой 2: Средние рифы и скалы (средняя скорость параллакса)
    m_ridgeLayers.push_back(RidgeLayer{
        0.40f,
        0.42f,
        740.f,
        960.f,
        sf::Color(11, 52, 92, 235),
        sf::Color(4, 20, 40, 255),
        {
            {  0.f,  -30.f},
            {110.f, -130.f},
            {210.f,  -65.f},
            {340.f, -185.f},
            {460.f,  -50.f},
            {590.f, -145.f},
            {720.f,  -80.f},
            {840.f, -150.f},
            {960.f,  -30.f}
        }
    });

    // Слой 3: Ближние силуэты скал (движутся заметно быстрее)
    m_ridgeLayers.push_back(RidgeLayer{
        0.62f,
        0.62f,
        980.f,
        780.f,
        sf::Color(7, 36, 68, 245),
        sf::Color(2, 13, 28, 255),
        {
            {  0.f,  -20.f},
            { 95.f, -110.f},
            {195.f,  -45.f},
            {310.f, -140.f},
            {430.f,  -35.f},
            {550.f, -120.f},
            {665.f,  -55.f},
            {780.f,  -20.f}
        }
    });

    // Водоросли на ближнем фоновом слое
    m_seaweeds = {
        { 45.f, 150.f, 16.f, 0.2f},
        { 72.f, 110.f, 12.f, 1.4f},
        {190.f, 175.f, 18.f, 2.1f},
        {220.f, 125.f, 13.f, 0.9f},
        {360.f, 160.f, 15.f, 3.0f},
        {485.f, 190.f, 20.f, 1.7f},
        {520.f, 130.f, 14.f, 2.8f},
        {625.f, 145.f, 15.f, 0.5f}
    };

    // Мелкие частицы / пузырьки в толще воды
    m_bubbles = {
        { 55.f,  120.f, 2.2f, 16.f, 0.3f},
        {140.f,  340.f, 3.0f, 22.f, 1.2f},
        {235.f,  580.f, 1.8f, 14.f, 2.5f},
        {320.f,  210.f, 2.6f, 19.f, 0.8f},
        {415.f,  460.f, 3.4f, 25.f, 1.9f},
        {510.f,  690.f, 2.0f, 15.f, 3.1f},
        {605.f,  290.f, 2.8f, 21.f, 2.2f},
        {680.f,  520.f, 2.3f, 18.f, 0.6f},
        {185.f,  840.f, 3.1f, 24.f, 1.5f},
        {465.f,  950.f, 2.1f, 17.f, 2.9f}
    };
}

void ParallaxBackground::Update(float deltaTime)
{
    m_time += deltaTime;
}

float ParallaxBackground::FindWaterTopY(const Level& level)
{
    const int sampleX = std::max(0, level.GetWidth() / 2);
    for (int y = 0; y < level.GetHeight(); ++y) {
        if (level.GetTile(sampleX, y) != TileType::Surface) {
            return static_cast<float>(y) * level.GetTileSize();
        }
    }
    return 0.f;
}

void ParallaxBackground::Draw(sf::RenderTarget& target, const sf::View& view, const Level& level) const
{
    const sf::Vector2f camCenter = view.getCenter();
    const sf::Vector2f viewSize  = view.getSize();

    const float viewLeft   = camCenter.x - viewSize.x * 0.5f;
    const float viewRight  = camCenter.x + viewSize.x * 0.5f;
    const float waterTopY  = FindWaterTopY(level);
    const float mapBottomY = static_cast<float>(level.GetHeight()) * level.GetTileSize();

    DrawWaterGradient(target, viewLeft, viewRight, waterTopY, mapBottomY);
    DrawLightRays(target, camCenter, viewLeft, viewRight, waterTopY);

    for (const auto& layer : m_ridgeLayers) {
        DrawRidgeLayer(target, layer, camCenter, viewLeft, viewRight, waterTopY, mapBottomY);
    }

    DrawSeaweedLayer(target, camCenter, viewLeft, viewRight, waterTopY, mapBottomY);
    DrawParticlesLayer(target, camCenter, viewLeft, viewRight, waterTopY, mapBottomY);
}

void ParallaxBackground::DrawWaterGradient(
    sf::RenderTarget& target,
    float viewLeft,
    float viewRight,
    float waterTopY,
    float mapBottomY) const
{
    const float midY = waterTopY + (mapBottomY - waterTopY) * 0.4f;

    const sf::Color topColor(24, 118, 178, 255);
    const sf::Color midColor(9, 58, 108, 255);
    const sf::Color deepColor(2, 16, 36, 255);

    sf::VertexArray gradient(sf::PrimitiveType::Triangles);
    AppendQuad(
        gradient,
        {viewLeft, waterTopY}, topColor,
        {viewRight, waterTopY}, topColor,
        {viewRight, midY}, midColor,
        {viewLeft, midY}, midColor
    );
    AppendQuad(
        gradient,
        {viewLeft, midY}, midColor,
        {viewRight, midY}, midColor,
        {viewRight, mapBottomY}, deepColor,
        {viewLeft, mapBottomY}, deepColor
    );

    target.draw(gradient);
}

void ParallaxBackground::DrawLightRays(
    sf::RenderTarget& target,
    const sf::Vector2f& camCenter,
    float viewLeft,
    float viewRight,
    float waterTopY) const
{
    struct RaySpec
    {
        float x;
        float topWidth;
        float bottomWidth;
        float length;
        float slant;
        float phase;
    };

    static const RaySpec rays[] = {
        { 90.f,  60.f, 150.f, 620.f, 130.f, 0.0f},
        {320.f,  85.f, 210.f, 760.f, 165.f, 1.3f},
        {590.f,  50.f, 135.f, 540.f, 115.f, 2.4f},
        {810.f,  75.f, 190.f, 690.f, 150.f, 3.8f}
    };

    const float originX = camCenter.x * (1.f - LIGHT_RAY_PARALLAX_X);
    const float firstK  = std::floor((viewLeft - originX) / LIGHT_RAY_PATTERN_W) - 1.f;

    sf::VertexArray va(sf::PrimitiveType::Triangles);

    for (float tileX = originX + firstK * LIGHT_RAY_PATTERN_W;
         tileX < viewRight + LIGHT_RAY_PATTERN_W;
         tileX += LIGHT_RAY_PATTERN_W)
    {
        for (const auto& ray : rays) {
            const float sway = std::sin(m_time * 0.65f + ray.phase) * 28.f;
            const std::uint8_t alpha = static_cast<std::uint8_t>(
                26.f + 12.f * (0.5f + 0.5f * std::sin(m_time * 0.9f + ray.phase))
            );

            const sf::Color topCol(170, 235, 255, alpha);
            const sf::Color botCol(170, 235, 255, 0);

            const float x0 = tileX + ray.x;
            const float x1 = x0 + ray.topWidth;
            const float bx0 = x0 + ray.slant + sway;
            const float bx1 = bx0 + ray.bottomWidth;
            const float by  = waterTopY + ray.length;

            AppendQuad(
                va,
                {x0, waterTopY}, topCol,
                {x1, waterTopY}, topCol,
                {bx1, by}, botCol,
                {bx0, by}, botCol
            );
        }
    }

    target.draw(va);
}

void ParallaxBackground::DrawRidgeLayer(
    sf::RenderTarget& target,
    const RidgeLayer& layer,
    const sf::Vector2f& camCenter,
    float viewLeft,
    float viewRight,
    float waterTopY,
    float mapBottomY) const
{
    if (layer.points.size() < 2) {
        return;
    }

    const float originX = camCenter.x * (1.f - layer.parallaxX);
    const float firstK  = std::floor((viewLeft - originX) / layer.patternWidth);
    const float baseY   = waterTopY + layer.depthOffset + (camCenter.y - waterTopY) * (1.f - layer.parallaxY);
    const float fillBottomY = std::max(mapBottomY + 400.f, baseY + 600.f);

    sf::VertexArray va(sf::PrimitiveType::Triangles);

    for (float tileX = originX + firstK * layer.patternWidth;
         tileX < viewRight + layer.patternWidth;
         tileX += layer.patternWidth)
    {
        for (std::size_t i = 0; i + 1 < layer.points.size(); ++i) {
            const float x0 = tileX + layer.points[i].x;
            const float y0 = std::max(waterTopY + 12.f, baseY + layer.points[i].y);
            const float x1 = tileX + layer.points[i + 1].x;
            const float y1 = std::max(waterTopY + 12.f, baseY + layer.points[i + 1].y);

            AppendQuad(
                va,
                {x0, y0}, layer.topColor,
                {x1, y1}, layer.topColor,
                {x1, fillBottomY}, layer.bottomColor,
                {x0, fillBottomY}, layer.bottomColor
            );
        }
    }

    target.draw(va);
}

void ParallaxBackground::DrawSeaweedLayer(
    sf::RenderTarget& target,
    const sf::Vector2f& camCenter,
    float viewLeft,
    float viewRight,
    float waterTopY,
    float mapBottomY) const
{
    const float originX = camCenter.x * (1.f - SEAWEED_PARALLAX_X);
    const float firstK  = std::floor((viewLeft - originX) / SEAWEED_PATTERN_W);
    const float anchorY = waterTopY + 1120.f + (camCenter.y - waterTopY) * (1.f - SEAWEED_PARALLAX_Y);
    const float baseY   = std::min(mapBottomY + 120.f, anchorY);

    constexpr int SEGMENTS = 5;
    const sf::Color baseCol(6, 48, 52, 210);
    const sf::Color tipCol(18, 92, 86, 175);

    sf::VertexArray va(sf::PrimitiveType::Triangles);

    for (float tileX = originX + firstK * SEAWEED_PATTERN_W;
         tileX < viewRight + SEAWEED_PATTERN_W;
         tileX += SEAWEED_PATTERN_W)
    {
        for (const auto& weed : m_seaweeds) {
            const float rootX = tileX + weed.x;
            const float segH  = weed.height / static_cast<float>(SEGMENTS);

            for (int s = 0; s < SEGMENTS; ++s) {
                const float t0 = static_cast<float>(s) / static_cast<float>(SEGMENTS);
                const float t1 = static_cast<float>(s + 1) / static_cast<float>(SEGMENTS);

                const float sway0 = std::sin(m_time * 1.6f + weed.phase + t0 * 2.2f) * 14.f * t0;
                const float sway1 = std::sin(m_time * 1.6f + weed.phase + t1 * 2.2f) * 14.f * t1;

                const float w0 = weed.width * (1.f - 0.65f * t0) * 0.5f;
                const float w1 = weed.width * (1.f - 0.65f * t1) * 0.5f;

                const float y0 = std::max(waterTopY + 8.f, baseY - segH * static_cast<float>(s));
                const float y1 = std::max(waterTopY + 8.f, baseY - segH * static_cast<float>(s + 1));

                auto mixCol = [](sf::Color a, sf::Color b, float t) {
                    return sf::Color(
                        static_cast<std::uint8_t>(a.r + (b.r - a.r) * t),
                        static_cast<std::uint8_t>(a.g + (b.g - a.g) * t),
                        static_cast<std::uint8_t>(a.b + (b.b - a.b) * t),
                        static_cast<std::uint8_t>(a.a + (b.a - a.a) * t)
                    );
                };

                const sf::Color c0 = mixCol(baseCol, tipCol, t0);
                const sf::Color c1 = mixCol(baseCol, tipCol, t1);

                AppendQuad(
                    va,
                    {rootX + sway0 - w0, y0}, c0,
                    {rootX + sway0 + w0, y0}, c0,
                    {rootX + sway1 + w1, y1}, c1,
                    {rootX + sway1 - w1, y1}, c1
                );
            }
        }
    }

    target.draw(va);
}

void ParallaxBackground::DrawParticlesLayer(
    sf::RenderTarget& target,
    const sf::Vector2f& camCenter,
    float viewLeft,
    float viewRight,
    float waterTopY,
    float mapBottomY) const
{
    const float waterHeight = std::max(200.f, mapBottomY - waterTopY);
    const float originX = camCenter.x * (1.f - PARTICLE_PARALLAX_X);
    const float firstK  = std::floor((viewLeft - originX) / PARTICLE_PATTERN_W);
    const float yShift  = (camCenter.y - waterTopY) * (1.f - PARTICLE_PARALLAX_Y);

    sf::CircleShape bubble;
    bubble.setPointCount(10);
    bubble.setFillColor(sf::Color(165, 225, 255, 65));
    bubble.setOutlineThickness(1.f);
    bubble.setOutlineColor(sf::Color(210, 245, 255, 95));

    for (float tileX = originX + firstK * PARTICLE_PATTERN_W;
         tileX < viewRight + PARTICLE_PATTERN_W;
         tileX += PARTICLE_PATTERN_W)
    {
        for (const auto& b : m_bubbles) {
            float relY = std::fmod(b.y - m_time * b.speed, waterHeight);
            if (relY < 0.f) {
                relY += waterHeight;
            }
            const float x = tileX + b.x + std::sin(m_time * 1.2f + b.phase) * 10.f;
            const float y = waterTopY + relY + yShift * 0.25f;

            if (y <= waterTopY + b.radius || y >= mapBottomY) {
                continue;
            }

            bubble.setRadius(b.radius);
            bubble.setOrigin({b.radius, b.radius});
            bubble.setPosition({x, y});
            target.draw(bubble);
        }
    }
}
