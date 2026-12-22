#include "hud.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>

#include "../config.hpp"

namespace
{
constexpr const char *FONT_PATH = "../../assets/fonts/arial.ttf";
constexpr unsigned int OXYGEN_FONT_SIZE = 24;
constexpr unsigned int STATE_FONT_SIZE = 64;
constexpr float MARGIN = 20.f;
constexpr float DEPTH_LIGHT_FALLOFF = 15.f;
const sf::Color DEEP_TINT = sf::Color(0, 6, 16, 200);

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
    : m_oxygenText(m_font, "", OXYGEN_FONT_SIZE), m_depthText(m_font, "", OXYGEN_FONT_SIZE),
      m_harpoonText(m_font, "", OXYGEN_FONT_SIZE), m_catchWeightText(m_font, "", OXYGEN_FONT_SIZE),
      m_stateText(m_font, "", STATE_FONT_SIZE), m_currentState(GameState::Play),
      m_maskSprite(m_maskTexture), m_watchSprite(m_watchTexture)
{
    if (!m_font.openFromFile(FONT_PATH))
    {
        std::cerr << ConsoleUtf8(std::string("Ошибка: не удалось загрузить шрифт '") + FONT_PATH +
                                 "'\n");
    }
    m_maskLoaded = m_maskTexture.loadFromFile(MASK_PATH);
    if (!m_maskLoaded)
    {
        std::cerr << ConsoleUtf8(std::string("Ошибка: не удалось загрузить маску '") + MASK_PATH +
                                 "'\n");
    }
    m_maskSprite.setTexture(m_maskTexture, true);
    if (m_watchTexture.loadFromFile(WATCH_PATH))
    {
        m_watchSprite.setTexture(m_watchTexture, true);
        m_watchSprite.setOrigin({0.f, m_watchSprite.getLocalBounds().size.y});
    }

    m_oxygenText.setFillColor(sf::Color::White);
    m_oxygenText.setPosition({MARGIN, MARGIN});

    m_depthText.setFillColor(sf::Color::White);
    m_depthText.setPosition({MARGIN, MARGIN + OXYGEN_FONT_SIZE + 10.f});

    m_harpoonText.setFillColor(sf::Color::White);
    m_harpoonText.setPosition({MARGIN, MARGIN + (OXYGEN_FONT_SIZE + 10.f) * 2.f});

    m_catchWeightText.setFillColor(sf::Color::White);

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
    m_oxygenText.setString(
        Utf8("Кислород: " + std::to_string(static_cast<int>(oxygenPercent)) + "%"));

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
    m_catchWeightText.setString(Utf8(std::string(level.displayName) + "   Время: " + timer +
                                     "\nУлов: " + catchWeightValue + " / " +
                                     std::to_string(level.requiredCatchKg) + " кг"));

    if (state == GameState::Play && catchWeight >= level.requiredCatchKg)
    {
        m_catchWeightText.setString(
            m_catchWeightText.getString() +
            Utf8(m_nearBoat ? "\n[E] Завести катер" : "\nВернитесь к катеру"));
    }

    if (isReloading)
    {
        m_harpoonText.setString(
            Utf8("Гарпуны: " + std::to_string(harpoonsRemaining) + " | Перезарядка..."));
        m_harpoonText.setFillColor(sf::Color(120, 220, 255));
    }
    else if (ammo > 0)
    {
        if (canShoot)
        {
            m_harpoonText.setString(
                Utf8("Гарпуны: " + std::to_string(harpoonsRemaining) + " | Готов [ЛКМ / F]"));
            m_harpoonText.setFillColor(sf::Color::White);
        }
        else
        {
            m_harpoonText.setString(
                Utf8("Гарпуны: " + std::to_string(harpoonsRemaining) + " | Заряжен"));
            m_harpoonText.setFillColor(sf::Color(200, 200, 200));
        }
    }
    else
    {
        m_harpoonText.setString(
            Utf8(harpoonsRemaining > 0 ? "Гарпун: Ожидание перезарядки" : "Боезапас исчерпан"));
        m_harpoonText.setFillColor(sf::Color(255, 200, 90));
    }
}

void HUD::UpdateView(float deltaTime, bool underwater, float depthMeters)
{
    const float target = underwater ? 1.f : 0.f;
    m_underwaterMix += (target - m_underwaterMix) * std::min(1.f, VIEW_FADE_SPEED * deltaTime);

    m_depth = depthMeters;
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%.1f", m_depth);
    m_depthText.setString(Utf8("Глубина: " + std::string(buf) + " м"));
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
        sf::Text totals(m_font, m_catchWeightText.getString(), 24);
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

    const float hudScale = std::min(screenSize.x / SCREEN_WIDTH, screenSize.y / SCREEN_HEIGHT);
    const float inset = std::round(MARGIN * hudScale);
    m_watchSprite.setScale({2.f * hudScale, 2.f * hudScale});
    m_watchSprite.setPosition({inset, screenSize.y - inset});
    window.draw(m_watchSprite);

    window.draw(m_oxygenText);
    window.draw(m_depthText);
    window.draw(m_harpoonText);
    const sf::FloatRect catchBounds = m_catchWeightText.getLocalBounds();
    m_catchWeightText.setPosition({screenSize.x - MARGIN - catchBounds.size.x, MARGIN});
    window.draw(m_catchWeightText);

    if (m_currentState != GameState::Play)
    {
        DrawOverlay(window);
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
        text = m_deathCause == DeathCause::Suffocation ? "Задохнулся\nНажми ESCAPE"
                                                       : "Погиб\nНажми ESCAPE";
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
