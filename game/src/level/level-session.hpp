#pragma once

#include "../player/player.hpp"
#include "level.hpp"
#include "../background/bubble-background.hpp"
#include "../camera/camera.hpp"
#include "../game-process/game-process.hpp"
#include "../hud/hud.hpp"
#include "../audio/audio.hpp"
#include "../entity/world.hpp"

struct LevelSession {
    LevelSession(LevelTextures& textures, const LevelSettings& settings);

    void SpawnEnemies(bool fishOnly = false);

    Level level;
    World world;
    Player& character;
    float secondsLeft;
    Camera camera;
    BubbleBackground bubbleBackground;
    HUD hud;
    Audio audio;

private:
    bool m_actorsSpawned = false;
    LevelTextures& levelTextures;
};
