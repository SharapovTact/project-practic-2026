#include "world.hpp"
#include "../harpoon/harpoon.hpp"
#include "../enemy/fish/fish.hpp"
#include <algorithm>

static bool IsLowerLayer(const std::unique_ptr<Entity>& a, const std::unique_ptr<Entity>& b)
{
    return a->GetLayer() < b->GetLayer();
}

Harpoon& World::SpawnHarpoon(sf::Vector2f position, sf::Vector2f direction)
{
    return Spawn<Harpoon>(position, direction);
}

bool World::HasVictoryTargets() const
{
    const auto isTarget = [](const std::unique_ptr<Entity>& entity) {
        return entity->IsAlive() && entity->IsVictoryTarget();
    };
    return std::any_of(m_entities.begin(), m_entities.end(), isTarget)
        || std::any_of(m_pending.begin(), m_pending.end(), isTarget);
}

void World::ClearTargetsAndHarpoons()
{
    m_catchWeight = 0.f;
    const auto shouldRemove = [](const std::unique_ptr<Entity>& entity) {
        return entity->GetCatchWeight() > 0.f || dynamic_cast<Harpoon*>(entity.get()) != nullptr
            || dynamic_cast<FishHome*>(entity.get()) != nullptr;
    };
    m_entities.erase(std::remove_if(m_entities.begin(), m_entities.end(), shouldRemove), m_entities.end());
    m_pending.erase(std::remove_if(m_pending.begin(), m_pending.end(), shouldRemove), m_pending.end());
}

void World::Update(float deltaTime, const Level& level)
{
    for (auto& entity : m_entities) {
        entity->Update(deltaTime, level);
        if (entity->GetEntityState() == EntityState::Collected) {
            if (entity->IsVictoryTarget()) m_catchWeight += entity->GetCatchWeight();
            entity->Kill();
        }
    }

    for (auto& entity : m_entities) {
        auto* harpoon = dynamic_cast<Harpoon*>(entity.get());
        if (!harpoon || !harpoon->IsAlive()) {
            continue;
        }
        const sf::FloatRect harpoonBounds = harpoon->GetHitbox();
        const sf::Vector2f harpoonStart = harpoon->GetPreviousPosition();
        const sf::Vector2f harpoonEnd = harpoon->getPosition();
        for (auto& target : m_entities) {
            if (!target->IsAlive() || !target->IsShootable()) {
                continue;
            }
            if (harpoonBounds.findIntersection(target->GetHitbox()).has_value()) {
                target->OnHarpoonHit();
                harpoon->Kill();
                break;
            }
            auto* fish = dynamic_cast<Fish*>(target.get());
            if (fish && fish->IsNearHarpoonPath(harpoonStart, harpoonEnd)) {
                fish->EscapeToHome();
            }
        }
    }

    for (std::size_t i = 0; i < m_entities.size();) {
        if (m_entities[i]->IsAlive()) {
            i++;
        } else {
            m_entities.erase(m_entities.begin() + i);
        }
    }

    if (!m_pending.empty()) {
        for (auto& entity : m_pending) {
            m_entities.push_back(std::move(entity));
        }
        m_pending.clear();
        std::stable_sort(m_entities.begin(), m_entities.end(), IsLowerLayer);
    }
}

void World::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    for (const auto& entity : m_entities) {
        target.draw(*entity, states);
    }
}
