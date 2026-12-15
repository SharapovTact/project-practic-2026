#include "level-textures.hpp"
#include "../config.hpp"
#include <iostream>
#include <string>

namespace {
    const std::string TEXTURES_DIR = "../../assets/level/";

    bool LoadRequired(sf::Texture& texture, const std::string& fileName)
    {
        const std::string path = TEXTURES_DIR + fileName;
        if (!texture.loadFromFile(path)) {
            std::cerr << ConsoleUtf8("Ошибка: не удалось загрузить текстуру '" + path + "'\n");
            return false;
        }
        return true;
    }
}

bool LevelTextures::Load()
{
    if (m_loaded) {
        return true;
    }

    bool ok = true;
    ok = LoadRequired(m_surface, "surface.png") && ok;
    ok = LoadRequired(m_water,   "water.png") && ok;
    ok = LoadRequired(m_ground,  "ground.png") && ok;
    ok = LoadRequired(m_sand,    "sand.png") && ok;
    ok = LoadRequired(m_snag,    "snag.png") && ok;
    ok = LoadRequired(m_seaweed, "seaweed.png") && ok;
    ok = LoadRequired(m_boat, "boat_anchor.png") && ok;
    ok = LoadRequired(m_boatStart, "boat_start.png") && ok;

    m_loaded = ok;
    return m_loaded;
}
