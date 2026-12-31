#include "stdafx.h"

#include "UI/Inventory/ItemBankWindow.h"

#include "Audio/DSPlaySound.h"
#include "Core/Input/TouchInput.h"
#include "Core/Utilities/StringUtils.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ZzzInventory.h"
#include "I18N/All.h"
#include "Network/Server/WSclient.h"
#include "UI/Core/WindowManager.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Inventory/ItemModelScale.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlElementBox.h"
#include "UI/RmlBridge/RmlNativeTextSize.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/RmlBridge/RmlSyncField.h"

#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <string>

using namespace mu::ui::window;

namespace
{
// The layout of the packet C2 FA 00: the header (C2, size, code, sub code), the number of items,
// then one entry per item: its id, group, number (little endian), amount (little endian), whether
// it has a pack and its level.
constexpr size_t CountOffset = 5;
constexpr size_t FirstEntryOffset = 6;
constexpr size_t EntrySize = 10;

// The count with which the server withdraws as many as there are, as far as the inventory has space.
constexpr uint16_t WithdrawMaximumCount = 0xFFFF;
// The most the touch amount asks for in one request: one less, which the server reads as a count.
constexpr uint32_t TouchAmountMaximum = WithdrawMaximumCount - 1;

std::vector<CItemBankWindow::Balance> ParseBalances(std::span<const BYTE> packet)
{
    std::vector<CItemBankWindow::Balance> balances;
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

        // The id is the item's position in the list, which is also its index here.
        CItemBankWindow::Balance balance;
        balance.group = packet[offset + 1];
        balance.number = packet[offset + 2] | (packet[offset + 3] << 8);
        balance.amount = packet[offset + 4] | (packet[offset + 5] << 8) | (packet[offset + 6] << 16)
                         | (static_cast<uint32_t>(packet[offset + 7]) << 24);
        balance.hasPack = packet[offset + 8] != 0;
        balance.level = packet[offset + 9];
        balances.push_back(balance);
    }

    return balances;
}

bool HasItemType(const CItemBankWindow::Balance& balance)
{
    return balance.group >= 0 && balance.group < MAX_ITEM_TYPE && balance.number >= 0 &&
           balance.number < MAX_ITEM_INDEX;
}

int ItemTypeOf(const CItemBankWindow::Balance& balance)
{
    return balance.group * MAX_ITEM_INDEX + balance.number;
}

std::wstring Format(const wchar_t* format, uint32_t number)
{
    wchar_t buffer[128]{};
    mu_swprintf_s(buffer, std::size(buffer), format, number);
    return buffer;
}

std::wstring Format(const wchar_t* format, uint32_t number, const std::wstring& text)
{
    wchar_t buffer[256]{};
    mu_swprintf_s(buffer, std::size(buffer), format, number, text.c_str());
    return buffer;
}

// With the touch controls on: how much of its box an item takes at most.
constexpr float TouchIconShare = 0.95f;

// Where an item stands in the middle of its box, with cells no larger than `largestPitch`.
UI::Items::ItemSlot TouchIconSlot(const Rml::Vector2f& box, int itemType, float largestPitch)
{
    const ITEM_ATTRIBUTE& attribute = ItemAttribute[itemType];
    UI::Items::ItemSlot slot = UI::Items::CentreItemInBox(box.x * TouchIconShare, box.y * TouchIconShare,
                                                          attribute.Width, attribute.Height, largestPitch);
    slot.left += box.x * (1.f - TouchIconShare) / 2.f;
    slot.top += box.y * (1.f - TouchIconShare) / 2.f;
    return slot;
}

Rml::String Narrow(const std::wstring& text)
{
    return StringUtils::WideToNarrow(text.c_str());
}
} // namespace

CItemBankWindow::CItemBankWindow()
    : m_View("item_bank", [this](Rml::DataModelConstructor& c, ItemBankRmlModel& model) { BindModel(c, model); },
             {{"Data/Interface/RmlUi/item_bank.rml"}}, {.stacking = UI::RmlBridge::ThemedStacking::Front})
{
}

CItemBankWindow::~CItemBankWindow()
{
    Release();
}

bool CItemBankWindow::Create(CManager* manager)
{
    if (manager == nullptr)
    {
        return false;
    }

    m_Manager = manager;
    m_Manager->AddUIObj(INTERFACE_ITEM_BANK, this);
    m_View.Ensure();
    Show(false);
    return true;
}

void CItemBankWindow::Release()
{
    m_ItemTarget.Disable();
    m_View.Release();
    if (m_Manager != nullptr)
    {
        m_Manager->RemoveUIObj(this);
        m_Manager = nullptr;
    }
}

void CItemBankWindow::BindModel(Rml::DataModelConstructor& c, ItemBankRmlModel& model)
{
    c.Bind("text_px", &model.textPx);
    c.Bind("bold_text_px", &model.boldTextPx);
    c.Bind("title", &model.title);
    c.Bind("detail_open", &model.detailOpen);
    c.Bind("detail_line", &model.detailLine);

    auto row = c.RegisterStruct<ItemBankRowEntry>();
    row.RegisterMember("index", &ItemBankRowEntry::index);
    row.RegisterMember("name", &ItemBankRowEntry::name);
    row.RegisterMember("count", &ItemBankRowEntry::count);
    c.RegisterArray<std::vector<ItemBankRowEntry>>();
    c.Bind("rows", &model.rows);

    auto button = c.RegisterStruct<ItemBankButtonEntry>();
    button.RegisterMember("action", &ItemBankButtonEntry::action);
    button.RegisterMember("label", &ItemBankButtonEntry::label);
    button.RegisterMember("checked", &ItemBankButtonEntry::checked);
    c.RegisterArray<std::vector<ItemBankButtonEntry>>();
    c.Bind("buttons", &model.buttons);
    c.Bind("touch", &model.touch);
    c.Bind("touch_amount", &model.touchAmount);
    c.Bind("amount_text", &model.amountText);
    c.Bind("amount_label", &model.amountLabel);
    c.Bind("step_all_label", &model.stepAllLabel);

    c.BindEventCallback("window_close", [](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
                        { g_pNewUISystem->Hide(INTERFACE_ITEM_BANK); });
    c.BindEventCallback("itembank_select",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                        {
                            const int index = arguments.size() == 1 ? arguments[0].Get<int>(-1) : -1;
                            if (index >= 0 && index < static_cast<int>(m_Balances.size()))
                            {
                                PlayBuffer(SOUND_CLICK01);
                                m_Selected = index;
                                m_AsPacks = false;
                                SetTouchAmount(1);
                            }
                        });
    c.BindEventCallback("itembank_press",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                        {
                            if (arguments.size() == 1)
                            {
                                Press(arguments[0].Get<int>(0));
                            }
                        });
}

void CItemBankWindow::SetBalances(std::vector<Balance> balances)
{
    m_Balances = std::move(balances);
    if (m_Selected >= static_cast<int>(m_Balances.size()))
    {
        m_Selected = -1;
    }

    if (!IsVisible())
    {
        g_pNewUISystem->Show(INTERFACE_ITEM_BANK);
    }
}

void CItemBankWindow::ClosingProcess()
{
    m_Selected = -1;
    m_AsPacks = false;
}

int CItemBankWindow::BalanceOf(const ITEM& item) const
{
    for (size_t i = 0; i < m_Balances.size(); ++i)
    {
        const Balance& balance = m_Balances[i];
        if (item.Type == balance.group * MAX_ITEM_INDEX + balance.number && item.Level == balance.level)
        {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool CItemBankWindow::DepositOne(const ITEM& item)
{
    const int id = BalanceOf(item);
    if (id < 0 || SocketClient == nullptr)
    {
        return false;
    }

    // The server deposits up to the count, from the inventory's items of that kind.
    SocketClient->ToGameServer()->SendJewelBankDeposit(static_cast<BYTE>(id), 1);
    PlayBuffer(SOUND_CLICK01);
    return true;
}

const CItemBankWindow::Balance* CItemBankWindow::SelectedBalance() const
{
    return m_Selected >= 0 && m_Selected < static_cast<int>(m_Balances.size()) ? &m_Balances[m_Selected] : nullptr;
}

std::wstring CItemBankWindow::ItemName(const Balance& balance) const
{
    if (!HasItemType(balance))
    {
        return {};
    }

    // The client's own name of the item of that level, e.g. "Box of Kundun +5" for the box of level 12.
    return GetItemName(ItemTypeOf(balance), balance.level);
}

void CItemBankWindow::Press(int action)
{
    const Balance* balance = SelectedBalance();
    if (balance == nullptr || SocketClient == nullptr)
    {
        return;
    }

    PlayBuffer(SOUND_CLICK01);
    const auto id = static_cast<BYTE>(m_Selected);
    switch (action)
    {
    case ActionWithdraw1:
    case ActionWithdraw10:
    case ActionWithdraw20:
    case ActionWithdraw30:
        SocketClient->ToGameServer()->SendJewelBankWithdraw(id, static_cast<uint16_t>(action),
                                                            m_AsPacks && balance->hasPack);
        break;
    case ActionWithdrawMax:
        SocketClient->ToGameServer()->SendJewelBankWithdraw(id, WithdrawMaximumCount, m_AsPacks && balance->hasPack);
        break;
    case ActionDepositAll:
        SocketClient->ToGameServer()->SendJewelBankDeposit(id, 0);
        break;
    case ActionTogglePacks:
        m_AsPacks = !m_AsPacks && balance->hasPack;
        break;
    case ActionBack:
        m_Selected = -1;
        m_AsPacks = false;
        break;
    case ActionStep1:
    case ActionStep10:
        SetTouchAmount(action == ActionStep1 ? 1 : 10);
        break;
    case ActionStepAll:
        SetTouchAmount(balance->amount);
        break;
    case ActionWithdrawAmount:
        SocketClient->ToGameServer()->SendJewelBankWithdraw(id, TouchAmount(), m_AsPacks && balance->hasPack);
        break;
    case ActionDepositAmount:
        SocketClient->ToGameServer()->SendJewelBankDeposit(id, TouchAmount());
        break;
    default:
        break;
    }
}

bool CItemBankWindow::UpdateMouseEvent()
{
    return !UI::RmlBridge::IsPointerOver(m_View.Document());
}

bool CItemBankWindow::UpdateKeyEvent()
{
    if (IsVisible() && IsPress(VK_ESCAPE))
    {
        g_pNewUISystem->Hide(INTERFACE_ITEM_BANK);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }

    return true;
}

bool CItemBankWindow::Update()
{
    m_View.Ensure();
    Rml::ElementDocument* document = m_View.Document();
    if (document == nullptr)
    {
        return true;
    }

    UI::RmlBridge::SyncDocumentVisibilityInFront(document, IsVisible());
    if (IsVisible())
    {
        SyncTouchIconSize(*document);
    }
    m_ItemTarget.Sync(document->GetElementById("ib_icons"), IsVisible());
    if (!IsVisible())
    {
        return true;
    }

    SyncSlotPlacement();
    SyncModel();
    return true;
}

bool CItemBankWindow::Render()
{
    // The window is RmlUi; its items are drawn into #ib_icons by m_ItemTarget.
    return true;
}

void CItemBankWindow::SyncModel()
{
    auto& binder = m_View.Binder();
    UI::RmlBridge::SyncNativeTextSize(binder);
    SyncField(binder, &ItemBankRmlModel::boldTextPx, "bold_text_px",
              UI::RmlBridge::NativeTextPx(UI::Scaling::FontRole::Bold));
    SyncField(binder, &ItemBankRmlModel::title, "title", Narrow(I18N::Game::JewelBank));
    SyncField(binder, &ItemBankRmlModel::touch, "touch", Core::Input::Touch::IsEnabled());

    std::vector<ItemBankRowEntry> rows;
    for (size_t i = 0; i < m_Balances.size(); ++i)
    {
        const Balance& balance = m_Balances[i];
        rows.push_back({static_cast<int>(i), Narrow(ItemName(balance)),
                        Narrow(Format(I18N::Game::JewelBankCountU, balance.amount))});
    }

    ItemBankRmlModel& model = binder.GetModel();
    if (model.rows != rows)
    {
        model.rows = std::move(rows);
        binder.MarkDirty("rows");
    }

    const Balance* selected = SelectedBalance();
    SyncField(binder, &ItemBankRmlModel::detailOpen, "detail_open", selected != nullptr);
    std::vector<ItemBankButtonEntry> buttons;
    Rml::String detailLine;
    if (selected != nullptr)
    {
        detailLine = Narrow(Format(I18N::Game::JewelBankBalanceULs, selected->amount, ItemName(*selected)));
    }
    SyncTouchAmount(selected, buttons);
    if (selected != nullptr && buttons.empty())
    {
        for (const int count : {ActionWithdraw1, ActionWithdraw10, ActionWithdraw20, ActionWithdraw30})
        {
            buttons.push_back({count, Narrow(Format(I18N::Game::JewelBankWithdrawU, static_cast<uint32_t>(count)))});
        }

        buttons.push_back({ActionWithdrawMax, Narrow(I18N::Game::JewelBankWithdrawMax)});
        buttons.push_back({ActionDepositAll, Narrow(I18N::Game::JewelBankDepositAll)});
        if (selected->hasPack)
        {
            buttons.push_back({ActionTogglePacks,
                               Narrow(m_AsPacks ? I18N::Game::JewelBankAsPacksOn : I18N::Game::JewelBankAsPacksOff),
                               m_AsPacks});
        }

        buttons.push_back({ActionBack, Narrow(I18N::Game::JewelBankBack)});
    }

    SyncField(binder, &ItemBankRmlModel::detailLine, "detail_line", std::move(detailLine));
    if (model.buttons != buttons)
    {
        model.buttons = std::move(buttons);
        binder.MarkDirty("buttons");
    }
}

// With the touch controls on, the item page offers an amount to withdraw or deposit instead of the fixed counts.
void CItemBankWindow::SyncTouchAmount(const Balance* selected, std::vector<ItemBankButtonEntry>& buttons)
{
    auto& binder = m_View.Binder();
    const bool touch = selected != nullptr && Core::Input::Touch::IsEnabled();
    SyncField(binder, &ItemBankRmlModel::touchAmount, "touch_amount", touch);
    if (!touch)
    {
        return;
    }

    SyncField(binder, &ItemBankRmlModel::amountLabel, "amount_label", Narrow(I18N::Game::JewelBankAmount));
    SyncField(binder, &ItemBankRmlModel::stepAllLabel, "step_all_label", Narrow(I18N::Game::JewelBankStepAll));
    const uint32_t amount = TouchAmount();
    buttons.push_back({ActionWithdrawAmount, Narrow(Format(I18N::Game::JewelBankWithdrawU, amount))});
    buttons.push_back({ActionDepositAmount, Narrow(Format(I18N::Game::JewelBankDepositAmount, amount))});
    buttons.push_back({ActionDepositAll, Narrow(I18N::Game::JewelBankDepositAll)});
    if (selected->hasPack)
    {
        buttons.push_back({ActionTogglePacks,
                           Narrow(m_AsPacks ? I18N::Game::JewelBankAsPacksOn : I18N::Game::JewelBankAsPacksOff),
                           m_AsPacks});
    }
    buttons.push_back({ActionBack, Narrow(I18N::Game::JewelBankBack)});
}

uint16_t CItemBankWindow::TouchAmount() const
{
    const Rml::String& text = m_View.GetModel().amountText;
    uint32_t amount = 0;
    for (const char digit : text)
    {
        if (digit < '0' || digit > '9')
        {
            break;
        }
        amount = std::min<uint32_t>(amount * 10 + static_cast<uint32_t>(digit - '0'), TouchAmountMaximum);
    }
    return static_cast<uint16_t>(std::max<uint32_t>(amount, 1));
}

void CItemBankWindow::SetTouchAmount(uint32_t amount)
{
    const uint32_t clamped = std::clamp<uint32_t>(amount, 1, TouchAmountMaximum);
    SyncField(m_View.Binder(), &ItemBankRmlModel::amountText, "amount_text", Rml::String(std::to_string(clamped)));
}

// The items are drawn through one camera, so all at the size that lets the widest of them stand in its box.
void CItemBankWindow::SyncTouchIconSize(Rml::ElementDocument& document)
{
    m_TouchIconPitch = 0.f;
    if (Core::Input::Touch::IsEnabled())
    {
        const Balance* selected = SelectedBalance();
        Rml::Element* icon = document.QuerySelector(selected != nullptr ? "#ib_detail .ib-icon" : "#ib_list .ib-icon");
        Rml::Vector2f offset;
        Rml::Vector2f size;
        if (icon != nullptr && UI::RmlBridge::DrawnBox(*icon, Rml::BoxArea::Border, offset, size))
        {
            m_TouchIconPitch = std::min(size.x, size.y) * TouchIconShare;
            for (const Balance& balance : m_Balances)
            {
                if ((selected == nullptr || selected == &balance) && HasItemType(balance))
                {
                    m_TouchIconPitch = TouchIconSlot(size, ItemTypeOf(balance), m_TouchIconPitch).pitch;
                }
            }
        }
    }
    m_ItemTarget.SetTouchCellPitch(m_TouchIconPitch);
}

void CItemBankWindow::RenderItems(const Rml::Vector2f& imageOffset, const Rml::Vector2f& imageSize)
{
    Rml::ElementDocument* document = m_View.Document();
    if (document == nullptr)
    {
        return;
    }

    // Only the icons inside the list's box: a row scrolled out of it is not drawn over the frame.
    Rml::Vector2f clipOffset{0.f, 0.f};
    Rml::Vector2f clipSize{0.f, 0.f};
    Rml::Element* list = document->GetElementById("ib_list");
    const bool clip = list != nullptr && list->IsVisible() && UI::RmlBridge::DrawnBox(*list, Rml::BoxArea::Border, clipOffset, clipSize);

    // An image that ends where the list does cuts a row at the list's edge by itself.
    const bool imageClips =
        clip && imageOffset.y >= clipOffset.y - 1.f && imageOffset.y + imageSize.y <= clipOffset.y + clipSize.y + 1.f;

    // The page that shows: the hidden page keeps its elements, with the boxes they had.
    const Balance* selected = SelectedBalance();
    Rml::ElementList icons;
    document->QuerySelectorAll(icons, selected != nullptr ? "#ib_detail .ib-icon" : "#ib_list .ib-icon");
    for (size_t i = 0; i < icons.size(); ++i)
    {
        const Balance* balance = selected != nullptr ? selected : (i < m_Balances.size() ? &m_Balances[i] : nullptr);
        Rml::Vector2f offset;
        Rml::Vector2f size;
        if (balance == nullptr || !UI::RmlBridge::DrawnBox(*icons[i], Rml::BoxArea::Border, offset, size))
        {
            continue;
        }

        if (selected == nullptr && clip && !imageClips &&
            (offset.y < clipOffset.y || offset.y + size.y > clipOffset.y + clipSize.y))
        {
            continue;
        }

        if (m_TouchIconPitch > 0.f && HasItemType(*balance))
        {
            const UI::Items::ItemSlot slot = TouchIconSlot(size, ItemTypeOf(*balance), m_TouchIconPitch);
            offset += Rml::Vector2f(slot.left, slot.top);
            size = {slot.width, slot.height};
        }

        RenderItem3D(offset.x, offset.y, size.x, size.y, ItemTypeOf(*balance), balance->level, 0, 0, false);
    }
}

namespace UI::JewelBank
{
void RequestOpen()
{
    if (SocketClient != nullptr)
    {
        SocketClient->ToGameServer()->SendJewelBankOpen();
    }
}

void Toggle()
{
    if (g_pNewUISystem->IsVisible(INTERFACE_ITEM_BANK))
    {
        g_pNewUISystem->Hide(INTERFACE_ITEM_BANK);
        return;
    }

    RequestOpen();
}

void ReceiveBalances(std::span<const BYTE> packet)
{
    if (g_pItemBankWindow != nullptr)
    {
        g_pItemBankWindow->SetBalances(ParseBalances(packet));
    }
}
} // namespace UI::JewelBank
