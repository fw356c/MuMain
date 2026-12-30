#pragma once

namespace UI::Character
{
// The character window's derived lines (damage, defence, life...), as printf formats: the window's own, or the
// shorter ones of the touch layout, whose lines stand side by side beside their attribute.
struct StatLineFormats
{
    const wchar_t* damageRate;      // minimum, maximum, rate
    const wchar_t* damage;          // minimum, maximum
    const wchar_t* hit;             // rate
    const wchar_t* hitPlus;         // rate, bonus
    const wchar_t* defenseRatePlus; // defence, rate, bonus
    const wchar_t* defenseRate;     // defence, rate
    const wchar_t* defenseBonus;    // defence, bonus
    const wchar_t* defense;         // defence
    const wchar_t* attackSpeed;     // speed
    const wchar_t* block;           // rate
    const wchar_t* blockPlus;       // rate, bonus
    const wchar_t* life;            // current, maximum
    const wchar_t* mana;            // current, maximum
    const wchar_t* wizardryPlus;    // minimum, maximum, bonus
    const wchar_t* wizardry;        // minimum, maximum
    const wchar_t* skillDamage;     // percent
};

// In the language of the moment.
[[nodiscard]] StatLineFormats GetStatLineFormats(bool touch);
} // namespace UI::Character
