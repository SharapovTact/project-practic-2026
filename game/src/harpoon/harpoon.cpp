#include "harpoon.hpp"

#include <cmath>
#include <stdexcept>

#include "../config.hpp"
#include "../level/level.hpp"

namespace
{
constexpr const char *TEXTURE_PATH = "../../assets/player/diver_sheet.png";

constexpr sf::IntRect HARPOON_RECT({1058, 56}, {58, 14});
}

const sf::Texture &Harpoon::GetTexture()
{
    static sf::Texture texture;
    static bool loaded = false;

    if (!loaded)
    {
        if (!texture.loadFromFile(TEXTURE_PATH))
        {
            throw std::runtime_error("Failed to load harpoon spritesheet");
        }
        texture.setSmooth(false);
        loaded = true;
    }
    return texture;
}

Harpoon::Harpoon(sf::Vector2f position, sf::Vector2f direction)
    : m_sprite(GetTexture(), HARPOON_RECT)
{
    const float len = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (len > 0.0001f)
    {
        m_direction = {direction.x / len, direction.y / len};
    }
    else
    {
        m_direction = {1.f, 0.f};
    }

    setPosition(position);
    m_previousPosition = position;
    setRotation(sf::radians(std::atan2(m_direction.y, m_direction.x)));

    const sf::Vector2f spriteSize(HARPOON_RECT.size);
    m_sprite.setOrigin({spriteSize.x / 2.f, spriteSize.y / 2.f});
    m_tipOffset = spriteSize.x / 2.f;
    m_localHitbox = {{-spriteSize.x / 2.f, -spriteSize.y / 2.f}, spriteSize};
}

sf::FloatRect Harpoon::GetHitbox() const
{
    return getTransform().transformRect(m_localHitbox);
}

void Harpoon::Update(float deltaTime, const Level &level)
{
    m_previousPosition = getPosition();
    const float stepDist = PLAYER_HARPOON_SPEED * deltaTime;
    move(m_direction * stepDist);
    m_traveledDistance += stepDist;

    if (m_traveledDistance >= PLAYER_HARPOON_MAX_DISTANCE)
    {
        Kill();
        return;
    }

    const sf::Vector2f tipWorldPos = getPosition() + m_direction * m_tipOffset;
    const int tileX = static_cast<int>(std::floor(tipWorldPos.x / level.GetTileSize()));
    const int tileY = static_cast<int>(std::floor(tipWorldPos.y / level.GetTileSize()));
    const TileType tile = level.GetTile(tileX, tileY);

    if (IsSolidTile(tile) || tile == TileType::Surface)
    {
        Kill();
    }
}

void Harpoon::draw(sf::RenderTarget &target, sf::RenderStates states) const
{
    states.transform *= getTransform();
    target.draw(m_sprite, states);
}
