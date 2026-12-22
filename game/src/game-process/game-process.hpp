#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "../config.hpp"

struct LevelSettings
{
    std::string fileName;
    std::string displayName;
    int requiredCatchKg = 8;
    float timeLimitSeconds = 60.f;
    int harpoonCount = PLAYER_MAX_HARPOONS;
};

class GameProcess
{
  public:
    const LevelSettings &CurrentLevel() const;
    void Reset();
    bool AdvanceLevel();
    bool HasNextLevel() const;
    static void DiscoverLevels(const std::string &directory);

  private:
    std::size_t m_levelIndex = 0;
    static std::vector<LevelSettings> s_levels;
};
