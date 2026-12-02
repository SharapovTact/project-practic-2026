#include "world.hpp"
#include "../harpoon/harpoon.hpp"
#include <algorithm>

static bool IsLowerLayer(const std::unique_ptr<Entity>& a, const std::unique_ptr<Entity>& b)
{
    return a->GetLayer() < b->GetLayer();
}

Harpoon& World::SpawnHarpoon(sf::Vector2f position, sf::Vector2f direction)
{
    return Spawn<Harpoon>(position, direction);
}

void World::Update(float deltaTime, const Level& level)
{
    for (auto& entity : m_entities) {
        entity->Update(deltaTime, level);
    }

    for (auto& entity : m_entities) {
        auto* harpoon = dynamic_cast<Harpoon*>(entity.get());
        if (!harpoon || !harpoon->IsAlive()) {
            continue;
        }
        const sf::FloatRect harpoonBounds = harpoon->GetHitbox();
        for (auto& target : m_entities) {
            if (!target->IsAlive() || !target->IsShootable()) {
                continue;
            }
            if (harpoonBounds.findIntersection(target->GetHitbox()).has_value()) {
                target->Kill();
                harpoon->Kill();
                break;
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
