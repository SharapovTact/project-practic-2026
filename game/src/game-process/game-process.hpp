#pragma once
#include <cstddef>

struct LevelSettings
{
    const char* fileName;
    const char* displayName;
    int requiredCatchKg;
    float timeLimitSeconds;
};

class GameProcess
{
public:
    const LevelSettings& CurrentLevel() const;
    void Reset();
    bool AdvanceLevel();
    bool HasNextLevel() const;

private:
    std::size_t m_levelIndex = 0;
};
