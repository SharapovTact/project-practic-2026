#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "level-textures.hpp"

enum class TileType {
    Water = 0,
    Surface = 1,
    Ground = 2,
    Sand = 3,
    Snag = 4,
    Seaweed = 5,
    BoatSurface, Chain, Anchor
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
    explicit Level(const LevelTextures& textures, const std::string& mapFilePath = "../../assets/level/level.txt");

    void Resize(int newWidth, int newHeight);
    void Load(const std::string& mapFilePath);
    void SetTile(int x, int y, TileType type);
    TileType GetTile(int x, int y) const;

    int GetWidth() const { return m_width; }
    int GetHeight() const { return m_height; }
    float GetTileSize() const { return m_tileSize; }
    struct Actor {
        std::string kind;
        sf::Vector2f position;
        std::vector<sf::Vector2f> route;
    };
    const std::vector<Actor>& Actors() const { return m_actors; }
    bool HasActorSection() const { return m_hasActors; }

private:
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;
    void DrawSeaweed(sf::RenderTarget& target, sf::RenderStates states) const;

    bool m_hasActors = false;
    std::vector<Actor> m_actors;

    const LevelTextures& m_textures;

    std::vector<TileType> m_tiles;
    int m_width;
    int m_height;
    float m_tileSize;
};
