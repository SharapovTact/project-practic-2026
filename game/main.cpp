#include <SFML/Graphics.hpp>
#include "src/player/player.hpp"
#include "src/level/level.hpp"
#include "src/background/bubble-background.hpp"
#include "src/camera/camera.hpp"
#include "src/config.hpp"
#include "src/game-process/game-process.hpp"
#include "src/state-manager/state-manager.hpp"
#include "src/hud/hud.hpp"
#include "src/level/level-textures.hpp"
#include "src/menu/main-menu.hpp"
#include "src/audio/audio.hpp"
#include "src/entity/world.hpp"
#include "src/enemy/fish/perch.hpp"
#include "src/enemy/fish/pike.hpp"
#include "src/enemy/fish/crucian-carp.hpp"
#include "src/enemy/vodyanoy/vodyanoy.hpp"
#include <vector>
#include <algorithm>
#include <optional>

constexpr sf::Vector2f START_POS = {800.f, 700.f};

LevelTextures levelTextures;
MainMenu mainMenu(levelTextures);
GameProcess gameProcess;

struct LevelSession {
    explicit LevelSession(const LevelSettings& settings)
        : level(levelTextures, std::string("../../assets/level/") + settings.fileName),
          character(world.Spawn<Player>(world)), secondsLeft(settings.timeLimitSeconds) {}

    void SpawnEnemies(bool fishOnly = false);

    Level level;
    World world;
    Player& character;
    float secondsLeft;
    Camera camera;
    BubbleBackground bubbleBackground;
    HUD hud;
    Audio audio;
};

bool debugDraw = false;

void LevelSession::SpawnEnemies(bool fishOnly) {
    const auto placeFish = [this, fishOnly](Fish& fish, sf::Vector2f home) {
        fish.SetHome(home);
        if (!fishOnly) world.Spawn<FishHome>(home, levelTextures.Seaweed());
    };
    if (level.HasActorSection()) {
        for (const auto& actor : level.Actors()) {
            auto route = actor.route;
            if (actor.kind == "player") {
                if (!fishOnly) character.Reset(actor.position);
            } else if (actor.kind == "vodyanoy") {
                if (fishOnly) continue;
                auto& enemy = world.Spawn<Vodyanoy>(character, actor.position, 192.f);
                if (!route.empty()) {
                    route.push_back(actor.position);
                    enemy.SetPatrolRoute(std::move(route));
                }
            } else {
                route.insert(route.begin(), actor.position);
                const auto home = route.back();
                Fish* fish;
                if (actor.kind == "crucian_carp") {
                    fish = &world.Spawn<CrucianCarp>(character, home.x, actor.position, 128.f, 1.f, route);
                } else if (actor.kind == "pike") {
                    fish = &world.Spawn<Pike>(character, home.x, actor.position, 128.f, 1.f, route);
                } else {
                    fish = &world.Spawn<Perch>(character, home.x, actor.position, 128.f, 1.f, route);
                }
                placeFish(*fish, actor.route.empty() ? fish->FindGroundHome(level) : home);
            }
        }
        return;
    }
    const std::vector<sf::Vector2f> firstEscapeRoute = {
        {1300.f, 930.f}, {1200.f, 1100.f}, {1100.f, 1450.f}, {1350.f, 0.f}
    };
    const std::vector<sf::Vector2f> secondEscapeRoute = {
        {2200.f, 1500.f}, {2050.f, 1650.f}, {2150.f, 1900.f}, {2300.f, 0.f}
    };
    const std::vector<sf::Vector2f> thirdEscapeRoute = {
        {1500.f, 2010.f}, {1700.f, 2100.f}, {1800.f, 2350.f}, {1600.f, 0.f}
    };

    auto& first = world.Spawn<Perch>(character, 1350.f, sf::Vector2f{1300.f, 930.f}, 300.f, 0.9f, firstEscapeRoute);
    auto& second = world.Spawn<Perch>(character, 2300.f, sf::Vector2f{2200.f, 1500.f}, 400.f, 1.2f, secondEscapeRoute);
    auto& third = world.Spawn<Perch>(character, 1600.f, sf::Vector2f{1500.f, 2010.f}, 450.f, 1.5f, thirdEscapeRoute);
    placeFish(first, first.FindGroundHome(level));
    placeFish(second, second.FindGroundHome(level));
    placeFish(third, third.FindGroundHome(level));
    const std::vector<sf::Vector2f> pikeEscapeRoute = {
        {1850.f, 1250.f}, {1750.f, 1450.f}, {1850.f, 1750.f}, {1950.f, 0.f}
    };
    auto& pike = world.Spawn<Pike>(character, 1950.f, sf::Vector2f{1850.f, 1250.f}, 260.f, 1.f, pikeEscapeRoute);
    placeFish(pike, pike.FindGroundHome(level));
    if (!fishOnly) world.Spawn<Vodyanoy>(character, sf::Vector2f{3100.f, 1500.f}, 450.f);
}

void StartLevel(std::optional<LevelSession>& session) {
    auto& current = session.emplace(gameProcess.CurrentLevel());
    current.character.Reset(START_POS);
    current.SpawnEnemies();
    current.world.ActivatePending();
    current.camera.Update(0.f, current.character.getPosition(), current.level, CameraLook::Center);
}

void Reset(std::optional<LevelSession>& session) {
    gameProcess.Reset();
    StartLevel(session);
    StateManager::SetGameState(GameState::Menu);
}

CameraLook GetCameraLook(const Player& player)
{
    const PlayerState state = player.GetState();
    const diver::Anim anim = player.GetAnim();

    if (state == PlayerState::Relax || state == PlayerState::Dive || anim == diver::Anim::VerticalDown) {
        return CameraLook::Down;
    }
    if (anim == diver::Anim::VerticalUp) {
        return CameraLook::Up;
    }
    return CameraLook::Center;
}

int main()
{
    sf::Vector2u windowSize(
        static_cast<unsigned int>(SCREEN_WIDTH),
        static_cast<unsigned int>(SCREEN_HEIGHT)
    );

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
            if (StateManager::GetGameState() == GameState::Menu) {
                if (mainMenu.HandleEvent(*event, window)) {
                    StateManager::SetGameState(GameState::Play);
                }
            }
            if (StateManager::GetGameState() == GameState::LevelComplete && session->hud.ContinueClicked(*event, window.getSize())) {
                if (gameProcess.AdvanceLevel()) {
                    StartLevel(session);
                    StateManager::SetGameState(GameState::Play);
                    clock.restart();
                    deltaTime = 0.f;
                } else {
                    StateManager::SetGameState(GameState::Win);
                }
            }
            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                if (keyPressed->code == sf::Keyboard::Key::F1) {
                    debugDraw = !debugDraw;
                }
                if (keyPressed->scancode == sf::Keyboard::Scancode::E && StateManager::GetGameState() == GameState::Play
                    && session->world.GetCatchWeight() >= gameProcess.CurrentLevel().requiredCatchKg) {
                    if (const auto boat = session->level.BoatNear(session->character.getPosition())) {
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
                    if (gameState == GameState::Play) {
                        StateManager::SetGameState(GameState::Pause);
                    }
                    else if (gameState == GameState::Pause) {
                        StateManager::SetGameState(GameState::Play);
                    }
                    if (gameState == GameState::GameOver || gameState == GameState::Win) {
                        Reset(session);
                        clock.restart();
                    }
                }
            }
        }
        const GameState state = StateManager::GetGameState();
        if (state == GameState::Menu) {
            mainMenu.Update(window);
        }
        else if (state == GameState::BoatStarting) {
            if (session->level.UpdateBoat(deltaTime)) StateManager::SetGameState(GameState::LevelComplete);
        }
        else if (state == GameState::Play) {
            const sf::Vector2f mouseWorld = window.mapPixelToCoords(sf::Mouse::getPosition(window), session->camera.GetView());
            session->character.SetAimWorldX(mouseWorld.x);
            const float playTime = std::min(session->secondsLeft, deltaTime);
            session->world.Update(playTime, session->level);
            session->secondsLeft -= playTime;
            if (StateManager::GetGameState() == GameState::Play) {
                if (session->secondsLeft <= 0.f) {
                    StateManager::SetGameState(GameState::GameOver);
                } else if (!session->world.HasVictoryTargets()) {
                    session->SpawnEnemies(true);
                }
            }
            const PlayerState playerState = session->character.GetState();
            session->hud.UpdateView(
                deltaTime,
                playerState == PlayerState::UnderWater || playerState == PlayerState::Dive || playerState == PlayerState::Relax,
                session->character.GetDepth(session->level)
            );
            session->camera.Update(deltaTime, session->character.getPosition(), session->level, GetCameraLook(session->character));
            session->bubbleBackground.Update(deltaTime, session->camera.GetView(), session->level);
        }
        const auto& character = session->character;
        session->audio.Update(deltaTime, character, StateManager::GetGameState());
        session->hud.SetDepartureContext(session->level.BoatNear(character.getPosition()).has_value(), gameProcess.HasNextLevel());
        session->hud.Update(
            deltaTime,
            Player::GetOxygen(),
            StateManager::GetGameState(),
            character.GetDeathCause(),
            character.CanShoot(),
            character.IsReloading(),
            character.GetAmmo(),
            session->world.GetCatchWeight(), gameProcess.CurrentLevel(), session->secondsLeft
        );

        window.clear(BACKGROUND_COLOR);

        if (StateManager::GetGameState() == GameState::Menu) {
            mainMenu.Draw(window);
        }
        else {
            window.setView(session->camera.GetView());

            window.draw(session->level);
            session->bubbleBackground.Draw(window, session->camera.GetView(), session->level);
            window.draw(session->world);
            if (debugDraw) {
                character.DrawDebug(window);
            }
            session->hud.Draw(window);
        }

        window.display();
    }

    return 0;
}
