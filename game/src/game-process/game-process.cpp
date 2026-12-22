#include "game-process.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>

std::vector<LevelSettings> GameProcess::s_levels;

void GameProcess::DiscoverLevels(const std::string &directory)
{
    s_levels.clear();
    for (const auto &entry : std::filesystem::directory_iterator(directory))
    {
        if (!entry.is_regular_file() || entry.path().extension() != ".txt")
        {
            continue;
        }
        LevelSettings settings;
        settings.fileName = entry.path().filename().string();
        settings.displayName = settings.fileName;
        std::ifstream file(entry.path());
        std::string line;
        bool metadata = false;
        while (std::getline(file, line))
        {
            if (line == "[settings]")
            {
                metadata = true;
                continue;
            }
            if (!metadata)
            {
                continue;
            }
            std::istringstream row(line);
            std::string key;
            if (!(row >> key))
            {
                continue;
            }
            if (key == "name")
            {
                std::getline(row >> std::ws, settings.displayName);
            }
            else if (key == "required_catch_kg")
            {
                row >> settings.requiredCatchKg;
            }
            else if (key == "time_limit_seconds")
            {
                row >> settings.timeLimitSeconds;
            }
            else if (key == "harpoon_count")
            {
                row >> settings.harpoonCount;
            }
        }
        s_levels.push_back(std::move(settings));
    }
    std::sort(s_levels.begin(), s_levels.end(),
              [](const auto &a, const auto &b) { return a.fileName < b.fileName; });
    if (s_levels.empty())
    {
        throw std::runtime_error("No level*.txt files found in " + directory);
    }
}

const LevelSettings &GameProcess::CurrentLevel() const
{
    return s_levels[m_levelIndex];
}

void GameProcess::Reset()
{
    m_levelIndex = 0;
}

bool GameProcess::HasNextLevel() const
{
    return m_levelIndex + 1 < s_levels.size();
}

bool GameProcess::AdvanceLevel()
{
    if (!HasNextLevel())
    {
        return false;
    }
    ++m_levelIndex;
    return true;
}
