#pragma once
#include <array>
#include <cstddef>

#include <SFML/Audio.hpp>

#include "../player/player.hpp"
#include "../state-manager/state-manager.hpp"

class Audio
{
  public:
    Audio();
    void StartBoat()
    {
        PlayOneShot(m_boatStartBuffer, 90.f);
    }
    void Update(float deltaTime, const Player &player, GameState gameState);

  private:
    enum class Loop
    {
        None,
        Swim,
        Hover,
        Vertical,
        Idle,
        SurfaceSwim,
        Count
    };

    void SetLoop(Loop loop, float pitch);
    void SetBreathing(bool enabled);
    void PlayOneShot(const sf::SoundBuffer &buffer, float volume);
    void PauseAll();
    void ResumeAll();
    void UpdateAmbient(float deltaTime, bool underwater);
    void UpdateThreat(float deltaTime, const Player &player, bool active);

    static void Load(sf::SoundBuffer &buffer, const char *name);

    sf::Music m_ambUnderwater;
    sf::Music m_ambSurface;
    sf::Music m_vodyanoyNear;
    sf::Music m_vodyanoyChase;

    std::array<sf::SoundBuffer, static_cast<std::size_t>(Loop::Count)> m_loopBuffers;
    sf::SoundBuffer m_breathBuffer;
    sf::SoundBuffer m_diveBuffer;
    sf::SoundBuffer m_boatStartBuffer;
    sf::SoundBuffer m_surfaceBuffer;
    sf::SoundBuffer m_harpoonShotBuffer;
    sf::SoundBuffer m_harpoonReloadBuffer;

    sf::Sound m_loop;
    sf::Sound m_breath;
    sf::Sound m_oneShot;
    sf::Sound m_harpoonShot;
    sf::Sound m_harpoonReload;

    int m_loopVolumeDelayTicks = 0;
    Loop m_currentLoop = Loop::None;
    float m_underwaterMix = 0.f;
    float m_vodyanoyNearMix = 0.f;
    float m_vodyanoyChaseMix = 0.f;
    bool m_paused = false;
    bool m_started = false;
    int m_prevAmmo = PLAYER_MAX_AMMO;
    bool m_prevReloading = false;
    PlayerState m_prevState = PlayerState::UnderWater;
};
