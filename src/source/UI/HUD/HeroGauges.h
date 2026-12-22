// What the HUD's gauges show of the hero: life, mana, AG and SD as current and maximum, and the
// experience bar's progress. Read from the character's attributes, with a master level's own
// maximums (the original's RenderLifeMana(), RenderGuageAG(), RenderGuageSD() and
// RenderExperience()), so every HUD that shows them (the PC bar, the touch HUD's status frame)
// shows the same numbers.
#pragma once

namespace UI::Hud
{
struct Gauge
{
    int current = 0;
    int maximum = 0;

    // current / maximum, 0 when there is no maximum.
    [[nodiscard]] float Fraction() const
    {
        return maximum > 0 ? static_cast<float>(current) / static_cast<float>(maximum) : 0.f;
    }
};

struct HeroGauges
{
    Gauge life;
    Gauge mana;
    Gauge ag;
    Gauge sd;
};

// The experience bar: the progress through the current level (0..1), split as the original split
// it into ten tenths, the tenth reached (0-9) and the progress within it.
struct ExperienceProgress
{
    double levelFraction = 0.0;
    int tenth = 0;
    double tenthFraction = 0.0;
    // The experience and the experience of the next level, for the tooltip.
    long long experience = 0;
    long long nextLevelExperience = 0;
    // The progress is master experience (a master class past the last normal level).
    bool master = false;
    // Nothing left to gain: the last normal level reached by a class without master levels (Season 2's
    // classes), or no next level to reach. The fractions stay as the PC bar always showed them there.
    bool atMaximum = false;
};

// The hero's gauges now; current values are clamped to their maximum and never below 0. AG and SD
// never report a maximum below 1, as the original drew them.
[[nodiscard]] HeroGauges ReadHeroGauges();

// The hero's experience progress now: the master level's while master experience is active.
[[nodiscard]] ExperienceProgress ReadExperienceProgress();
} // namespace UI::Hud
