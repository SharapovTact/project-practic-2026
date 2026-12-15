#include "game-process.hpp"
#include <iterator>

namespace {
    constexpr LevelSettings LEVELS[] = {
        {"level.txt",  "Уровень 1",  8,  60.f},
        {"level2.txt", "Уровень 2",  16, 120.f},
        {"level3.txt", "Уровень 3",  20, 180.f},
        {"level4.txt", "Уровень 4", 100, 240.f},
    };
}

const LevelSettings& GameProcess::CurrentLevel() const
{
    return LEVELS[m_levelIndex];
}

void GameProcess::Reset()
{
    m_levelIndex = 0;
}

bool GameProcess::HasNextLevel() const
{
    return m_levelIndex + 1 < std::size(LEVELS);
}

bool GameProcess::AdvanceLevel()
{
    if (!HasNextLevel()) return false;
    ++m_levelIndex;
    return true;
}
