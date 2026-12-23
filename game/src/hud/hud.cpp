#include "hud.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <string>

#include "../config.hpp"

namespace
{
constexpr const char *FONT_PATH = "../../assets/fonts/arial.ttf";
constexpr const char *WATCH_FONT_PATH = "../../assets/fonts/PixelifySans.ttf";
constexpr const char *PROMPT_FONT_PATH = "../../assets/fonts/RussoOne-Regular.ttf";
constexpr unsigned int STATE_FONT_SIZE = 64;
constexpr float MARGIN = 20.f;
constexpr float WATCH_SCALE = 2.25f;
constexpr float DEPTH_LIGHT_FALLOFF = 15.f;
const sf::Color DEEP_TINT = sf::Color(0, 6, 16, 200);
const sf::Color WATCH_INK(18, 47, 40);
const sf::Color WATCH_LABEL(36, 67, 57);
const sf::Color WATCH_WARNING(106, 38, 23);

constexpr float VIGNETTE_START = 50.f;
constexpr float VIGNETTE_MAX_RADIUS = 1.1f;
constexpr float VIGNETTE_MIN_RADIUS = 0.12f;
constexpr float VIGNETTE_SOFTNESS = 0.25f;
constexpr float PULSE_START = 20.f;
constexpr const char *VIGNETTE_SHADER = R"(
        uniform vec2  resolution;
        uniform float radius;
        uniform float softness;

        void main()
        {
            vec2 p = (gl_FragCoord.xy - 0.5 * resolution) / resolution.y;
            float a = smoothstep(radius, radius + softness, length(p));
            gl_FragColor = vec4(0.0, 0.0, 0.0, a);
        }
    )";

constexpr const char *MASK_PATH = "../../assets/hud/mask.png";
constexpr const char *WATCH_PATH = "../../assets/hud/dive_watch.png";
constexpr float VIEW_FADE_SPEED = 2.f;
constexpr float DEATH_FADE_DURATION = 2.f;
constexpr float DEATH_TEXT_DELAY = 0.7f;
constexpr float DEATH_TEXT_FADE_DURATION = 1.3f;
constexpr std::uint8_t DEATH_OVERLAY_ALPHA = 170;
const sf::Color SURFACE_TINT = sf::Color(0, 0, 0, 25);
const sf::Color UNDERWATER_TINT = sf::Color(0, 28, 60, 70);

sf::Color LerpColor(sf::Color a, sf::Color b, float t)
{
    auto mix = [t](std::uint8_t x, std::uint8_t y)
    { return static_cast<std::uint8_t>(x + (y - x) * t); };
    return sf::Color(mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b), mix(a.a, b.a));
}
}

HUD::HUD()
    : m_stateText(m_font, "", STATE_FONT_SIZE), m_currentState(GameState::Play),
      m_maskSprite(m_maskTexture), m_watchSprite(m_watchTexture)
{
    if (!m_font.openFromFile(FONT_PATH))
    {
        std::cerr << ConsoleUtf8(std::string("Ошибка: не удалось загрузить шрифт '") + FONT_PATH +"'\n");
    }
    m_watchFontLoaded = m_watchFont.openFromFile(WATCH_FONT_PATH);
    m_watchFont.setSmooth(false);
    m_promptFontLoaded = m_promptFont.openFromFile(PROMPT_FONT_PATH);
    m_maskLoaded = m_maskTexture.loadFromFile(MASK_PATH);
    if (!m_maskLoaded)
    {
        std::cerr << ConsoleUtf8(std::string("Ошибка: не удалось загрузить маску '") + MASK_PATH +"'\n");
    }
    m_maskSprite.setTexture(m_maskTexture, true);
    if (m_watchTexture.loadFromFile(WATCH_PATH))
    {
        m_watchSprite.setTexture(m_watchTexture, true);
    }

    m_stateText.setFillColor(sf::Color::White);

    m_dimOverlay.setFillColor(sf::Color(0, 0, 0, 170));

    if (sf::Shader::isAvailable())
    {
        m_vignetteReady = m_vignette.loadFromMemory(VIGNETTE_SHADER, sf::Shader::Type::Fragment);
    }
}

void HUD::Update(float deltaTime, float oxygenPercent, GameState state, DeathCause deathCause,
                 bool canShoot, bool isReloading, int ammo, int harpoonsRemaining,
                 float catchWeight, const LevelSettings &level, float secondsLeft)
{
    if (state == GameState::GameOver)
    {
        if (m_currentState != GameState::GameOver)
        {
            m_deathFadeElapsed = 0.f;
        }
        m_deathFadeElapsed += deltaTime;
    }
    else
    {
        m_deathFadeElapsed = 0.f;
    }
    m_currentState = state;
    m_deathCause = deathCause;
    m_oxygen = oxygenPercent;
    m_levelName = level.displayName;
    m_quotaMet = catchWeight >= level.requiredCatchKg;
    m_canShoot = canShoot && !isReloading && ammo > 0;
    m_noHarpoons = harpoonsRemaining <= 0;

    char catchWeightBuffer[24];
    std::snprintf(catchWeightBuffer, sizeof(catchWeightBuffer), "%.1f", catchWeight);
    std::string catchWeightValue(catchWeightBuffer);
    if (catchWeightValue.size() >= 2 &&
        catchWeightValue.substr(catchWeightValue.size() - 2) == ".0")
    {
        catchWeightValue.erase(catchWeightValue.size() - 2);
    }
    const int seconds = static_cast<int>(std::ceil(secondsLeft));
    char timer[16];
    std::snprintf(timer, sizeof(timer), "%d:%02d", seconds / 60, seconds % 60);
    m_timedOut = seconds == 0 && deathCause == DeathCause::None;
    m_timer = timer;
    m_catchReading = catchWeightValue + "/" + std::to_string(level.requiredCatchKg);

    m_harpoonReading = std::to_string(harpoonsRemaining) + " ГАРП.";
    if (isReloading)
    {
        m_harpoonReading += " / ЗАРЯДКА";
    }
    else if (ammo > 0)
    {
        m_harpoonReading += m_canShoot ? " / ГОТОВ" : " / ЗАРЯЖЕН";
    }
    else
    {
        m_harpoonReading += m_noHarpoons ? " / ПУСТО" : " / ОЖИДАНИЕ";
    }
}

void HUD::UpdateView(float deltaTime, bool underwater, float depthMeters)
{
    const float target = underwater ? 1.f : 0.f;
    m_underwaterMix += (target - m_underwaterMix) * std::min(1.f, VIEW_FADE_SPEED * deltaTime);

    m_depth = depthMeters;
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%.1f", m_depth);
    m_depthReading = buf;
}

namespace
{
sf::FloatRect ContinueButton(sf::Vector2u size)
{
    return {{size.x * .5f - 150.f, size.y * .5f + 60.f}, {300.f, 52.f}};
}

void CenterText(sf::Text &text, sf::Vector2f center)
{
    const auto bounds = text.getLocalBounds();
    text.setOrigin(bounds.position + bounds.size / 2.f);
    text.setPosition(center);
}
}

bool HUD::ContinueClicked(const sf::Event &event, sf::Vector2u size) const
{
    const auto *click = event.getIf<sf::Event::MouseButtonPressed>();
    return click && click->button == sf::Mouse::Button::Left &&
           ContinueButton(size).contains(sf::Vector2f(click->position));
}

void HUD::Draw(sf::RenderWindow &window)
{
    if (m_currentState == GameState::Menu)
    {
        return;
    }

    const sf::Vector2u size = window.getSize();
    window.setView(sf::View(
        sf::FloatRect({0.f, 0.f}, {static_cast<float>(size.x), static_cast<float>(size.y)})));

    const sf::Vector2f screenSize(static_cast<float>(size.x), static_cast<float>(size.y));
    if (m_currentState == GameState::BoatStarting)
    {
        return;
    }
    if (m_currentState == GameState::LevelComplete)
    {
        m_dimOverlay.setSize(screenSize);
        m_dimOverlay.setFillColor(sf::Color(5, 20, 28, 218));
        window.draw(m_dimOverlay);
        sf::Text title(m_font, Utf8("Квота выполнена"), 40);
        CenterText(title, screenSize / 2.f + sf::Vector2f{0.f, -85.f});
        window.draw(title);
        sf::Text totals(m_font, Utf8(m_levelName + "   Время: " + m_timer +
                                     "\nУлов: " + m_catchReading + " кг"), 24);
        CenterText(totals, screenSize / 2.f);
        window.draw(totals);
        const auto bounds = ContinueButton(size);
        sf::RectangleShape button(bounds.size);
        button.setPosition(bounds.position);
        button.setFillColor(bounds.contains(sf::Vector2f(sf::Mouse::getPosition(window)))
                                ? sf::Color(37, 122, 129)
                                : sf::Color(25, 94, 102));
        window.draw(button);
        sf::Text label(m_font, Utf8(m_hasNextLevel ? "Следующий уровень" : "Завершить игру"), 22);
        CenterText(label, bounds.position + bounds.size / 2.f);
        window.draw(label);
        return;
    }
    m_tint.setSize(screenSize);
    const float darkness = 1.f - std::exp(-m_depth / DEPTH_LIGHT_FALLOFF);
    const sf::Color waterTint = LerpColor(SURFACE_TINT, UNDERWATER_TINT, m_underwaterMix);
    m_tint.setFillColor(LerpColor(waterTint, DEEP_TINT, darkness * m_underwaterMix));
    window.draw(m_tint);
    if (m_maskLoaded)
    {
        const sf::Vector2u ts = m_maskTexture.getSize();
        m_maskSprite.setScale({screenSize.x / ts.x, screenSize.y / ts.y});
        window.draw(m_maskSprite);
    }

    if (m_vignetteReady && m_oxygen < VIGNETTE_START)
    {
        const sf::Vector2f screen(static_cast<float>(size.x), static_cast<float>(size.y));

        float t = 1.f - m_oxygen / VIGNETTE_START;
        float radius = VIGNETTE_MAX_RADIUS + (VIGNETTE_MIN_RADIUS - VIGNETTE_MAX_RADIUS) * t;

        if (m_oxygen < PULSE_START)
        {
            radius += 0.03f * std::sin(m_clock.getElapsedTime().asSeconds() * 7.f);
        }

        m_vignette.setUniform("resolution", screen);
        m_vignette.setUniform("radius", radius);
        m_vignette.setUniform("softness", VIGNETTE_SOFTNESS);

        sf::RectangleShape overlay(screen);
        window.draw(overlay, &m_vignette);
    }

    DrawWatch(window, screenSize);

    if (m_currentState != GameState::Play)
    {
        DrawOverlay(window);
    }
    else if (m_quotaMet)
    {
        const float scale = std::min(screenSize.x / SCREEN_WIDTH, screenSize.y / SCREEN_HEIGHT);
        const auto fontSize = static_cast<unsigned int>(std::max(1.f, std::round(40.f * scale)));
        const sf::Font &font = m_promptFontLoaded ? m_promptFont : m_font;
        sf::Text prompt(font, Utf8(m_nearBoat ? "нажмите E" : "Плывите к катеру"), fontSize);
        prompt.setFillColor(sf::Color(255, 230, 104));
        prompt.setOutlineColor(sf::Color(8, 25, 29));
        prompt.setOutlineThickness(std::max(1.f, 2.f * scale));
        CenterText(prompt, {screenSize.x / 2.f, 76.f * scale});
        window.draw(prompt);
    }
}

void HUD::DrawWatch(sf::RenderWindow &window, sf::Vector2f screenSize)
{
    const float hudScale = std::min(screenSize.x / SCREEN_WIDTH, screenSize.y / SCREEN_HEIGHT);
    const float scale = WATCH_SCALE * hudScale;
    const float inset = std::round(MARGIN * hudScale);
    const sf::Vector2f watchTopLeft(inset, screenSize.y - inset - 142.f * scale);
    m_watchSprite.setPosition(watchTopLeft);
    m_watchSprite.setScale({scale, scale});
    window.draw(m_watchSprite);

    const sf::Font &font = m_watchFontLoaded ? m_watchFont : m_font;
    auto drawReading = [&](const std::string &value, sf::Vector2f center, float fontSize,float maxWidth, sf::Color color)
    {
        const auto size = static_cast<unsigned int>(std::max(1.f, std::round(fontSize * scale)));
        sf::Text text(font, Utf8(value), size);
        const float width = text.getLocalBounds().size.x;
        if (width > maxWidth * scale)
        {
            const float fit = maxWidth * scale / width;
            text.setScale({fit, fit});
        }
        text.setFillColor(color);
        CenterText(text, watchTopLeft + center * scale);
        window.draw(text);
    };

    sf::RectangleShape divider({56.f * scale, std::max(1.f, scale * 0.45f)});
    divider.setFillColor(sf::Color(50, 80, 68, 110));
    divider.setPosition(watchTopLeft + sf::Vector2f{34.f, 47.f} * scale);
    window.draw(divider);
    divider.setPosition(watchTopLeft + sf::Vector2f{34.f, 87.f} * scale);
    window.draw(divider);

    drawReading(m_levelName, {62.f, 42.f}, 7.5f, 54.f, WATCH_LABEL);
    drawReading("КИСЛОРОД", {44.f, 53.f}, 7.f, 34.f, WATCH_LABEL);
    drawReading("ГЛУБИНА", {80.f, 53.f}, 7.f, 34.f, WATCH_LABEL);
    drawReading(std::to_string(static_cast<int>(m_oxygen)) + "%", {44.f, 62.f}, 11.f, 34.f,
                m_oxygen < PULSE_START ? WATCH_WARNING : WATCH_INK);
    drawReading(m_depthReading + " м", {80.f, 62.f}, 11.f, 34.f, WATCH_INK);
    drawReading("ВРЕМЯ", {44.f, 73.f}, 7.f, 34.f, WATCH_LABEL);
    drawReading("УЛОВ, КГ", {80.f, 73.f}, 7.f, 34.f, WATCH_LABEL);
    drawReading(m_timer, {44.f, 81.f}, 10.f, 34.f, WATCH_INK);
    drawReading(m_catchReading, {80.f, 81.f}, 10.f, 34.f, WATCH_INK);
    drawReading(m_harpoonReading, {62.f, 93.f}, 7.f, 66.f,
                m_noHarpoons ? WATCH_WARNING : WATCH_INK);

    if (m_canShoot)
    {
        drawReading("[ЛКМ / F]", {62.f, 101.f}, 7.f, 53.f, WATCH_LABEL);
    }
}

void HUD::DrawOverlay(sf::RenderWindow &window)
{
    const sf::Vector2u size = window.getSize();

    std::uint8_t overlayAlpha = 170;
    std::uint8_t textAlpha = 255;
    if (m_currentState == GameState::GameOver)
    {
        const float overlayProgress =
            std::clamp(m_deathFadeElapsed / DEATH_FADE_DURATION, 0.f, 1.f);
        const float textProgress = std::clamp(
            (m_deathFadeElapsed - DEATH_TEXT_DELAY) / DEATH_TEXT_FADE_DURATION, 0.f, 1.f);
        overlayAlpha = static_cast<std::uint8_t>(DEATH_OVERLAY_ALPHA * overlayProgress);
        textAlpha = static_cast<std::uint8_t>(255.f * textProgress);
    }

    m_dimOverlay.setSize({static_cast<float>(size.x), static_cast<float>(size.y)});
    m_dimOverlay.setPosition({0.f, 0.f});
    m_dimOverlay.setFillColor(sf::Color(0, 0, 0, overlayAlpha));
    window.draw(m_dimOverlay);

    std::string text;
    switch (m_currentState)
    {
    case GameState::Menu:
        text = "Главное меню";
        break;
    case GameState::Pause:
        text = "Пауза";
        break;
    case GameState::GameOver:
        if (m_timedOut)
        {
            text = "Время вышло.\nESC — в меню";
            break;
        }
        text = m_deathCause == DeathCause::Suffocation ? "Задохнулся\nНажми ESCAPE" : "Погиб\nНажми ESCAPE";
        break;
    case GameState::Win:
        text = "Ты победил";
        break;
    case GameState::Play:
        break;
    }
    m_stateText.setString(Utf8(text));
    m_stateText.setFillColor(sf::Color(255, 255, 255, textAlpha));

    const sf::FloatRect b = m_stateText.getLocalBounds();
    m_stateText.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
    m_stateText.setPosition({static_cast<float>(size.x) / 2.f, static_cast<float>(size.y) / 2.f});
    window.draw(m_stateText);
}
