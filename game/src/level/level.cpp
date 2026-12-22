#include "level.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "../config.hpp"

Level::Level(const LevelTextures &textures, const std::string &mapFilePath)
    : m_textures(textures), m_width(0), m_height(0), m_tileSize(64.f)
{
    Load(mapFilePath);
}

void Level::Load(const std::string &mapFilePath)
{
    m_startingBoat.reset();
    m_actors.clear();
    m_hasActors = false;
    bool settingsSection = false;
    std::vector<std::string> levelDesign;
    std::ifstream mapFile(mapFilePath);

    if (mapFile.is_open())
    {
        std::string line;
        while (std::getline(mapFile, line))
        {
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }
            if (line.empty())
            {
                continue;
            }
            if (line == "[settings]")
            {
                settingsSection = true;
                m_hasActors = false;
                continue;
            }
            if (line == "[enemies]" || line == "[actors]")
            {
                m_hasActors = true;
                settingsSection = false;
                continue;
            }
            if (line.size() > 2 && line.front() == '[' && line.back() == ']')
            {
                settingsSection = false;
                m_hasActors = false;
                continue;
            }
            if (settingsSection)
            {
                continue;
            }
            if (m_hasActors)
            {
                std::istringstream input(line);
                Actor actor;
                input >> actor.kind;
                if (actor.kind != "player" && actor.kind != "perch" && actor.kind != "pike" &&
                    actor.kind != "crucian_carp" && actor.kind != "vodyanoy")
                {
                    continue;
                }
                int x, y;
                std::vector<sf::Vector2f> points;
                while (input >> std::ws && !input.eof())
                {
                    if (!(input >> x >> y) || y < 0 || y >= static_cast<int>(levelDesign.size()) ||
                        x < 0 || x >= static_cast<int>(levelDesign.front().size()))
                    {
                        points.clear();
                        break;
                    }
                    points.push_back({(x + .5f) * m_tileSize, (y + .5f) * m_tileSize});
                }
                if (points.empty())
                {
                    continue;
                }
                actor.position = points.front();
                actor.route.assign(points.begin() + 1, points.end());
                m_actors.push_back(std::move(actor));
            }
            else
            {
                levelDesign.push_back(line);
            }
        }
        mapFile.close();
    }
    else
    {
        std::cerr << ConsoleUtf8("Ошибка: не удалось загрузить карту уровня: " + mapFilePath +
                                 "\n");
        levelDesign = {"GGGG", "~~~~", "####"};
    }

    int mapHeight = static_cast<int>(levelDesign.size());
    int mapWidth = (mapHeight > 0) ? static_cast<int>(levelDesign[0].size()) : 0;

    Resize(mapWidth, mapHeight);

    for (int y = 0; y < m_height; y++)
    {
        int currentLineWidth = static_cast<int>(levelDesign[y].size());

        for (int x = 0; x < m_width; x++)
        {
            char tileChar = (x < currentLineWidth) ? levelDesign[y][x] : '~';

            if (tileChar == '#')
            {
                SetTile(x, y, TileType::Surface);
            }
            else if (tileChar == 'B')
            {
                SetTile(x, y, TileType::BoatSurface);
            }
            else if (tileChar == 'C')
            {
                SetTile(x, y, TileType::Chain);
            }
            else if (tileChar == 'A')
            {
                SetTile(x, y, TileType::Anchor);
            }
            else if (tileChar == '~')
            {
                SetTile(x, y, TileType::Water);
            }
            else if (tileChar == 'G')
            {
                SetTile(x, y, TileType::Ground);
            }
            else if (tileChar == 'S')
            {
                SetTile(x, y, TileType::Sand);
            }
            else if (tileChar == 'K')
            {
                SetTile(x, y, TileType::Snag);
            }
            else if (tileChar == 'w')
            {
                SetTile(x, y, TileType::Seaweed);
            }
            else
            {
                SetTile(x, y, TileType::Water);
            }
        }
    }
}

void Level::Resize(int newWidth, int newHeight)
{
    if (newWidth == m_width && newHeight == m_height)
    {
        return;
    }
    std::vector<TileType> newTiles(newWidth * newHeight, TileType::Water);
    int copyWidth = std::min(m_width, newWidth);
    int copyHeight = std::min(m_height, newHeight);
    for (int y = 0; y < copyHeight; y++)
    {
        for (int x = 0; x < copyWidth; x++)
        {
            newTiles[y * newWidth + x] = m_tiles[y * m_width + x];
        }
    }
    m_tiles = std::move(newTiles);
    m_width = newWidth;
    m_height = newHeight;
}

void Level::SetTile(int x, int y, TileType type)
{
    if (x >= 0 && x < m_width && y >= 0 && y < m_height)
    {
        m_tiles[y * m_width + x] = type;
    }
}

TileType Level::GetTile(int x, int y) const
{
    if (x >= 0 && x < m_width && y >= 0 && y < m_height)
    {
        const auto tile = m_tiles[y * m_width + x];
        if (tile == TileType::Chain || tile == TileType::Anchor)
        {
            return TileType::Water;
        }
        return tile == TileType::BoatSurface ? TileType::Surface : tile;
    }
    return TileType::Ground;
}

namespace
{
constexpr int BOAT_FRAMES = 16;
constexpr float BOAT_FPS = 8.f;
}

std::optional<sf::Vector2i> Level::BoatNear(sf::Vector2f position) const
{
    const int px = static_cast<int>(position.x / m_tileSize);
    const int py = static_cast<int>(position.y / m_tileSize);
    for (int y = std::max(0, py - 2); y <= std::min(m_height - 1, py + 1); ++y)
    {
        for (int x = std::max(0, px - 2); x <= std::min(m_width - 1, px + 2); ++x)
        {
            const sf::FloatRect boardingArea({(x - 1) * m_tileSize, y * m_tileSize},
                                             {3 * m_tileSize, 2.5f * m_tileSize});
            if (m_tiles[y * m_width + x] == TileType::BoatSurface &&
                boardingArea.contains(position))
            {
                return sf::Vector2i{x, y};
            }
        }
    }
    return std::nullopt;
}

bool Level::UpdateBoat(float deltaTime)
{
    m_boatTime += deltaTime;
    return m_boatTime >= BOAT_FRAMES / BOAT_FPS;
}

void Level::draw(sf::RenderTarget &target, sf::RenderStates states) const
{
    if (!m_textures.IsLoaded())
    {
        return;
    }

    sf::Sprite tileSprite(m_textures.Surface());

    for (int y = 0; y < m_height; y++)
    {
        for (int x = 0; x < m_width; x++)
        {
            TileType type = GetTile(x, y);

            if (type == TileType::Surface)
            {
                tileSprite.setTexture(m_textures.Surface());
                tileSprite.setColor(sf::Color(255, 255, 255, 255));
            }
            else if (type == TileType::Ground)
            {
                tileSprite.setTexture(m_textures.Ground());
                tileSprite.setColor(sf::Color(255, 255, 255, 255));
            }
            else if (type == TileType::Sand)
            {
                tileSprite.setTexture(m_textures.Sand());
                tileSprite.setColor(sf::Color(255, 255, 255, 255));
            }
            else if (type == TileType::Snag)
            {
                tileSprite.setTexture(m_textures.Snag());
                tileSprite.setColor(sf::Color(255, 255, 255, 255));
            }
            else
            {
                tileSprite.setTexture(m_textures.Water());
                tileSprite.setColor(sf::Color(255, 255, 255, 150));
            }

            tileSprite.setPosition({x * m_tileSize, y * m_tileSize});
            sf::Vector2u texSize = tileSprite.getTexture().getSize();
            tileSprite.setTextureRect({{0, 0}, sf::Vector2i(texSize)});
            if (type == TileType::Snag)
            {
                const bool left = GetTile(x - 1, y) == type, right = GetTile(x + 1, y) == type;
                const bool up = GetTile(x, y - 1) == type, down = GetTile(x, y + 1) == type;
                int row = 2, col = 0;
                if (left || right)
                {
                    row = 0;
                    col = left ? (right ? 1 : 2) : 0;
                }
                else if (up || down)
                {
                    row = 1;
                    col = up ? (down ? 1 : 2) : 0;
                }
                tileSprite.setTextureRect({{col * 32, row * 32}, {32, 32}});
                texSize = {32, 32};
            }
            tileSprite.setScale({m_tileSize / static_cast<float>(texSize.x),
                                 m_tileSize / static_cast<float>(texSize.y)});

            target.draw(tileSprite, states);
        }
    }
    DrawSeaweed(target, states);
    sf::Sprite boat(m_textures.Boat());
    const float unit = m_tileSize / 96.f;
    boat.setScale({unit, unit});
    for (int y = 0; y < m_height; ++y)
    {
        for (int x = 0; x < m_width; ++x)
        {
            const auto tile = m_tiles[y * m_width + x];
            if (tile == TileType::BoatSurface)
            {
                if (m_startingBoat == sf::Vector2i{x, y})
                {
                    const int frame =
                        std::min(BOAT_FRAMES - 1, static_cast<int>(m_boatTime * BOAT_FPS));
                    sf::Sprite starting(m_textures.BoatStart(),
                                        {{frame % 4 * 320, frame / 4 * 160}, {320, 160}});
                    starting.setScale({unit, unit});
                    starting.setPosition(
                        {(x - 1) * m_tileSize - 16 * unit, (y + 1) * m_tileSize - 128 * unit});
                    target.draw(starting, states);
                    continue;
                }
                boat.setTextureRect({{0, 0}, {288, 96}});
                boat.setPosition({(x - 1) * m_tileSize, (y + 1) * m_tileSize - 72 * unit});
            }
            else if (tile == TileType::Chain || tile == TileType::Anchor)
            {
                boat.setTextureRect({{tile == TileType::Chain ? 0 : 288, 96}, {96, 96}});
                boat.setPosition({x * m_tileSize, y * m_tileSize});
            }
            else
            {
                continue;
            }
            target.draw(boat, states);
        }
    }
}

void Level::DrawSeaweed(sf::RenderTarget &target, sf::RenderStates states) const
{
    static const sf::Clock clock;
    constexpr int FRAME_W = 96;
    constexpr int FRAME_H = 192;
    constexpr int FRAMES = 4;
    constexpr float FPS = 5.f;

    const sf::Texture &texture = m_textures.Seaweed();
    sf::Sprite sprite(texture);
    sprite.setScale({m_tileSize / FRAME_W, m_tileSize / FRAME_W});
    const float time = clock.getElapsedTime().asSeconds();

    for (int y = 0; y < m_height; y++)
    {
        for (int x = 0; x < m_width; x++)
        {
            if (GetTile(x, y) != TileType::Seaweed)
            {
                continue;
            }
            const int frame = (static_cast<int>(time * FPS) + x * 3 + y) % FRAMES;
            sprite.setTextureRect(sf::IntRect({frame * FRAME_W, 0}, {FRAME_W, FRAME_H}));
            sprite.setPosition({x * m_tileSize, (y - 1) * m_tileSize});
            target.draw(sprite, states);
        }
    }
}
