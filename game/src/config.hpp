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
constexpr float PLAYER_SHIFT_SPEED = 120.f;
constexpr float PLAYER_CHASE_SPEED = 300.f;

constexpr float SHARK_PATROL_SPEED = 70.f;
constexpr float SHARK_CHASE_SPEED = 150.f;
constexpr float SHARK_FLEE_SPEED = 190.f;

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
