#include <SFML/Graphics.hpp>
#include "src/player/player.hpp"
#include "src/level/level.hpp"
#include "src/background/bubble-background.hpp"
#include "src/camera/camera.hpp"
#include "src/config.hpp"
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

constexpr sf::Vector2f START_POS = {800.f, 700.f};

LevelTextures levelTextures;
MainMenu mainMenu(levelTextures);
HUD hud;
Level level(levelTextures);
BubbleBackground bubbleBackground;
World world;
Player& character = world.Spawn<Player>(world);

bool debugDraw = false;
constexpr int LEVEL_COUNT = 4;
int stage = 1;
float secondsLeft = 60.f;
int FishQuota() { return 2 << (stage - 1); }

void SpawnEnemies(bool fishOnly = false) {
    const auto placeFish = [fishOnly](Fish& fish, sf::Vector2f home) {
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

void StartLevel(int number) {
    stage = number;
    secondsLeft = 60.f * stage;
    const std::string suffix = stage == 1 ? "" : std::to_string(stage);
    level.Load("../../assets/level/level" + suffix + ".txt");
    world.ClearTargetsAndHarpoons();
    character.Reset(START_POS);
    SpawnEnemies();
}

void Reset() {
    StartLevel(1);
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
    Reset();
    sf::Vector2u windowSize(
        static_cast<unsigned int>(SCREEN_WIDTH),
        static_cast<unsigned int>(SCREEN_HEIGHT)
    );

    sf::RenderWindow window(sf::VideoMode(windowSize), "SFML Test");
    sf::Clock clock;


    Camera camera;
    Audio audio;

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
            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                if (keyPressed->code == sf::Keyboard::Key::F1) {
                    debugDraw = !debugDraw;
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
                        Reset();
                    }
                }
            }
        }
        const GameState state = StateManager::GetGameState();
        if (state == GameState::Menu) {
            mainMenu.Update(window);
        }
        else if (state == GameState::Play) {
            const sf::Vector2f mouseWorld = window.mapPixelToCoords(sf::Mouse::getPosition(window), camera.GetView());
            character.SetAimWorldX(mouseWorld.x);
            const float playTime = std::min(secondsLeft, deltaTime);
            world.Update(playTime, level);
            secondsLeft = std::max(0.f, secondsLeft - playTime);
            if (StateManager::GetGameState() == GameState::Play) {
                if (world.GetCatchWeight() >= FishQuota()) {
                    if (stage == LEVEL_COUNT) StateManager::SetGameState(GameState::Win);
                    else StartLevel(stage + 1);
                } else if (secondsLeft <= 0.f) {
                    StateManager::SetGameState(GameState::GameOver);
                } else if (!world.HasVictoryTargets()) {
                    SpawnEnemies(true);
                }
            }
            const PlayerState playerState = character.GetState();
            hud.UpdateView(
                deltaTime,
                playerState == PlayerState::UnderWater || playerState == PlayerState::Dive || playerState == PlayerState::Relax,
                character.GetDepth(level)
            );
            camera.Update(deltaTime, character.getPosition(), level, GetCameraLook(character));
            bubbleBackground.Update(deltaTime, camera.GetView(), level);
        }
        audio.Update(deltaTime, character, StateManager::GetGameState());
        hud.Update(
            deltaTime,
            Player::GetOxygen(),
            StateManager::GetGameState(),
            character.GetDeathCause(),
            character.CanShoot(),
            character.IsReloading(),
            character.GetAmmo(),
            world.GetCatchWeight(), stage, FishQuota(), secondsLeft
        );

        window.clear(BACKGROUND_COLOR);

        if (StateManager::GetGameState() == GameState::Menu) {
            mainMenu.Draw(window);
        }
        else {
            window.setView(camera.GetView());

            window.draw(level);
            bubbleBackground.Draw(window, camera.GetView(), level);
            window.draw(world);
            if (debugDraw) {
                character.DrawDebug(window);
            }
            hud.Draw(window);
        }

        window.display();
    }

    return 0;
}
