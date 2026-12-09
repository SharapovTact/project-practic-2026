#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif

constexpr float SCREEN_HEIGHT = 900.f;
constexpr float SCREEN_WIDTH = 1600.f;
constexpr float SURFACE_PROPORTION = 0.2f;

constexpr float PLAYER_SPEED = 100.f;
constexpr float PLAYER_SHIFT_SPEED = 130.f;
constexpr float PLAYER_BACKWARD_SPEED_FACTOR = 0.7f;
constexpr float PLAYER_DASH_SPEED = 300.f;
constexpr float PLAYER_DASH_DURATION = 0.2f;
constexpr float PLAYER_DASH_COOLDOWN = 1.7f;
constexpr float PLAYER_RELOAD_MOVE_FACTOR = 0.55f;
constexpr float PLAYER_RELOAD_DURATION = 1.12f;
constexpr float PLAYER_PRESSURE_MODIFIER = 0.002f;
constexpr float PLAYER_FAST_SWIM_ANIM_SPEED = 1.7f;
constexpr float PLAYER_OXYGEN_DRAIN_SPEED = 2.f;
constexpr float PLAYER_OXYGEN_BOOST_FACTOR = 2.f;
constexpr int PLAYER_MAX_AMMO = 1;
constexpr float PLAYER_HARPOON_HALF_LENGTH = 29.f;
constexpr float PLAYER_HARPOON_SPEED = 540.f;
constexpr float PLAYER_HARPOON_MAX_DISTANCE = 1300.f;
constexpr sf::Vector2f PLAYER_HORIZONTAL_HITBOX = {100.f, 30.f};
constexpr sf::Vector2f PLAYER_VERTICAL_HITBOX = {30.f, 100.f};
constexpr sf::Vector2f PLAYER_HITBOX_CLEARANCE = {108.f, 108.f};

constexpr float VODYANOY_PATROL_SPEED = 70.f;
constexpr float VODYANOY_CHASE_SPEED = 150.f;
constexpr float VODYANOY_FLEE_SPEED = 190.f;
constexpr float PERCH_PATROL_SPEED = 60.f;
constexpr float PERCH_FLEE_SPEED = 160.f;
constexpr float PERCH_ESCAPE_COOLDOWN = 1.2f;
constexpr float PERCH_HARPOON_NEAR_MISS_RADIUS = 100.f;

constexpr float ENEMY_BALLOON_INFLATE_DURATION = 1.2f;
constexpr float ENEMY_FLOAT_SWAY_DISTANCE = 10.f;
constexpr float ENEMY_FLOAT_SWAY_SPEED = 2.f;
constexpr float PERCH_FLOAT_SPEED = 75.f;
constexpr float PERCH_CATCH_WEIGHT = 2.5f;
constexpr float VODYANOY_FLOAT_SPEED = 45.f;
constexpr float VODYANOY_CATCH_WEIGHT = 90.f;

constexpr sf::Color BACKGROUND_COLOR = sf::Color(0, 76, 138);

inline sf::String Utf8(const std::string& s)
{
    return sf::String::fromUtf8(s.begin(), s.end());
}

inline std::string ConsoleUtf8(const std::string& s)
{
#ifdef _WIN32
    const int wideSize = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    if (wideSize <= 0) {
        return s;
    }
    std::wstring wide(static_cast<std::size_t>(wideSize), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, wide.data(), wideSize);

    const UINT codePage = GetConsoleOutputCP();
    const int outputSize = WideCharToMultiByte(codePage, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (outputSize <= 0) {
        return s;
    }
    std::string output(static_cast<std::size_t>(outputSize), '\0');
    WideCharToMultiByte(codePage, 0, wide.c_str(), -1, output.data(), outputSize, nullptr, nullptr);
    output.pop_back();
    return output;
#else
    return s;
#endif
}
