#pragma once
#include <optional>
#include <string>
#include <vector>

#include <SFML/Graphics.hpp>

#include "level-textures.hpp"

enum class TileType
{
    Water = 0,
    Surface = 1,
    Ground = 2,
    Sand = 3,
    Snag = 4,
    Seaweed = 5,
    BoatSurface,
    Chain,
    Anchor
};

inline bool IsSolidTile(TileType type)
{
    return type == TileType::Ground || type == TileType::Sand || type == TileType::Snag;
}

inline bool IsSwimmableTile(TileType type)
{
    return type == TileType::Water || type == TileType::Seaweed;
}

class Level : public sf::Drawable
{
  public:
    explicit Level(const LevelTextures &textures,
                   const std::string &mapFilePath = "../../assets/level/level.txt");

    void Resize(int newWidth, int newHeight);
    void Load(const std::string &mapFilePath);
    void SetTile(int x, int y, TileType type);
    TileType GetTile(int x, int y) const;
    std::optional<sf::Vector2i> BoatNear(sf::Vector2f position) const;
    void StartBoat(sf::Vector2i tile)
    {
        m_startingBoat = tile;
        m_boatTime = 0.f;
    }
    bool UpdateBoat(float deltaTime);

    int GetWidth() const
    {
        return m_width;
    }
    int GetHeight() const
    {
        return m_height;
    }
    float GetTileSize() const
    {
        return m_tileSize;
    }
    struct Actor
    {
        std::string kind;
        sf::Vector2f position;
        std::vector<sf::Vector2f> route;
    };
    const std::vector<Actor> &Actors() const
    {
        return m_actors;
    }
    float TileSize() const
    {
        return m_tileSize;
    }
    bool HasActorSection() const
    {
        return m_hasActors;
    }

  private:
    void draw(sf::RenderTarget &target, sf::RenderStates states) const override;
    void DrawSeaweed(sf::RenderTarget &target, sf::RenderStates states) const;

    bool m_hasActors = false;
    std::optional<sf::Vector2i> m_startingBoat;
    float m_boatTime = 0.f;
    std::vector<Actor> m_actors;

    const LevelTextures &m_textures;

    std::vector<TileType> m_tiles;
    int m_width;
    int m_height;
    float m_tileSize;
};
