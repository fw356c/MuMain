#include "UI/HUD/Touch/PlayerCommands.h"

#include <array>

namespace UI::Touch
{
namespace
{
constexpr std::array<std::string_view, static_cast<std::size_t>(PlayerCommand::Count)> CommandNames = {
    "trade",     "shop",          "party",      "whisper", "guild", "alliance",
    "hostility", "end_hostility", "add_friend", "follow",  "duel",
};

bool BothGuildMasters(const PlayerCommandFacts& facts)
{
    return facts.heroRank == GuildRank::Master && facts.playerRank == GuildRank::Master;
}

// Whether the command makes sense for the player, before any event's map rules.
bool Offers(PlayerCommand command, const PlayerCommandFacts& facts)
{
    switch (command)
    {
    case PlayerCommand::Trade:
        // The window refuses a trade with a player who sells in a shop; the shop is offered instead.
        return !facts.playerHasShop;
    case PlayerCommand::Shop:
        return facts.playerHasShop;
    case PlayerCommand::Party:
        return !facts.heroInOthersParty && !facts.playerInHeroParty;
    case PlayerCommand::Guild:
        return facts.heroRank == GuildRank::None && facts.playerRank == GuildRank::Master && facts.playerHasGuildMark;
    case PlayerCommand::Alliance:
        return BothGuildMasters(facts) && !facts.allied && !facts.rivals;
    case PlayerCommand::Hostility:
        return BothGuildMasters(facts) && !facts.allied && !facts.rivals;
    case PlayerCommand::EndHostility:
        return BothGuildMasters(facts) && facts.rivals;
    case PlayerCommand::AddFriend:
        return facts.friendsAvailable;
    case PlayerCommand::Duel:
        // During a duel only the opponent can be picked, to end it.
        return !facts.heroInDuel || facts.playerIsDuelOpponent;
    case PlayerCommand::Whisper:
    case PlayerCommand::Follow:
        return true;
    case PlayerCommand::Count:
        break;
    }
    return false;
}
} // namespace

std::vector<PlayerCommand> CommandsFor(const PlayerCommandFacts& facts)
{
    std::vector<PlayerCommand> commands;
    for (int index = 0; index < static_cast<int>(PlayerCommand::Count); ++index)
    {
        const auto command = static_cast<PlayerCommand>(index);
        if ((facts.blockedByEvent & CommandBit(command)) == 0 && Offers(command, facts))
            commands.push_back(command);
    }
    return commands;
}

bool NeedsToStandClose(PlayerCommand command)
{
    return command != PlayerCommand::Whisper && command != PlayerCommand::AddFriend && command != PlayerCommand::Follow;
}

std::string_view CommandName(PlayerCommand command)
{
    const auto index = static_cast<std::size_t>(command);
    return index < CommandNames.size() ? CommandNames[index] : std::string_view();
}

bool CommandFromName(std::string_view name, PlayerCommand& command)
{
    for (std::size_t index = 0; index < CommandNames.size(); ++index)
    {
        if (CommandNames[index] == name)
        {
            command = static_cast<PlayerCommand>(index);
            return true;
        }
    }
    return false;
}
} // namespace UI::Touch
