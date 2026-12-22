#include <algorithm>
#include <filesystem>
#include <optional>

#include <SFML/Graphics.hpp>

#include "src/config.hpp"
#include "src/game-process/game-process.hpp"
#include "src/level/level-session.hpp"
#include "src/level/level-textures.hpp"
#include "src/menu/main-menu.hpp"
#include "src/player/player.hpp"
#include "src/state-manager/state-manager.hpp"

LevelTextures levelTextures;
MainMenu mainMenu(levelTextures);
GameProcess gameProcess;
bool debugDraw = false;

void StartLevel(std::optional<LevelSession> &session)
{
    session.emplace(levelTextures, gameProcess.CurrentLevel());
}

void Reset(std::optional<LevelSession> &session)
{
    gameProcess.Reset();
    StartLevel(session);
    StateManager::SetGameState(GameState::Menu);
}

CameraLook GetCameraLook(const Player &player)
{
    const PlayerState state = player.GetState();
    const diver::Anim anim = player.GetAnim();

    if (state == PlayerState::Relax || state == PlayerState::Dive ||
        anim == diver::Anim::VerticalDown)
    {
        return CameraLook::Down;
    }
    if (anim == diver::Anim::VerticalUp)
    {
        return CameraLook::Up;
    }
    return CameraLook::Center;
}

int main()
{
    GameProcess::DiscoverLevels("../../assets/level");
    if (!std::filesystem::exists("../../assets/level"))
    {
        return 1;
    }
    sf::Vector2u windowSize(static_cast<unsigned int>(SCREEN_WIDTH),
                            static_cast<unsigned int>(SCREEN_HEIGHT));

    sf::RenderWindow window(sf::VideoMode(windowSize), "SFML Test");
    window.setKeyRepeatEnabled(false);
    std::optional<LevelSession> session;
    Reset(session);
    sf::Clock clock;

    while (window.isOpen())
    {
        float deltaTime = clock.restart().asSeconds();

        while (const std::optional<sf::Event> event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
            if (StateManager::GetGameState() == GameState::Menu)
            {
                if (mainMenu.HandleEvent(*event, window))
                {
                    StateManager::SetGameState(GameState::Play);
                }
            }
            if (StateManager::GetGameState() == GameState::LevelComplete &&
                session->hud.ContinueClicked(*event, window.getSize()))
            {
                if (gameProcess.AdvanceLevel())
                {
                    StartLevel(session);
                    StateManager::SetGameState(GameState::Play);
                    clock.restart();
                    deltaTime = 0.f;
                }
                else
                {
                    StateManager::SetGameState(GameState::Win);
                }
            }
            if (const auto *keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                if (keyPressed->scancode == sf::Keyboard::Scancode::E &&
                    StateManager::GetGameState() == GameState::Play &&
                    session->world.GetCatchWeight() >= gameProcess.CurrentLevel().requiredCatchKg)
                {
                    if (const auto boat = session->level.BoatNear(session->character.getPosition()))
                    {
                        session->level.StartBoat(*boat);
                        session->audio.StartBoat();
                        StateManager::SetGameState(GameState::BoatStarting);
                        clock.restart();
                        deltaTime = 0.f;
                    }
                }
                if (keyPressed->code == sf::Keyboard::Key::Escape)
                {
                    const GameState gameState = StateManager::GetGameState();
                    if (gameState == GameState::Play)
                    {
                        StateManager::SetGameState(GameState::Pause);
                    }
                    else if (gameState == GameState::Pause)
                    {
                        StateManager::SetGameState(GameState::Play);
                    }
                    if (gameState == GameState::GameOver || gameState == GameState::Win)
                    {
                        Reset(session);
                        clock.restart();
                    }
                }
            }
        }
        const GameState state = StateManager::GetGameState();
        if (state == GameState::Menu)
        {
            mainMenu.Update(window);
        }
        else if (state == GameState::BoatStarting)
        {
            if (session->level.UpdateBoat(deltaTime))
            {
                StateManager::SetGameState(GameState::LevelComplete);
            }
        }
        else if (state == GameState::Play)
        {
            const sf::Vector2f mouseWorld =
                window.mapPixelToCoords(sf::Mouse::getPosition(window), session->camera.GetView());
            session->character.SetAimWorldX(mouseWorld.x);
            const float playTime = std::min(session->secondsLeft, deltaTime);
            session->world.Update(playTime, session->level);
            session->secondsLeft -= playTime;
            if (StateManager::GetGameState() == GameState::Play)
            {
                if (session->secondsLeft <= 0.f)
                {
                    StateManager::SetGameState(GameState::GameOver);
                }
                else if (!session->world.HasVictoryTargets())
                {
                    session->SpawnEnemies(true);
                }
            }
            const PlayerState playerState = session->character.GetState();
            session->hud.UpdateView(deltaTime,
                                    playerState == PlayerState::UnderWater ||
                                        playerState == PlayerState::Dive ||
                                        playerState == PlayerState::Relax,
                                    session->character.GetDepth(session->level));
            session->camera.Update(deltaTime, session->character.getPosition(), session->level,
                                   GetCameraLook(session->character));
            session->bubbleBackground.Update(deltaTime, session->camera.GetView(), session->level);
        }
        const auto &character = session->character;
        session->audio.Update(deltaTime, character, StateManager::GetGameState());
        session->hud.SetDepartureContext(
            session->level.BoatNear(character.getPosition()).has_value(),
            gameProcess.HasNextLevel());
        session->hud.Update(deltaTime, Player::GetOxygen(), StateManager::GetGameState(),
                            character.GetDeathCause(), character.CanShoot(),
                            character.IsReloading(), character.GetAmmo(),
                            character.GetHarpoonsRemaining(), session->world.GetCatchWeight(),
                            gameProcess.CurrentLevel(), session->secondsLeft);

        window.clear(BACKGROUND_COLOR);

        if (StateManager::GetGameState() == GameState::Menu)
        {
            mainMenu.Draw(window);
        }
        else
        {
            window.setView(session->camera.GetView());

            window.draw(session->level);
            session->bubbleBackground.Draw(window, session->camera.GetView(), session->level);
            window.draw(session->world);
            if (debugDraw)
            {
                character.DrawDebug(window);
            }
            session->hud.Draw(window);
        }

        window.display();
    }

    return 0;
}
