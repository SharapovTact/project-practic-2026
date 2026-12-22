#include "level-session.hpp"

#include <string>
#include <utility>
#include <vector>

#include "../enemy/fish/crucian-carp.hpp"
#include "../enemy/fish/perch.hpp"
#include "../enemy/fish/pike.hpp"
#include "../enemy/vodyanoy/vodyanoy.hpp"
#include "level-textures.hpp"

LevelSession::LevelSession(LevelTextures &textures, const LevelSettings &settings)
    : level(textures, std::string("../../assets/level/") + settings.fileName),
      character(world.Spawn<Player>(world)), secondsLeft(settings.timeLimitSeconds),
      harpoonCount(settings.harpoonCount), levelTextures(textures)
{
    character.Reset({0.f, 0.f}, harpoonCount);
    SpawnEnemies();
    world.ActivatePending();
    camera.Update(0.f, character.getPosition(), level, CameraLook::Center);
}

void LevelSession::SpawnEnemies(bool fishOnly)
{
    if (fishOnly && m_actorsSpawned)
    {
        return;
    }
    m_actorsSpawned = true;
    const auto placeFish = [this, fishOnly](Fish &fish, sf::Vector2f home)
    {
        fish.SetHome(home);
        if (!fishOnly)
        {
            world.Spawn<FishHome>(home, levelTextures.Seaweed());
        }
    };
    if (level.HasActorSection())
    {
        for (const auto &actor : level.Actors())
        {
            auto route = actor.route;
            if (actor.kind == "player")
            {
                if (!fishOnly)
                {
                    character.Reset(actor.position, harpoonCount);
                }
            }
            else if (actor.kind == "vodyanoy")
            {
                if (fishOnly)
                {
                    continue;
                }
                auto &enemy = world.Spawn<Vodyanoy>(character, actor.position, 450.f);
                if (!route.empty())
                {
                    route.push_back(actor.position);
                    enemy.SetPatrolRoute(std::move(route));
                }
            }
            else
            {
                route.insert(route.begin(), actor.position);
                const auto home = route.back();
                Fish *fish;
                if (actor.kind == "crucian_carp")
                {
                    fish = &world.Spawn<CrucianCarp>(character, home.x, actor.position, 300.f, 1.f,
                                                     route);
                }
                else if (actor.kind == "pike")
                {
                    fish = &world.Spawn<Pike>(character, home.x, actor.position, 260.f, 1.f, route);
                }
                else
                {
                    fish =
                        &world.Spawn<Perch>(character, home.x, actor.position, 300.f, 1.f, route);
                }
                placeFish(*fish, actor.route.empty() ? fish->FindGroundHome(level) : home);
            }
        }
        return;
    }
}
