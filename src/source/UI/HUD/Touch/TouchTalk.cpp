#include "stdafx.h"
#include "UI/HUD/Touch/TouchTalk.h"

#include "Core/Input/TouchTalkLog.h"
#include "Core/Utilities/StringUtils.h"
#include "Data/GameData/MonsterData/MonsterDatabase.h"
#include "Data/GameData/MonsterData/MonsterSetup.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "GameLogic/Monsters/MonsterSetupApply.h"
#include "Input/Selection.h"
#include "UI/Core/WindowSystem.h"
#include "UI/HUD/Touch/TalkTargetPicker.h"
#include "World/GameMaps/MonsterSpawnWorld.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <vector>

namespace UI::Touch::Talk
{
namespace
{
using Clock = TalkTargetPicker::Clock;
namespace Window = mu::ui::window;

// How often the NPCs round the hero are looked at again: they barely move, and each needs its setup.
constexpr auto ScanInterval = std::chrono::milliseconds(200);

// The windows an NPC's talk opens (the server's answer, a quest, a talk step's dialog): while one is
// open the hero is talking, and the button neither talks again nor closes it.
constexpr std::array NpcWindows = {
    Window::INTERFACE_NPCQUEST,
    Window::INTERFACE_STORAGE,
    Window::INTERFACE_MIXINVENTORY,
    Window::INTERFACE_NPCSHOP,
    Window::INTERFACE_NPCBREEDER,
    Window::INTERFACE_DEVILSQUARE,
    Window::INTERFACE_BLOODCASTLE,
    Window::INTERFACE_NPCGUILDMASTER,
    Window::INTERFACE_GUARDSMAN,
    Window::INTERFACE_SENATUS,
    Window::INTERFACE_GATEKEEPER,
    Window::INTERFACE_KANTURU2ND_ENTERNPC,
    Window::INTERFACE_CURSEDTEMPLE_NPC,
    Window::INTERFACE_GOLD_BOWMAN,
    Window::INTERFACE_GOLD_BOWMAN_LENA,
    Window::INTERFACE_LUCKYCOIN_REGISTRATION,
    Window::INTERFACE_EXCHANGE_LUCKYCOIN,
    Window::INTERFACE_DUELWATCH,
    Window::INTERFACE_DOPPELGANGER_NPC,
    Window::INTERFACE_EMPIREGUARDIAN_NPC,
    Window::INTERFACE_NPC_DIALOGUE,
    Window::INTERFACE_UNITEDMARKETPLACE_NPC_JULIA,
    Window::INTERFACE_GENERIC_CONFIRM_DIALOG,
    Window::INTERFACE_GENERIC_MENU_DIALOG,
};

TalkTargetPicker g_picker;
Clock::time_point g_nextScan{};
std::vector<TalkCandidate> g_candidates;

bool InWorld()
{
    return SceneFlag == MAIN_SCENE && Hero != nullptr && g_pNewUISystem != nullptr;
}

bool IsNpcWindowOpen()
{
    return std::ranges::any_of(NpcWindows,
                               [](Window::INTERFACE_LIST window) { return g_pNewUISystem->IsVisible(window); });
}

int TilesFromHero(const CHARACTER& character)
{
    return std::max(std::abs(character.PositionX - Hero->PositionX), std::abs(character.PositionY - Hero->PositionY));
}

// An NPC a click could talk to now: alive, shown, pointable, not hidden by Crywolf, not inside a
// house the hero is outside of (Input::Selection's rules), and its data lets it talk (talks) and lets
// the button offer it (touchTalk: not the town guards).
bool IsTalkable(const CHARACTER& character)
{
    const OBJECT& object = character.Object;
    if (&character == Hero || object.Kind != KIND_NPC || !object.Live || object.Alpha <= 0.f || character.Dead != 0)
        return false;
    if (!character.m_bIsSelected || g_isCharacterBuff((&object), eBuff_CrywolfNPCHide))
        return false;
    if (!Input::Selection::CanPickFromHeroTile(object))
        return false;
    const Data::Monsters::MonsterDefinition* entry = g_MonsterDatabase.Find(character.MonsterIndex);
    if (entry == nullptr)
        return false;
    const Data::Monsters::MonsterSetup setup =
        GameLogic::Monsters::Setup::SetupNow(*entry, World::Monsters::GetSpawnWorld());
    return setup.talks.value_or(true) && setup.touchTalk.value_or(true);
}

void ScanNpcs()
{
    const int reach = TalkTargetPicker::Settings{}.leaveTiles;
    g_candidates.clear();
    for (int index = 0; index < MAX_CHARACTERS_CLIENT; ++index)
    {
        const CHARACTER& character = CharactersClient[index];
        // The distance first: it is cheap, and few NPCs are near.
        if (character.Object.Kind != KIND_NPC)
            continue;
        const int distance = TilesFromHero(character);
        if (distance <= reach && IsTalkable(character))
            g_candidates.push_back({index, distance});
    }
}

std::string NameOf(int index)
{
    return StringUtils::WideToNarrow(CharactersClient[index].ID);
}
} // namespace

std::string OfferedName()
{
    if (!InWorld())
    {
        Reset();
        return {};
    }
    if (IsNpcWindowOpen())
        g_picker.TalkAnswered();

    const Clock::time_point now = Clock::now();
    if (now >= g_nextScan)
    {
        g_nextScan = now + ScanInterval;
        ScanNpcs();
        g_picker.Update(g_candidates, Hero->SafeZone, now);
    }
    const std::optional<int> offered = g_picker.Offered();
    return offered ? NameOf(*offered) : std::string();
}

bool Press()
{
    if (!InWorld() || !g_picker.Offered())
        return false;
    if (IsNpcWindowOpen() || Hero->Dead > 0)
        return true;

    const std::optional<int> target = g_picker.Tap(Clock::now());
    if (!target || !IsTalkable(CharactersClient[*target]))
        return true;
    const CHARACTER& npc = CharactersClient[*target];
    Core::Input::Touch::LogNpcTalk("Talk button: NPC {} (number {}) {} at {} tiles", *target,
                                   static_cast<int>(npc.MonsterIndex), NameOf(*target), TilesFromHero(npc));
    // As a click: it ends following a player.
    g_iFollowCharacter = -1;
    TalkToNpc(*target);
    return true;
}

void Reset()
{
    g_picker.Reset();
    g_candidates.clear();
    g_nextScan = {};
}
} // namespace UI::Touch::Talk
