// Which commands the touch controls' player menu offers for another player (docs/touch-controls.md, The player
// menu): the PC's command window's (D) commands, decided from plain facts about the hero and the player, free of game
// state so the rules can be unit-tested. Each command runs the command window's own code; the menu only leaves out
// those the window would refuse for the facts it knows (a guild invite from a player who is not a guild master).
#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

namespace UI::Touch
{
enum class PlayerCommand : std::uint8_t
{
    Trade,
    // Opens the player's personal shop (the window's Purchase).
    Shop,
    Party,
    Whisper,
    // Asks the player, a guild master, to take the hero into the guild.
    Guild,
    Alliance,
    Hostility,
    EndHostility,
    AddFriend,
    Follow,
    // Challenges the player to a duel, or ends the duel with them.
    Duel,
    Count,
};

// A guild status as the menu needs it (GUILD_STATUS: a battle or sub master is a member here).
enum class GuildRank : std::uint8_t
{
    None,
    Member,
    Master,
};

struct PlayerCommandFacts
{
    GuildRank heroRank = GuildRank::None;
    GuildRank playerRank = GuildRank::None;
    // The player wears a guild mark.
    bool playerHasGuildMark = false;
    // The player's guild is in an alliance with the hero's, or hostile to it.
    bool allied = false;
    bool rivals = false;
    // The player sells in a personal shop.
    bool playerHasShop = false;
    // The hero is in a party someone else leads: only the leader invites.
    bool heroInOthersParty = false;
    // The player is already in the hero's party.
    bool playerInHeroParty = false;
    // The friends server is up (the window's Add friend needs it).
    bool friendsAvailable = false;
    // A duel is going on, and whether it is with this player.
    bool heroInDuel = false;
    bool playerIsDuelOpponent = false;
    // Commands an event's map forbids (the Illusion Temple's), one bit per command (1 << PlayerCommand).
    std::uint32_t blockedByEvent = 0;
};

// The commands for the player, in the command window's order.
[[nodiscard]] std::vector<PlayerCommand> CommandsFor(const PlayerCommandFacts& facts);

// Whether the command acts on the player only within the command window's reach (MAX_DISTANCE_TILE): a request the
// server gets by the player's key. Whisper, Add friend and Follow use the name or the hero's own walk and act from
// anywhere the player is seen.
[[nodiscard]] bool NeedsToStandClose(PlayerCommand command);

// The bit of a command in PlayerCommandFacts::blockedByEvent.
[[nodiscard]] constexpr std::uint32_t CommandBit(PlayerCommand command)
{
    return 1u << static_cast<unsigned>(command);
}

// The name of a command in the menu's buttons, and back.
[[nodiscard]] std::string_view CommandName(PlayerCommand command);
[[nodiscard]] bool CommandFromName(std::string_view name, PlayerCommand& command);
} // namespace UI::Touch
