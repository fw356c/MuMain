#include "stdafx.h"

#include "UI/Inventory/JewelBankMenu.h"

#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "I18N/All.h"
#include "Network/Server/WSclient.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Dialogs/GenericMenuDialog.h"

#include <optional>
#include <string>
#include <vector>

using mu::ui::window::GenericMenuConfig;

namespace UI::JewelBank
{
namespace
{
// The layout of the packet C2 FA 00: the header (C2, size, code, sub code), the number of jewels, then one entry per
// jewel: id, item group, item number (little endian), amount (little endian) and whether it has a pack.
constexpr size_t CountOffset = 5;
constexpr size_t FirstEntryOffset = 6;
constexpr size_t EntrySize = 9;

// The numbers of jewels the menu of a jewel offers to withdraw. A pack holds 10, 20 or 30 jewels.
constexpr uint16_t WithdrawSingleCounts[] = {1, 10};
constexpr uint16_t WithdrawPackCounts[] = {10, 30};

struct Balance
{
    BYTE id = 0;
    int group = 0;
    int number = 0;
    uint32_t amount = 0;
    bool hasPack = false;
};

std::vector<Balance> g_balances;

// The jewel whose menu is open, so that the menu shows again with the new balance after a deposit or withdrawal.
std::optional<BYTE> g_openJewel;

void ShowJewelList();
void ShowJewelMenu(BYTE id);

std::wstring GetJewelName(const Balance& balance)
{
    if (ItemAttribute == nullptr || balance.group < 0 || balance.group >= MAX_ITEM_TYPE || balance.number < 0
        || balance.number >= MAX_ITEM_INDEX)
    {
        return {};
    }

    return ItemAttribute[balance.group * MAX_ITEM_INDEX + balance.number].Name;
}

std::vector<Balance> ParseBalances(std::span<const BYTE> packet)
{
    std::vector<Balance> balances;
    if (packet.size() <= CountOffset)
    {
        return balances;
    }

    const size_t count = packet[CountOffset];
    for (size_t i = 0; i < count; ++i)
    {
        const size_t offset = FirstEntryOffset + (i * EntrySize);
        if (offset + EntrySize > packet.size())
        {
            break;
        }

        Balance balance;
        balance.id = packet[offset];
        balance.group = packet[offset + 1];
        balance.number = packet[offset + 2] | (packet[offset + 3] << 8);
        balance.amount = packet[offset + 4] | (packet[offset + 5] << 8) | (packet[offset + 6] << 16)
                         | (static_cast<uint32_t>(packet[offset + 7]) << 24);
        balance.hasPack = packet[offset + 8] != 0;
        balances.push_back(balance);
    }

    return balances;
}

const Balance* FindBalance(BYTE id)
{
    for (const auto& balance : g_balances)
    {
        if (balance.id == id)
        {
            return &balance;
        }
    }

    return nullptr;
}

std::wstring Format(const wchar_t* format, const std::wstring& text, uint32_t number)
{
    wchar_t buffer[256]{};
    mu_swprintf_s(buffer, std::size(buffer), format, text.c_str(), number);
    return buffer;
}

std::wstring Format(const wchar_t* format, uint32_t number)
{
    wchar_t buffer[128]{};
    mu_swprintf_s(buffer, std::size(buffer), format, number);
    return buffer;
}

GenericMenuConfig::MenuButton CreateButton(std::wstring label, std::function<void()> onClick)
{
    GenericMenuConfig::MenuButton button;
    button.label = std::move(label);
    button.onClick = std::move(onClick);
    return button;
}

GenericMenuConfig::MenuButton CreateCloseButton(const wchar_t* label, std::function<void()> onClick)
{
    auto button = CreateButton(label, std::move(onClick));
    button.compact = true;
    return button;
}

void SendDeposit(BYTE id)
{
    if (SocketClient != nullptr)
    {
        SocketClient->ToGameServer()->SendJewelBankDeposit(id, 0);
    }
}

void SendWithdraw(BYTE id, uint16_t count, bool asPacks)
{
    if (SocketClient != nullptr)
    {
        SocketClient->ToGameServer()->SendJewelBankWithdraw(id, count, asPacks);
    }
}

void ShowJewelList()
{
    g_openJewel.reset();
    GenericMenuConfig cfg;
    cfg.id = "jewel-bank";
    cfg.title = I18N::Game::JewelBank;
    cfg.highlightTitle = true;
    cfg.lines.push_back({I18N::Game::JewelBankChooseAJewel, false});
    for (const auto& balance : g_balances)
    {
        const BYTE id = balance.id;
        cfg.buttons.push_back(CreateButton(Format(I18N::Game::JewelBankBalanceLsU, GetJewelName(balance), balance.amount),
                                           [id] { ShowJewelMenu(id); }));
    }

    auto close = [] { g_openJewel.reset(); };
    cfg.buttons.push_back(CreateCloseButton(I18N::Game::JewelBankClose, close));
    cfg.onCancel = close;
    mu::ui::window::g_pGenericMenuDialog->Show(std::move(cfg));
}

void ShowJewelMenu(BYTE id)
{
    const Balance* balance = FindBalance(id);
    if (balance == nullptr)
    {
        ShowJewelList();
        return;
    }

    g_openJewel = id;
    GenericMenuConfig cfg;
    cfg.id = "jewel-bank-jewel";
    cfg.title = GetJewelName(*balance);
    cfg.highlightTitle = true;
    cfg.lines.push_back({Format(I18N::Game::JewelBankInTheBankU, balance->amount), false});
    cfg.buttons.push_back(CreateButton(I18N::Game::JewelBankDepositAll, [id] { SendDeposit(id); }));
    for (const uint16_t count : WithdrawSingleCounts)
    {
        cfg.buttons.push_back(CreateButton(Format(I18N::Game::JewelBankWithdrawU, count),
                                           [id, count] { SendWithdraw(id, count, false); }));
    }

    if (balance->hasPack)
    {
        for (const uint16_t count : WithdrawPackCounts)
        {
            cfg.buttons.push_back(CreateButton(Format(I18N::Game::JewelBankWithdrawUAsPacks, count),
                                               [id, count] { SendWithdraw(id, count, true); }));
        }
    }

    cfg.buttons.push_back(CreateCloseButton(I18N::Game::JewelBankBack, [] { ShowJewelList(); }));
    cfg.onCancel = [] { g_openJewel.reset(); };
    mu::ui::window::g_pGenericMenuDialog->Show(std::move(cfg));
}
} // namespace

void RequestOpen()
{
    g_openJewel.reset();
    if (SocketClient != nullptr)
    {
        SocketClient->ToGameServer()->SendJewelBankOpen();
    }
}

void ReceiveBalances(std::span<const BYTE> packet)
{
    g_balances = ParseBalances(packet);
    if (mu::ui::window::g_pGenericMenuDialog == nullptr)
    {
        return;
    }

    // The inventory shows next to the menu, so that the jewels to deposit and the withdrawn ones are in sight.
    if (!g_pNewUISystem->IsVisible(mu::ui::window::INTERFACE_INVENTORY))
    {
        g_pNewUISystem->Show(mu::ui::window::INTERFACE_INVENTORY);
    }

    if (g_openJewel.has_value())
    {
        ShowJewelMenu(*g_openJewel);
        return;
    }

    ShowJewelList();
}
} // namespace UI::JewelBank
