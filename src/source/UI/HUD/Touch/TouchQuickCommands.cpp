#include "stdafx.h"
#include "UI/HUD/Touch/TouchQuickCommands.h"

#include "Core/Utilities/StringUtils.h"
#include "GameLogic/Commands/ChatCommandCatalog.h"
#include "I18N/All.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Dialogs/ChatCommandWindow.h"
#include "UI/Dialogs/GenericConfirmDialog.h"

#include <algorithm>

namespace UI::Touch::QuickCommands
{
namespace
{
enum class Kind
{
    // Sent at once.
    Send,
    // Sent once the player confirms.
    Confirm,
    // The chat commands window opens on it, for its values.
    OpenWindow,
};

struct QuickCommand
{
    std::string_view id;
    // The command the server knows (OpenMU's chat command plug-ins), as typed.
    const wchar_t* command;
    const wchar_t* const* label;
    Kind kind;
    // The question a Confirm command asks.
    const wchar_t* const* question;
};

// The server's commands (OpenMU: ResetChatCommandPlugIn, AutoResetChatCommandPlugIn, AutoStatChatCommandPlugIn,
// AutoPickChatCommandPlugIn, OfflineStoreChatCommandPlugIn, OfflineLevelingChatCommandPlugIn,
// RouletteChatCommandPlugIn, DailyRewardChatCommandPlugIn). The labels are the I18N texts, read when shown so a
// language change applies.
const QuickCommand Commands[] = {
    {"reset", L"/reset", &I18N::Game::TouchQuickReset, Kind::Confirm, &I18N::Game::TouchQuickResetConfirm},
    {"autoreset", L"/autoreset", &I18N::Game::TouchQuickAutoReset, Kind::Send, nullptr},
    {"autopoints", L"/auto", &I18N::Game::TouchQuickAutoPoints, Kind::OpenWindow, nullptr},
    {"pick", L"/pick", &I18N::Game::TouchQuickPick, Kind::Send, nullptr},
    {"offstore", L"/offstore", &I18N::Game::TouchQuickOfflineStore, Kind::Confirm,
     &I18N::Game::TouchQuickOfflineStoreConfirm},
    {"offlevel", L"/offlevel", &I18N::Game::TouchQuickOfflineLeveling, Kind::Confirm,
     &I18N::Game::TouchQuickOfflineLevelingConfirm},
    {"roulette", L"/roleta", &I18N::Game::TouchQuickRoulette, Kind::Send, nullptr},
    {"daily", L"/recompensa", &I18N::Game::TouchQuickDailyReward, Kind::Send, nullptr},
};

bool IsOffered(const wchar_t* command)
{
    const auto& offered = GameLogic::Commands::Catalog().GetCommands();
    return std::ranges::any_of(offered,
                               [command](const GameLogic::Commands::ChatCommand& c) { return c.Command == command; });
}

const QuickCommand* Find(std::string_view id)
{
    for (const QuickCommand& quick : Commands)
    {
        if (quick.id == id)
            return &quick;
    }
    return nullptr;
}

void AskThenSend(const QuickCommand& quick)
{
    mu::ui::window::GenericDialogConfig config;
    config.showCancel = true;
    config.primaryLabel = *quick.label;
    config.lines = {{*quick.question, true}};
    config.onPrimary = [command = std::wstring(quick.command)]
    { GameLogic::Commands::ChatCommandCatalog::Execute(command); };
    mu::ui::window::g_pGenericConfirmDialog->Show(std::move(config));
}
} // namespace

std::vector<QuickCommandRow> Available()
{
    std::vector<QuickCommandRow> rows;
    for (const QuickCommand& quick : Commands)
    {
        if (IsOffered(quick.command))
            rows.push_back({Rml::String(quick.id), StringUtils::WideToNarrow(*quick.label)});
    }
    return rows;
}

void Run(std::string_view id)
{
    const QuickCommand* quick = Find(id);
    if (quick == nullptr || !IsOffered(quick->command))
        return;
    switch (quick->kind)
    {
    case Kind::Send:
        GameLogic::Commands::ChatCommandCatalog::Execute(quick->command);
        break;
    case Kind::Confirm:
        AskThenSend(*quick);
        break;
    case Kind::OpenWindow:
        if (mu::ui::window::CChatCommandWindow* window = g_pChatCommandWindow)
            window->OpenOnCommand(quick->command);
        break;
    }
}
} // namespace UI::Touch::QuickCommands
