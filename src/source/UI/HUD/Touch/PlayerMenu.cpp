#include "stdafx.h"
#include "UI/HUD/Touch/PlayerMenu.h"

#include "Camera/CameraProjection.h"
#include "Camera/CameraState.h"
#include "Core/Input/TouchInput.h"
#include "Core/Utilities/StringUtils.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Automation/Movement.h"
#include "GameLogic/Automation/QuickAttack.h"
#include "GameLogic/Combat/DuelMgr.h"
#include "GameLogic/Events/w_CursedTemple.h"
#include "GameLogic/Items/PersonalShopTitleImp.h"
#include "GameLogic/Social/PartyManager.h"
#include "Guild/GuildTypes.h"
#include "I18N/All.h"
#include "UI/Core/WindowSystem.h"
#include "UI/HUD/CommandWindow.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/RmlBridge/RmlSyncField.h"
#include "World/MapInfra/MapManager.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cwchar>

extern EGameScene SceneFlag;

namespace UI::Touch
{
namespace
{
using mu::ui::window::IsPress;

// After the touch HUD (100), before the item popover (110).
constexpr int ExtensionOrder = 105;
constexpr const char* DocumentName = "touch_player_menu.rml";
constexpr const char* PanelId = "pm_panel";
// Over the HUD and the windows, as the item popover, under the tooltips and the confirm dialogs.
constexpr UI::RmlBridge::DocumentPlacement Placements[] = {
    {DocumentName, 8.44f, UI::RmlBridge::DocumentScene::Main},
};
// The gap between the player and the menu, and the menu's least distance from the screen's edges, in px.
constexpr float PlayerGap = 48.f;
constexpr float ScreenMargin = 6.f;
// How far above the player's feet the menu centres on: about the chest of a standing character.
constexpr float ChestHeight = 120.f;
// A command the window gives only within its reach: how long the hero tries to walk there, and how often it plans.
constexpr auto ApproachTimeout = std::chrono::seconds(10);
constexpr auto ApproachReplan = std::chrono::milliseconds(300);

PlayerMenu g_menu;

struct Registrar
{
    Registrar()
    {
        mu::ui::RegisterUiExtension(&g_menu, ExtensionOrder);
    }
};
const Registrar g_registrar;

Rml::String Narrow(const wchar_t* text)
{
    return StringUtils::WideToNarrow(text);
}

// The command window's button labels.
const wchar_t* LabelOf(PlayerCommand command)
{
    switch (command)
    {
    case PlayerCommand::Trade:
        return I18N::Game::Trade;
    case PlayerCommand::Shop:
        return I18N::Game::Buy1124;
    case PlayerCommand::Party:
        return I18N::Game::Party;
    case PlayerCommand::Whisper:
        return I18N::Game::Whisper;
    case PlayerCommand::Guild:
        return I18N::Game::Guild;
    case PlayerCommand::Alliance:
        return I18N::Game::Alliance;
    case PlayerCommand::Hostility:
        return I18N::Game::HostilityGuild;
    case PlayerCommand::EndHostility:
        return I18N::Game::SuspendHostilities;
    case PlayerCommand::AddFriend:
        return I18N::Game::AddFriend;
    case PlayerCommand::Follow:
        return I18N::Game::Follow;
    case PlayerCommand::Duel:
        return I18N::Game::Duel;
    case PlayerCommand::Count:
        break;
    }
    return L"";
}

// The command window's own command, for the event rules that read it (CursedTemple::GetInterfaceState).
COMMAND_TYPE WindowCommandOf(PlayerCommand command)
{
    switch (command)
    {
    case PlayerCommand::Trade:
        return COMMAND_TRADE;
    case PlayerCommand::Shop:
        return COMMAND_PURCHASE;
    case PlayerCommand::Party:
        return COMMAND_PARTY;
    case PlayerCommand::Whisper:
        return COMMAND_WHISPER;
    case PlayerCommand::Guild:
        return COMMAND_GUILD;
    case PlayerCommand::Alliance:
        return COMMAND_GUILDUNION;
    case PlayerCommand::Hostility:
        return COMMAND_RIVAL;
    case PlayerCommand::EndHostility:
        return COMMAND_RIVALOFF;
    case PlayerCommand::AddFriend:
        return COMMAND_ADD_FRIEND;
    case PlayerCommand::Follow:
        return COMMAND_FOLLOW;
    case PlayerCommand::Duel:
        return COMMAND_BATTLE;
    case PlayerCommand::Count:
        break;
    }
    return COMMAND_NONE;
}

GuildRank RankOf(BYTE guildStatus)
{
    if (guildStatus == static_cast<BYTE>(G_NONE))
        return GuildRank::None;
    return guildStatus == G_MASTER ? GuildRank::Master : GuildRank::Member;
}

std::uint32_t CommandsBlockedByEvent()
{
    std::uint32_t blocked = 0;
    for (int index = 0; index < static_cast<int>(PlayerCommand::Count); ++index)
    {
        const auto command = static_cast<PlayerCommand>(index);
        if (!g_CursedTemple->GetInterfaceState(static_cast<int>(mu::ui::window::INTERFACE_COMMAND),
                                               WindowCommandOf(command)))
            blocked |= CommandBit(command);
    }
    return blocked;
}

PlayerCommandFacts FactsFor(int characterIndex, CHARACTER& player)
{
    PlayerCommandFacts facts;
    facts.heroRank = RankOf(Hero->GuildStatus);
    facts.playerRank = RankOf(player.GuildStatus);
    facts.playerHasGuildMark = player.GuildMarkIndex >= 0;
    facts.allied = player.GuildRelationShip == GR_UNION || player.GuildRelationShip == GR_UNIONMASTER;
    facts.rivals = player.GuildRelationShip == GR_RIVAL || player.GuildRelationShip == GR_RIVALUNION;
    facts.playerHasShop = IsShopInViewport(&player);
    facts.heroInOthersParty = PartyNumber > 0 && wcscmp(Party[0].Name, Hero->ID) != 0;
    facts.playerInHeroParty = g_pPartyManager->IsPartyMember(characterIndex);
    facts.friendsAvailable = g_pWindowMgr->IsServerEnable() == TRUE;
    facts.heroInDuel = g_DuelMgr.IsDuelEnabled() == TRUE;
    facts.playerIsDuelOpponent = facts.heroInDuel && g_DuelMgr.IsDuelPlayer(&player, DUEL_ENEMY) == TRUE;
    facts.blockedByEvent = CommandsBlockedByEvent();
    return facts;
}

// The index of the player with that key while the menu can act on them; -1 otherwise.
int MenuPlayerIndex(int playerKey)
{
    if (playerKey < 0)
        return -1;
    const int index = FindCharacterIndex(playerKey);
    return OffersPlayerMenu(index) ? index : -1;
}

// Within the command window's reach (CCommandWindow::RunCommand).
bool WithinCommandReach(const CHARACTER& player)
{
    return std::abs(player.PositionX - Hero->PositionX) <= MAX_DISTANCE_TILE &&
           std::abs(player.PositionY - Hero->PositionY) <= MAX_DISTANCE_TILE;
}

// The command window's own code for the command, as its click on the player runs it.
void RunCommand(PlayerCommand command, int characterIndex)
{
    mu::ui::window::CCommandWindow* window = g_pCommandWindow;
    CHARACTER* player = &CharactersClient[characterIndex];
    switch (command)
    {
    case PlayerCommand::Trade:
        window->CommandTrade(player);
        break;
    case PlayerCommand::Shop:
        window->CommandPurchase(player);
        break;
    case PlayerCommand::Party:
        window->CommandParty(player->Key);
        break;
    case PlayerCommand::Whisper:
        // The name goes in the chat line's whisper field, and the chat line opens for the message.
        window->CommandWhisper(player);
        if (!g_pNewUISystem->IsVisible(mu::ui::window::INTERFACE_CHATINPUTBOX))
            Core::Input::Touch::PressKeyNextFrame(VK_RETURN);
        break;
    case PlayerCommand::Guild:
        window->CommandGuild(player);
        break;
    case PlayerCommand::Alliance:
        window->CommandGuildUnion(player);
        break;
    case PlayerCommand::Hostility:
        window->CommandGuildRival(player);
        break;
    case PlayerCommand::EndHostility:
        window->CommandCancelGuildRival(player);
        break;
    case PlayerCommand::AddFriend:
        window->CommandAddFriend(player);
        break;
    case PlayerCommand::Follow:
        window->CommandFollow(characterIndex);
        break;
    case PlayerCommand::Duel:
        window->CommandDual(player);
        break;
    case PlayerCommand::Count:
        break;
    }
}

void SayUnreachable(const CHARACTER& player)
{
    wchar_t text[128] = {};
    mu_swprintf(text, I18N::Game::TouchPlayerUnreachable, player.ID);
    g_pSystemLogBox->AddText(text, mu::ui::window::TYPE_ERROR_MESSAGE);
}

bool InWorld()
{
    return Core::Input::Touch::IsEnabled() && SceneFlag == MAIN_SCENE && Hero != nullptr && g_pNewUISystem != nullptr &&
           g_pCommandWindow != nullptr;
}
} // namespace

bool OffersPlayerMenu(int characterIndex)
{
    if (Hero == nullptr || characterIndex < 0 || characterIndex >= MAX_CHARACTERS_CLIENT)
        return false;
    if (::IsStrifeMap(gMapManager.WorldActive) || GameLogic::Automation::IsPlayerAttackMode())
        return false;
    const CHARACTER& player = CharactersClient[characterIndex];
    // The players the command window acts on (CCommandWindow::RunCommand), not the Christmas event's costumes.
    const int subType = player.Object.SubType;
    const bool eventCostume = subType == MODEL_XMAS_EVENT_CHA_DEER || subType == MODEL_XMAS_EVENT_CHA_SNOWMAN ||
                              subType == MODEL_XMAS_EVENT_CHA_SSANTA;
    return player.Object.Live && player.Object.Kind == KIND_PLAYER && &player != Hero &&
           (player.Object.Type == MODEL_PLAYER || player.Change) && !eventCostume;
}

void OpenPlayerMenu(int characterIndex)
{
    g_menu.Open(characterIndex);
}

void OnWorldPressed()
{
    g_menu.CancelWalk();
}

bool ClosePlayerMenu()
{
    return g_menu.Close();
}

std::span<const UI::RmlBridge::DocumentPlacement> PlayerMenu::DocumentPlacements() const
{
    return Placements;
}

void PlayerMenu::OnContextReleasing(Rml::Context& /*context*/)
{
    Release();
}

void PlayerMenu::OnWindowSystemReleased()
{
    Release();
}

void PlayerMenu::Release()
{
    m_playerKey = -1;
    m_pendingOpenKey = -1;
    m_pendingCommand.reset();
    m_pendingClose = false;
    m_approach.reset();
    m_view.Release();
}

void PlayerMenu::BindModel(Rml::DataModelConstructor& constructor, Model& model)
{
    auto button = constructor.RegisterStruct<PlayerMenuButton>();
    button.RegisterMember("command", &PlayerMenuButton::command);
    button.RegisterMember("label", &PlayerMenuButton::label);
    constructor.RegisterArray<std::vector<PlayerMenuButton>>();

    constructor.Bind("open", &model.open);
    constructor.Bind("left", &model.left);
    constructor.Bind("top", &model.top);
    constructor.Bind("name", &model.name);
    constructor.Bind("guild", &model.guild);
    constructor.Bind("buttons", &model.buttons);
    constructor.Bind("close_label", &model.closeLabel);

    constructor.BindEventCallback("player_menu_act",
                                  [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                                  {
                                      PlayerCommand command = PlayerCommand::Count;
                                      if (!arguments.empty() &&
                                          CommandFromName(arguments[0].Get<Rml::String>(), command))
                                          m_pendingCommand = command;
                                  });
    constructor.BindEventCallback("player_menu_close", [this](Rml::DataModelHandle, Rml::Event&,
                                                              const Rml::VariantList&) { m_pendingClose = true; });
}

bool PlayerMenu::TakesWindowMouseInput()
{
    if (!InWorld())
    {
        m_pendingOpenKey = -1;
        if (m_playerKey >= 0 || m_approach)
            Release();
        return false;
    }

    if (m_pendingClose)
        Hide();
    if (m_pendingCommand)
        Choose(*m_pendingCommand);
    if (const int index = MenuPlayerIndex(m_pendingOpenKey); index >= 0)
        Show(index);
    m_pendingClose = false;
    m_pendingCommand.reset();
    m_pendingOpenKey = -1;

    StepApproach();
    Sync();
    // A tap anywhere but on the menu closes it, and goes on to what it tapped.
    if (m_playerKey >= 0 && IsPress(VK_LBUTTON) && !UI::RmlBridge::IsPointerOver(m_view.Document()))
        Hide();
    return false;
}

void PlayerMenu::Open(int characterIndex)
{
    // Asked from the touch input; the menu opens with the next frame's UI work.
    if (OffersPlayerMenu(characterIndex))
        m_pendingOpenKey = CharactersClient[characterIndex].Key;
}

void PlayerMenu::Show(int characterIndex)
{
    if (!m_view.Ensure())
        return;
    m_approach.reset();
    m_playerKey = CharactersClient[characterIndex].Key;
    // Off screen until placed next to the player, once its size is known.
    SyncField(m_view.Binder(), &Model::left, "left", -2000.f);
    SyncField(m_view.Binder(), &Model::open, "open", true);
    SyncContent(characterIndex);
}

void PlayerMenu::Hide()
{
    m_playerKey = -1;
    if (m_view.IsBuilt())
        SyncField(m_view.Binder(), &Model::open, "open", false);
}

bool PlayerMenu::Close()
{
    if (m_playerKey < 0)
        return false;
    Hide();
    return true;
}

void PlayerMenu::CancelWalk()
{
    m_approach.reset();
}

void PlayerMenu::Sync()
{
    if (!m_view.IsBuilt())
        return;
    if (m_playerKey >= 0)
    {
        const int index = MenuPlayerIndex(m_playerKey);
        if (index >= 0)
        {
            SyncContent(index);
            Place(index);
        }
        else
        {
            Hide();
        }
    }
    UI::RmlBridge::SyncDocumentVisibility(m_view.Document(), m_view.GetModel().open);
}

void PlayerMenu::SyncContent(int characterIndex)
{
    CHARACTER& player = CharactersClient[characterIndex];
    std::vector<PlayerMenuButton> buttons;
    for (const PlayerCommand command : CommandsFor(FactsFor(characterIndex, player)))
        buttons.push_back({Rml::String(CommandName(command)), Narrow(LabelOf(command))});
    Model& model = m_view.GetModel();
    if (model.buttons != buttons)
    {
        model.buttons = std::move(buttons);
        m_view.MarkDirty("buttons");
    }
    const bool hasGuild = player.GuildMarkIndex >= 0 && player.GuildMarkIndex < MAX_MARKS;
    auto& binder = m_view.Binder();
    SyncField(binder, &Model::name, "name", Narrow(player.ID));
    SyncField(binder, &Model::guild, "guild",
              hasGuild ? Narrow(GuildMark[player.GuildMarkIndex].GuildName) : Rml::String());
    SyncField(binder, &Model::closeLabel, "close_label", Narrow(I18N::Game::TouchItemClose));
}

// Beside the player, on the side of the screen with more room, its middle level with the player's chest, kept on the
// screen.
void PlayerMenu::Place(int characterIndex)
{
    Rml::ElementDocument* document = m_view.Document();
    Rml::Element* panel = document != nullptr ? document->GetElementById(PanelId) : nullptr;
    if (panel == nullptr || WindowWidth == 0 || WindowHeight == 0)
        return;
    const Rml::Vector2f size = panel->GetBox().GetSize(Rml::BoxArea::Border);
    const Rml::Vector2i screen = document->GetContext()->GetDimensions();
    if (size.x <= 0.f || size.y <= 0.f)
        return;

    vec3_t chest;
    VectorCopy(CharactersClient[characterIndex].Object.Position, chest);
    chest[2] += ChestHeight;
    float windowX = 0.f, windowY = 0.f;
    if (!CameraProjection::WorldToWindowPixel(g_Camera, chest, &windowX, &windowY))
        return;
    const float x = windowX * static_cast<float>(screen.x) / static_cast<float>(WindowWidth);
    const float y = windowY * static_cast<float>(screen.y) / static_cast<float>(WindowHeight);

    const bool onLeft = x > static_cast<float>(screen.x) / 2.f;
    float left = onLeft ? x - PlayerGap - size.x : x + PlayerGap;
    float top = y - size.y / 2.f;
    left = std::clamp(left, ScreenMargin, std::max(ScreenMargin, static_cast<float>(screen.x) - size.x - ScreenMargin));
    top = std::clamp(top, ScreenMargin, std::max(ScreenMargin, static_cast<float>(screen.y) - size.y - ScreenMargin));
    SyncField(m_view.Binder(), &Model::left, "left", std::round(left));
    SyncField(m_view.Binder(), &Model::top, "top", std::round(top));
}

// A tapped command runs at once, or once the hero stands within the command window's reach.
void PlayerMenu::Choose(PlayerCommand command)
{
    const int index = MenuPlayerIndex(m_playerKey);
    const int playerKey = m_playerKey;
    Hide();
    if (index < 0)
        return;
    if (!NeedsToStandClose(command) || WithinCommandReach(CharactersClient[index]))
    {
        RunCommand(command, index);
        return;
    }
    const Clock::time_point now = Clock::now();
    m_approach = Approach{command, playerKey, now + ApproachTimeout, now};
}

void PlayerMenu::StepApproach()
{
    if (!m_approach)
        return;
    const int index = MenuPlayerIndex(m_approach->playerKey);
    if (index < 0)
    {
        m_approach.reset();
        return;
    }
    const CHARACTER& player = CharactersClient[index];
    if (WithinCommandReach(player))
    {
        const PlayerCommand command = m_approach->command;
        m_approach.reset();
        RunCommand(command, index);
        return;
    }
    const Clock::time_point now = Clock::now();
    if (now >= m_approach->giveUpAt)
    {
        SayUnreachable(player);
        m_approach.reset();
        return;
    }
    if (now < m_approach->nextWalkAt)
        return;
    m_approach->nextWalkAt = now + ApproachReplan;
    if (GameLogic::Automation::WalkTo(player.PositionX, player.PositionY) == GameLogic::Automation::MoveResult::NoPath)
    {
        SayUnreachable(player);
        m_approach.reset();
    }
}
} // namespace UI::Touch
