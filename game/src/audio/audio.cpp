#include "audio.hpp"

#include <algorithm>
#include <iostream>
#include <string>

#include "../config.hpp"

namespace
{
constexpr const char *SOUNDS_DIR = "../../assets/sounds/";

constexpr float AMBIENT_VOLUME = 55.f;
constexpr float AMBIENT_FADE_SPEED = 3.0f;
constexpr float VODYANOY_NEAR_VOLUME = 68.f;
constexpr float VODYANOY_CHASE_VOLUME = 88.f;
constexpr float VODYANOY_NEAR_RADIUS = 1200.f;
constexpr float VODYANOY_CHASE_RADIUS = 700.f;
constexpr float THREAT_FADE_SPEED = 2.2f;
constexpr float CHASE_FADE_SPEED = 4.5f;
constexpr float LOOP_VOLUME = 70.f;
constexpr float BREATH_VOLUME = 65.f;
constexpr float ONESHOT_VOLUME = 90.f;
constexpr float RELAX_SWIM_ANIM_SPEED = 3.0f;
constexpr float MOVEMENT_AUDIO_SPEED = 0.7f;
constexpr int LOOP_VOLUME_DELAY = 100;

std::string PathTo(const char *name)
{
    return std::string(SOUNDS_DIR) + name;
}

bool IsPaused(const sf::SoundSource &s)
{
    return s.getStatus() == sf::SoundSource::Status::Paused;
}
bool IsStopped(const sf::SoundSource &s)
{
    return s.getStatus() == sf::SoundSource::Status::Stopped;
}
}

void Audio::Load(sf::SoundBuffer &buffer, const char *name)
{
    if (!buffer.loadFromFile(PathTo(name)))
    {
        std::cerr << ConsoleUtf8("Ошибка: не удалось загрузить звук '" + PathTo(name) + "'\n");
    }
}

Audio::Audio()
    : m_loop(m_loopBuffers[0]), m_breath(m_breathBuffer), m_oneShot(m_diveBuffer),
      m_harpoonShot(m_harpoonShotBuffer), m_harpoonReload(m_harpoonReloadBuffer)
{
    if (!m_ambUnderwater.openFromFile(PathTo("amb_underwater.ogg")))
    {
        std::cerr << ConsoleUtf8("Ошибка: не удалось открыть 'amb_underwater.ogg'\n");
    }
    if (!m_ambSurface.openFromFile(PathTo("amb_surface.ogg")))
    {
        std::cerr << ConsoleUtf8("Ошибка: не удалось открыть 'amb_surface.ogg'\n");
    }
    if (!m_vodyanoyNear.openFromFile(PathTo("vodyanoy_near.wav")))
    {
        std::cerr << ConsoleUtf8("Ошибка: не удалось открыть 'vodyanoy_near.wav'\n");
    }
    if (!m_vodyanoyChase.openFromFile(PathTo("vodyanoy_chase.wav")))
    {
        std::cerr << ConsoleUtf8("Ошибка: не удалось открыть 'vodyanoy_chase.wav'\n");
    }
    m_ambUnderwater.setLooping(true);
    m_ambSurface.setLooping(true);
    m_vodyanoyNear.setLooping(true);
    m_vodyanoyChase.setLooping(true);
    m_ambUnderwater.setVolume(0.f);
    m_ambSurface.setVolume(AMBIENT_VOLUME);
    m_vodyanoyNear.setVolume(0.f);
    m_vodyanoyChase.setVolume(0.f);

    Load(m_loopBuffers[static_cast<std::size_t>(Loop::Swim)], "swim_loop.ogg");
    Load(m_loopBuffers[static_cast<std::size_t>(Loop::Hover)], "hover_loop.ogg");
    Load(m_loopBuffers[static_cast<std::size_t>(Loop::Vertical)], "vertical_loop.ogg");
    Load(m_loopBuffers[static_cast<std::size_t>(Loop::Idle)], "idle_loop.ogg");
    Load(m_loopBuffers[static_cast<std::size_t>(Loop::SurfaceSwim)], "surface_swim_loop.ogg");
    Load(m_breathBuffer, "relax_loop.ogg");
    Load(m_diveBuffer, "dive.ogg");
    Load(m_surfaceBuffer, "surface.ogg");
    Load(m_boatStartBuffer, "boat_start.wav");
    Load(m_harpoonShotBuffer, "harpoon_shot.wav");
    Load(m_harpoonReloadBuffer, "harpoon_reload.wav");

    m_loop.setLooping(true);
    m_loop.setVolume(LOOP_VOLUME);
    m_breath.setLooping(true);
    m_breath.setVolume(BREATH_VOLUME);
    m_harpoonShot.setVolume(ONESHOT_VOLUME);
    m_harpoonReload.setVolume(ONESHOT_VOLUME);
}

void Audio::SetLoop(Loop loop, float pitch)
{
    if (loop != m_currentLoop && m_loopVolumeDelayTicks == 0)
    {
        m_loop.stop();
        m_loopVolumeDelayTicks = LOOP_VOLUME_DELAY;
        m_currentLoop = loop;
        if (loop != Loop::None)
        {
            m_loop.setBuffer(m_loopBuffers[static_cast<std::size_t>(loop)]);
            m_loop.play();
        }
    }
    m_loop.setPitch(pitch);
}

void Audio::SetBreathing(bool enabled)
{
    if (enabled && IsStopped(m_breath))
    {
        m_breath.play();
    }
    else if (!enabled && !IsStopped(m_breath))
    {
        m_breath.stop();
    }
}

void Audio::PlayOneShot(const sf::SoundBuffer &buffer, float volume)
{
    m_oneShot.stop();
    m_oneShot.setBuffer(buffer);
    m_oneShot.setVolume(volume);
    m_oneShot.play();
}

void Audio::PauseAll()
{
    m_ambUnderwater.pause();
    m_ambSurface.pause();
    m_vodyanoyNear.pause();
    m_vodyanoyChase.pause();
    m_loop.pause();
    m_breath.pause();
    m_oneShot.pause();
    m_harpoonShot.pause();
    m_harpoonReload.pause();
}

void Audio::ResumeAll()
{
    m_ambUnderwater.play();
    m_ambSurface.play();
    m_vodyanoyNear.play();
    m_vodyanoyChase.play();
    if (IsPaused(m_loop))
    {
        m_loop.play();
    }
    if (IsPaused(m_breath))
    {
        m_breath.play();
    }
    if (IsPaused(m_oneShot))
    {
        m_oneShot.play();
    }
    if (IsPaused(m_harpoonShot))
    {
        m_harpoonShot.play();
    }
    if (IsPaused(m_harpoonReload))
    {
        m_harpoonReload.play();
    }
}

void Audio::UpdateAmbient(float deltaTime, bool underwater)
{
    const float target = underwater ? 1.f : 0.f;
    const float k = std::min(1.f, AMBIENT_FADE_SPEED * deltaTime);
    m_underwaterMix += (target - m_underwaterMix) * k;
    const float threatDuck = 1.f - 0.72f * std::max(m_vodyanoyNearMix, m_vodyanoyChaseMix);
    m_ambUnderwater.setVolume(AMBIENT_VOLUME * m_underwaterMix * threatDuck);
    m_ambSurface.setVolume(AMBIENT_VOLUME * (1.f - m_underwaterMix) * threatDuck);
}

void Audio::UpdateThreat(float deltaTime, const Player &player, bool active)
{
    const bool chasing = active && player.IsVodyanoyChasing();
    float nearTarget = 0.f;
    if (active && !chasing)
    {
        nearTarget = std::clamp((VODYANOY_NEAR_RADIUS - player.GetVodyanoyDistance()) /
                                    (VODYANOY_NEAR_RADIUS - VODYANOY_CHASE_RADIUS),
                                0.f, 1.f);
    }
    const float chaseTarget = chasing ? 1.f : 0.f;
    const float nearK = std::min(1.f, THREAT_FADE_SPEED * deltaTime);
    const float chaseK = std::min(1.f, CHASE_FADE_SPEED * deltaTime);
    m_vodyanoyNearMix += (nearTarget - m_vodyanoyNearMix) * nearK;
    m_vodyanoyChaseMix += (chaseTarget - m_vodyanoyChaseMix) * chaseK;
    m_vodyanoyNear.setVolume(VODYANOY_NEAR_VOLUME * m_vodyanoyNearMix);
    m_vodyanoyChase.setVolume(VODYANOY_CHASE_VOLUME * m_vodyanoyChaseMix);
}

void Audio::Update(float deltaTime, const Player &player, GameState gameState)
{
    if (!m_started)
    {
        m_ambUnderwater.play();
        m_ambSurface.play();
        m_vodyanoyNear.play();
        m_vodyanoyChase.play();
        m_started = true;
    }

    if (m_loopVolumeDelayTicks > 0)
    {
        m_loopVolumeDelayTicks--;
    }

    if (gameState == GameState::Pause)
    {
        if (!m_paused)
        {
            PauseAll();
            m_paused = true;
        }
        return;
    }
    if (m_paused)
    {
        ResumeAll();
        m_paused = false;
    }

    if (gameState != GameState::Play)
    {
        SetLoop(Loop::None, 1.f);
        SetBreathing(false);
        UpdateThreat(deltaTime, player, false);
        UpdateAmbient(deltaTime, gameState != GameState::Menu && m_underwaterMix > 0.5f);
        m_prevState = player.GetState();
        m_prevAmmo = player.GetAmmo();
        m_prevReloading = player.IsReloading();
        return;
    }

    const PlayerState state = player.GetState();
    const diver::Anim anim = player.GetAnim();
    const float animSpeed = player.GetAnimSpeed();
    const int ammo = player.GetAmmo();
    const bool reloading = player.IsReloading();

    if (ammo < m_prevAmmo)
    {
        m_harpoonShot.stop();
        m_harpoonShot.play();
    }
    if (reloading && !m_prevReloading)
    {
        m_harpoonReload.stop();
        m_harpoonReload.play();
    }
    m_prevAmmo = ammo;
    m_prevReloading = reloading;

    if (state == PlayerState::Dive && m_prevState != PlayerState::Dive)
    {
        PlayOneShot(m_diveBuffer, ONESHOT_VOLUME);
    }
    if (state == PlayerState::Surface && m_prevState == PlayerState::UnderWater)
    {
        PlayOneShot(m_surfaceBuffer, ONESHOT_VOLUME);
    }
    m_prevState = state;

    switch (anim)
    {
    case diver::Anim::Swim:
        SetLoop(Loop::Swim, MOVEMENT_AUDIO_SPEED);
        break;
    case diver::Anim::Hover:
        SetLoop(Loop::Hover, 1.f);
        break;
    case diver::Anim::Reload:
        SetLoop(Loop::Hover, 1.f);
        break;
    case diver::Anim::VerticalUp:
        SetLoop(Loop::Vertical, MOVEMENT_AUDIO_SPEED);
        break;
    case diver::Anim::VerticalDown:
        SetLoop(Loop::Vertical, MOVEMENT_AUDIO_SPEED);
        break;
    case diver::Anim::Idle:
        SetLoop(Loop::Idle, 1.f);
        break;
    case diver::Anim::Relax:
        if (animSpeed > 1.f)
        {
            SetLoop(Loop::SurfaceSwim, MOVEMENT_AUDIO_SPEED);
        }
        else
        {
            SetLoop(Loop::None, 1.f);
        }
        break;
    case diver::Anim::Dive:
        SetLoop(Loop::None, 1.f);
        break;
    }

    SetBreathing(state == PlayerState::Relax);
    UpdateThreat(deltaTime, player, true);
    UpdateAmbient(deltaTime, state == PlayerState::UnderWater);
}
