#pragma once
#include <SFML/Graphics.hpp>

#include "../game-process/game-process.hpp"
#include "../player/player.hpp"
#include "../state-manager/state-manager.hpp"

class HUD
{
  public:
    HUD();

    void Update(float deltaTime, float oxygenPercent, GameState state, DeathCause deathCause,
                bool canShoot, bool isReloading, int ammo, int harpoonsRemaining, float catchWeight,
                const LevelSettings &level, float secondsLeft);
    void Draw(sf::RenderWindow &window);
    bool ContinueClicked(const sf::Event &event, sf::Vector2u size) const;
    void SetDepartureContext(bool nearBoat, bool hasNextLevel)
    {
        m_nearBoat = nearBoat;
        m_hasNextLevel = hasNextLevel;
    }
    void UpdateView(float deltaTime, bool underwater, float depthMeters);

  private:
    void DrawOverlay(sf::RenderWindow &window);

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
    bool m_nearBoat = false;
    bool m_hasNextLevel = true;
    float m_deathFadeElapsed = 0.f;
    float m_depth = 0.f;

    sf::Shader m_vignette;
    bool m_vignetteReady = false;
    float m_oxygen = 100.f;
    sf::Clock m_clock;

    sf::Texture m_maskTexture;
    sf::Sprite m_maskSprite;
    bool m_maskLoaded = false;
    sf::Texture m_watchTexture;
    sf::Sprite m_watchSprite;
    sf::RectangleShape m_tint;
    float m_underwaterMix = 0.f;
};
