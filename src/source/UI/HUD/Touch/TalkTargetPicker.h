// Which NPC the touch HUD's attack button offers to talk to (Falar) in a safe zone: the nearest
// talkable NPC within a few tiles, kept until another is strictly nearer, with a wider radius to
// leave than to enter so the button does not flicker at the edge; a second tap soon after the first,
// while no NPC window opened, goes on to the next nearest. Free of game state so it can be
// unit-tested; UI/HUD/Touch/TouchTalk.cpp feeds it the game's NPCs.
#pragma once

#include <chrono>
#include <optional>
#include <span>
#include <vector>

namespace UI::Touch
{
// An NPC the hero could talk to: an id of the caller's (the character's index) and its distance
// from the hero in tiles (the larger of the two axes, as the game's ranges count).
struct TalkCandidate
{
    int id = -1;
    int distance = 0;
};

class TalkTargetPicker
{
public:
    using Clock = std::chrono::steady_clock;

    struct Settings
    {
        // The button turns into Falar once an NPC is this near, and back once none is within leaveTiles.
        int enterTiles = 6;
        int leaveTiles = 7;
        // A tap this soon after the last one, while no NPC window opened, talks to the next nearest.
        Clock::duration cycleWindow = std::chrono::seconds(2);
    };

    TalkTargetPicker() = default;
    explicit TalkTargetPicker(Settings settings);

    // The NPCs that can be talked to now (in any order) and whether the hero stands in a safe zone.
    // Returns the NPC the button offers, or nothing (it is the attack button).
    std::optional<int> Update(std::span<const TalkCandidate> candidates, bool safeZone, Clock::time_point now);

    [[nodiscard]] std::optional<int> Offered() const
    {
        return m_offered;
    }

    // The button was tapped: the NPC to talk to, or nothing when none is offered. Within the cycle
    // window of the last tap, the next nearest after the one talked to then (round again after the
    // farthest); else the offered one.
    std::optional<int> Tap(Clock::time_point now);

    // An NPC window is open: the talk got its answer, so the next tap starts from the nearest again.
    void TalkAnswered();

    // Back to the attack button (the HUD hid, the scene changed).
    void Reset();

private:
    [[nodiscard]] bool InReach(int id) const;
    [[nodiscard]] std::optional<int> NextAfter(int id) const;

    Settings m_settings;
    // The NPCs in reach, nearest first (ties by id, so the order is stable).
    std::vector<TalkCandidate> m_inReach;
    std::optional<int> m_offered;
    // The NPC the last tap talked to, while a second tap would cycle on from it.
    std::optional<int> m_lastTalked;
    Clock::time_point m_lastTap{};
};
} // namespace UI::Touch
