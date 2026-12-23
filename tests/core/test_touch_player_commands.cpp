// The touch controls' player menu rules (UI/HUD/Touch/PlayerCommands.h): which of the command window's commands a
// hold on another player offers, from plain facts about the hero and the player.
//
// Run: ctest --test-dir <build directory> --build-config Release -R "touch_player_commands"

#include "doctest.h"

#include "UI/HUD/Touch/PlayerCommands.h"

#include <algorithm>
#include <string>

using namespace UI::Touch;

namespace
{
bool Offers(const PlayerCommandFacts& facts, PlayerCommand command)
{
    const std::vector<PlayerCommand> commands = CommandsFor(facts);
    return std::find(commands.begin(), commands.end(), command) != commands.end();
}

PlayerCommandFacts TwoGuildMasters()
{
    PlayerCommandFacts facts;
    facts.heroRank = GuildRank::Master;
    facts.playerRank = GuildRank::Master;
    facts.playerHasGuildMark = true;
    return facts;
}
} // namespace

TEST_CASE("A player with no guild, shop or party gets trade, party, whisper, follow and duel")
{
    const std::vector<PlayerCommand> commands = CommandsFor({});
    CHECK(commands == std::vector<PlayerCommand>{PlayerCommand::Trade, PlayerCommand::Party, PlayerCommand::Whisper,
                                                 PlayerCommand::Follow, PlayerCommand::Duel});
}

TEST_CASE("Add friend shows only while the friends server is up")
{
    PlayerCommandFacts facts;
    CHECK_FALSE(Offers(facts, PlayerCommand::AddFriend));
    facts.friendsAvailable = true;
    CHECK(Offers(facts, PlayerCommand::AddFriend));
}

TEST_CASE("A player selling in a shop offers the shop instead of a trade")
{
    PlayerCommandFacts facts;
    facts.playerHasShop = true;
    CHECK(Offers(facts, PlayerCommand::Shop));
    CHECK_FALSE(Offers(facts, PlayerCommand::Trade));
    CHECK_FALSE(Offers({}, PlayerCommand::Shop));
}

TEST_CASE("Only a party's leader or a hero without a party invites, and never a member")
{
    PlayerCommandFacts facts;
    facts.heroInOthersParty = true;
    CHECK_FALSE(Offers(facts, PlayerCommand::Party));
    facts = {};
    facts.playerInHeroParty = true;
    CHECK_FALSE(Offers(facts, PlayerCommand::Party));
}

TEST_CASE("A guild join request needs a hero without a guild and a guild master with a mark")
{
    PlayerCommandFacts facts;
    facts.playerRank = GuildRank::Master;
    facts.playerHasGuildMark = true;
    CHECK(Offers(facts, PlayerCommand::Guild));
    facts.playerRank = GuildRank::Member;
    CHECK_FALSE(Offers(facts, PlayerCommand::Guild));
    facts.playerRank = GuildRank::Master;
    facts.heroRank = GuildRank::Member;
    CHECK_FALSE(Offers(facts, PlayerCommand::Guild));
    facts.heroRank = GuildRank::None;
    facts.playerHasGuildMark = false;
    CHECK_FALSE(Offers(facts, PlayerCommand::Guild));
}

TEST_CASE("Alliance and hostility are between two guild masters")
{
    PlayerCommandFacts facts = TwoGuildMasters();
    CHECK(Offers(facts, PlayerCommand::Alliance));
    CHECK(Offers(facts, PlayerCommand::Hostility));
    CHECK_FALSE(Offers(facts, PlayerCommand::EndHostility));
    facts.heroRank = GuildRank::Member;
    CHECK_FALSE(Offers(facts, PlayerCommand::Alliance));
    CHECK_FALSE(Offers(facts, PlayerCommand::Hostility));
}

TEST_CASE("Hostile guilds can end their hostility, allied ones offer neither")
{
    PlayerCommandFacts facts = TwoGuildMasters();
    facts.rivals = true;
    CHECK(Offers(facts, PlayerCommand::EndHostility));
    CHECK_FALSE(Offers(facts, PlayerCommand::Hostility));
    CHECK_FALSE(Offers(facts, PlayerCommand::Alliance));
    facts.rivals = false;
    facts.allied = true;
    CHECK_FALSE(Offers(facts, PlayerCommand::Hostility));
    CHECK_FALSE(Offers(facts, PlayerCommand::Alliance));
    CHECK_FALSE(Offers(facts, PlayerCommand::EndHostility));
}

TEST_CASE("During a duel only the opponent can be picked, to end it")
{
    PlayerCommandFacts facts;
    facts.heroInDuel = true;
    CHECK_FALSE(Offers(facts, PlayerCommand::Duel));
    facts.playerIsDuelOpponent = true;
    CHECK(Offers(facts, PlayerCommand::Duel));
}

TEST_CASE("An event's map leaves out the commands it forbids")
{
    PlayerCommandFacts facts;
    facts.blockedByEvent = CommandBit(PlayerCommand::Party) | CommandBit(PlayerCommand::Trade);
    CHECK_FALSE(Offers(facts, PlayerCommand::Party));
    CHECK_FALSE(Offers(facts, PlayerCommand::Trade));
    CHECK(Offers(facts, PlayerCommand::Whisper));
}

TEST_CASE("Requests by the player's key wait for the command window's reach, the others act from afar")
{
    CHECK(NeedsToStandClose(PlayerCommand::Trade));
    CHECK(NeedsToStandClose(PlayerCommand::Party));
    CHECK(NeedsToStandClose(PlayerCommand::Duel));
    CHECK(NeedsToStandClose(PlayerCommand::Guild));
    CHECK_FALSE(NeedsToStandClose(PlayerCommand::Whisper));
    CHECK_FALSE(NeedsToStandClose(PlayerCommand::AddFriend));
    CHECK_FALSE(NeedsToStandClose(PlayerCommand::Follow));
}

TEST_CASE("Every player command's name leads back to it")
{
    for (int index = 0; index < static_cast<int>(PlayerCommand::Count); ++index)
    {
        const auto command = static_cast<PlayerCommand>(index);
        PlayerCommand back = PlayerCommand::Count;
        CHECK_FALSE(CommandName(command).empty());
        CHECK(CommandFromName(CommandName(command), back));
        CHECK(back == command);
    }
    PlayerCommand unknown = PlayerCommand::Count;
    CHECK_FALSE(CommandFromName("not_a_command", unknown));
}
