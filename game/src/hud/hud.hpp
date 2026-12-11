#pragma once
#include <SFML/Graphics.hpp>
#include "../state-manager/state-manager.hpp"
#include "../player/player.hpp"
#include "../game-process/game-process.hpp"

class HUD
{
public:
    HUD();

    void Update(float deltaTime, float oxygenPercent, GameState state, DeathCause deathCause, bool canShoot, bool isReloading, int ammo, float catchWeight, const LevelSettings& level, float secondsLeft);
    void Draw(sf::RenderWindow& window);
    void UpdateView(float deltaTime, bool underwater, float depthMeters);

private:
    void DrawOverlay(sf::RenderWindow& window);

    sf::Font m_font;
    sf::Text m_oxygenText;
    sf::Text m_depthText;
    sf::Text m_harpoonText;
    sf::Text m_catchWeightText;
    sf::Text m_stateText;
    sf::RectangleShape m_dimOverlay;
    GameState m_currentState;
    DeathCause m_deathCause = DeathCause::None;
    bool m_timedOut = false;
    float m_deathFadeElapsed = 0.f;
    float m_depth = 0.f;

    sf::Shader m_vignette;
    bool  m_vignetteReady = false;
    float m_oxygen = 100.f;
    sf::Clock m_clock;

    sf::Texture        m_maskTexture;
    sf::Sprite         m_maskSprite;
    bool               m_maskLoaded = false;
    sf::RectangleShape m_tint;
    float              m_underwaterMix = 0.f;
};
