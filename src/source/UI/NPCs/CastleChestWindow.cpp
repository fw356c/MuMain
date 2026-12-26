#include "stdafx.h"

#include "UI/NPCs/CastleChestWindow.h"

#include "Audio/DSPlaySound.h"
#include "Core/Utilities/StringUtils.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ZzzInventory.h"
#include "I18N/All.h"
#include "UI/Core/WindowManager.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Inventory/ItemMng.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlElementBox.h"
#include "UI/RmlBridge/RmlNativeTextSize.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/RmlBridge/RmlSyncField.h"

#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <string>

using namespace mu::ui::window;
using GameLogic::Castle::FeeCoin;

namespace
{
Rml::String Narrow(const std::wstring& text)
{
    return StringUtils::WideToNarrow(text.c_str());
}

std::wstring Amount(std::uint32_t amount)
{
    wchar_t text[64]{};
    ConvertGold(static_cast<double>(amount), text);
    return text;
}

ITEM BuildItem(const GameLogic::Castle::ChestItem& chestItem)
{
    ITEM item{};
    FillItemFromParameters(item, ParseItemData(chestItem.data));
    return item;
}

template <typename T>
void SyncRows(RmlModelBinder<CastleChestRmlModel>& binder, std::vector<T> CastleChestRmlModel::*member,
              const char* name, std::vector<T> rows)
{
    CastleChestRmlModel& model = binder.GetModel();
    if (model.*member != rows)
    {
        model.*member = std::move(rows);
        binder.MarkDirty(name);
    }
}
} // namespace

CCastleChestWindow::CCastleChestWindow()
    : m_View("castle_chest", [this](Rml::DataModelConstructor& c, CastleChestRmlModel& model) { BindModel(c, model); },
             {{"Data/Interface/RmlUi/castle_chest.rml"}}, {.stacking = UI::RmlBridge::ThemedStacking::Front})
{
}

CCastleChestWindow::~CCastleChestWindow()
{
    Release();
}

bool CCastleChestWindow::Create(CManager* manager)
{
    if (manager == nullptr)
        return false;

    m_Manager = manager;
    m_Manager->AddUIObj(INTERFACE_CASTLE_CHEST, this);
    m_View.Ensure();
    Show(false);
    return true;
}

void CCastleChestWindow::Release()
{
    m_ItemTarget.Disable();
    m_View.Release();
    if (m_Manager != nullptr)
    {
        m_Manager->RemoveUIObj(this);
        m_Manager = nullptr;
    }
}

void CCastleChestWindow::BindModel(Rml::DataModelConstructor& c, CastleChestRmlModel& model)
{
    c.Bind("text_px", &model.textPx);
    c.Bind("bold_text_px", &model.boldTextPx);
    c.Bind("title", &model.title);
    c.Bind("coins_label", &model.coinsLabel);
    c.Bind("items_label", &model.itemsLabel);
    c.Bind("empty_text", &model.emptyText);
    c.Bind("show_empty", &model.showEmpty);

    auto row = c.RegisterStruct<CastleChestRowEntry>();
    row.RegisterMember("index", &CastleChestRowEntry::index);
    row.RegisterMember("name", &CastleChestRowEntry::name);
    row.RegisterMember("detail", &CastleChestRowEntry::detail);
    c.RegisterArray<std::vector<CastleChestRowEntry>>();
    c.Bind("coins", &model.coins);
    c.Bind("items", &model.items);

    c.Bind("page", &model.page);
    c.Bind("detail_line", &model.detailLine);
    c.Bind("detail_note", &model.detailNote);
    c.Bind("amount_label", &model.amountLabel);
    c.Bind("amount_text", &model.amountText);

    auto button = c.RegisterStruct<CastleChestButtonEntry>();
    button.RegisterMember("action", &CastleChestButtonEntry::action);
    button.RegisterMember("label", &CastleChestButtonEntry::label);
    c.RegisterArray<std::vector<CastleChestButtonEntry>>();
    c.Bind("buttons", &model.buttons);

    c.Bind("status", &model.status);
    c.Bind("status_failed", &model.statusFailed);

    c.BindEventCallback("window_close", [](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
                        { g_pNewUISystem->Hide(INTERFACE_CASTLE_CHEST); });
    c.BindEventCallback("castlechest_select",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                        {
                            if (arguments.size() == 1)
                                Select(arguments[0].Get<int>(-1));
                        });
    c.BindEventCallback("castlechest_press",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                        {
                            if (arguments.size() == 1)
                                Press(arguments[0].Get<int>(0));
                        });
}

void CCastleChestWindow::SetContents(GameLogic::Castle::ChestContents contents)
{
    m_Contents = std::move(contents);
    m_Items.clear();
    for (const GameLogic::Castle::ChestItem& item : m_Contents.items)
        m_Items.push_back(BuildItem(item));
    if (m_SelectedItem >= static_cast<int>(m_Items.size()))
        m_SelectedItem = -1;

    if (!IsVisible())
        g_pNewUISystem->Show(INTERFACE_CASTLE_CHEST);
}

void CCastleChestWindow::SetStatus(UI::CastleFee::StatusLine status)
{
    m_Status = std::move(status);
    if (!m_Status.failed)
    {
        // Done: back to the list, which the server's new contents refresh.
        m_SelectedCoin = -1;
        m_SelectedItem = -1;
    }
}

void CCastleChestWindow::ClosingProcess()
{
    m_SelectedCoin = -1;
    m_SelectedItem = -1;
    m_Status = {};
}

void CCastleChestWindow::Select(int row)
{
    m_Status = {};
    if (row >= FirstItemRow)
    {
        const int item = row - FirstItemRow;
        if (item >= static_cast<int>(m_Items.size()))
            return;
        m_SelectedItem = item;
        m_SelectedCoin = -1;
    }
    else
    {
        const auto coin = static_cast<FeeCoin>(row);
        if (std::find(GameLogic::Castle::ChestCoins.begin(), GameLogic::Castle::ChestCoins.end(), coin) ==
            GameLogic::Castle::ChestCoins.end())
            return;
        m_SelectedCoin = row;
        m_SelectedItem = -1;
        const std::uint32_t balance = m_Contents.coins[static_cast<std::size_t>(row)];
        SyncField(m_View.Binder(), &CastleChestRmlModel::amountText, "amount_text",
                  Rml::String(std::to_string(balance)));
    }
    PlayBuffer(SOUND_CLICK01);
}

std::uint32_t CCastleChestWindow::TypedAmount() const
{
    std::uint64_t amount = 0;
    for (const char digit : m_View.GetModel().amountText)
    {
        if (digit < '0' || digit > '9')
            break;
        amount = std::min<std::uint64_t>(amount * 10 + static_cast<std::uint64_t>(digit - '0'), UINT32_MAX);
    }
    return static_cast<std::uint32_t>(amount);
}

void CCastleChestWindow::Press(int action)
{
    PlayBuffer(SOUND_CLICK01);
    switch (action)
    {
    case ActionWithdraw:
        if (m_SelectedCoin >= 0)
        {
            const std::uint32_t balance = m_Contents.coins[static_cast<std::size_t>(m_SelectedCoin)];
            UI::CastleFee::TakeChestCoins(static_cast<FeeCoin>(m_SelectedCoin), std::min(TypedAmount(), balance));
        }
        break;
    case ActionAll:
        if (m_SelectedCoin >= 0)
        {
            const std::uint32_t balance = m_Contents.coins[static_cast<std::size_t>(m_SelectedCoin)];
            SyncField(m_View.Binder(), &CastleChestRmlModel::amountText, "amount_text",
                      Rml::String(std::to_string(balance)));
        }
        break;
    case ActionTake:
        if (m_SelectedItem >= 0)
            UI::CastleFee::TakeChestItem(m_Contents.items[static_cast<std::size_t>(m_SelectedItem)].slot);
        break;
    case ActionBack:
        m_SelectedCoin = -1;
        m_SelectedItem = -1;
        m_Status = {};
        break;
    default:
        break;
    }
}

bool CCastleChestWindow::UpdateMouseEvent()
{
    return !UI::RmlBridge::IsPointerOver(m_View.Document());
}

bool CCastleChestWindow::UpdateKeyEvent()
{
    if (IsVisible() && IsPress(VK_ESCAPE))
    {
        g_pNewUISystem->Hide(INTERFACE_CASTLE_CHEST);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }
    return true;
}

bool CCastleChestWindow::Update()
{
    m_View.Ensure();
    Rml::ElementDocument* document = m_View.Document();
    if (document == nullptr)
        return true;

    UI::RmlBridge::SyncDocumentVisibilityInFront(document, IsVisible());
    m_ItemTarget.Sync(document->GetElementById("cc_icons"), IsVisible());
    if (!IsVisible())
        return true;

    SyncSlotPlacement();
    SyncModel();
    return true;
}

bool CCastleChestWindow::Render()
{
    // The window is RmlUi; its items are drawn into #cc_icons by m_ItemTarget.
    return true;
}

void CCastleChestWindow::SyncModel()
{
    auto& binder = m_View.Binder();
    UI::RmlBridge::SyncNativeTextSize(binder);
    SyncField(binder, &CastleChestRmlModel::boldTextPx, "bold_text_px",
              UI::RmlBridge::NativeTextPx(UI::Scaling::FontRole::Bold));
    SyncField(binder, &CastleChestRmlModel::title, "title", Narrow(I18N::Game::CastleChest));
    SyncField(binder, &CastleChestRmlModel::status, "status", Narrow(m_Status.text));
    SyncField(binder, &CastleChestRmlModel::statusFailed, "status_failed", m_Status.failed);
    const int page = m_SelectedCoin >= 0 ? 1 : (m_SelectedItem >= 0 ? 2 : 0);
    SyncField(binder, &CastleChestRmlModel::page, "page", page);
    SyncList();
    SyncDetail();
}

void CCastleChestWindow::SyncList()
{
    auto& binder = m_View.Binder();
    SyncField(binder, &CastleChestRmlModel::coinsLabel, "coins_label", Narrow(I18N::Game::CastleChestCoins));
    SyncField(binder, &CastleChestRmlModel::itemsLabel, "items_label", Narrow(I18N::Game::CastleFeeItems));
    SyncField(binder, &CastleChestRmlModel::emptyText, "empty_text", Narrow(I18N::Game::CastleChestEmpty));
    SyncField(binder, &CastleChestRmlModel::showEmpty, "show_empty", m_Items.empty());

    std::vector<CastleChestRowEntry> coins;
    for (const FeeCoin coin : GameLogic::Castle::ChestCoins)
    {
        const auto index = static_cast<std::size_t>(coin);
        coins.push_back(
            {static_cast<int>(index), Narrow(UI::CastleFee::CoinName(coin)), Narrow(Amount(m_Contents.coins[index]))});
    }
    SyncRows(binder, &CastleChestRmlModel::coins, "coins", std::move(coins));

    std::vector<CastleChestRowEntry> items;
    for (size_t i = 0; i < m_Items.size(); ++i)
    {
        items.push_back({FirstItemRow + static_cast<int>(i), Narrow(GetItemDisplayName(&m_Items[i])), {}});
    }
    SyncRows(binder, &CastleChestRmlModel::items, "items", std::move(items));
}

void CCastleChestWindow::SyncDetail()
{
    auto& binder = m_View.Binder();
    Rml::String detailLine;
    Rml::String detailNote;
    std::vector<CastleChestButtonEntry> buttons;
    if (m_SelectedCoin >= 0)
    {
        const auto coin = static_cast<FeeCoin>(m_SelectedCoin);
        detailLine = Narrow(std::wstring(UI::CastleFee::CoinName(coin)) + L": " +
                            Amount(m_Contents.coins[static_cast<std::size_t>(m_SelectedCoin)]));
        detailNote = Narrow(I18N::Game::CastleChestCoinsGoToAccount);
        buttons.push_back({ActionWithdraw, Narrow(I18N::Game::CastleChestWithdraw)});
        buttons.push_back({ActionAll, Narrow(I18N::Game::JewelBankStepAll)});
        buttons.push_back({ActionBack, Narrow(I18N::Game::CastleChestBack)});
    }
    else if (m_SelectedItem >= 0)
    {
        detailLine = Narrow(GetItemDisplayName(&m_Items[static_cast<std::size_t>(m_SelectedItem)]));
        buttons.push_back({ActionTake, Narrow(I18N::Game::CastleChestTake)});
        buttons.push_back({ActionBack, Narrow(I18N::Game::CastleChestBack)});
    }

    SyncField(binder, &CastleChestRmlModel::detailLine, "detail_line", std::move(detailLine));
    SyncField(binder, &CastleChestRmlModel::detailNote, "detail_note", std::move(detailNote));
    SyncField(binder, &CastleChestRmlModel::amountLabel, "amount_label", Narrow(I18N::Game::CastleChestAmount));
    SyncRows(binder, &CastleChestRmlModel::buttons, "buttons", std::move(buttons));
}

void CCastleChestWindow::RenderItems()
{
    Rml::ElementDocument* document = m_View.Document();
    if (document == nullptr)
        return;

    // Only the icons inside the list's box: a row scrolled out of it is not drawn over the frame.
    Rml::Vector2f clipOffset{0.f, 0.f};
    Rml::Vector2f clipSize{0.f, 0.f};
    Rml::Element* list = document->GetElementById("cc_list");
    const bool clip = list != nullptr && list->IsVisible() &&
                      UI::RmlBridge::DrawnBox(*list, Rml::BoxArea::Border, clipOffset, clipSize);

    const bool detail = m_SelectedItem >= 0;
    Rml::ElementList icons;
    document->QuerySelectorAll(icons, detail ? "#cc_detail .cc-icon" : "#cc_list .cc-icon");
    for (size_t i = 0; i < icons.size(); ++i)
    {
        const size_t index = detail ? static_cast<size_t>(m_SelectedItem) : i;
        Rml::Vector2f offset;
        Rml::Vector2f size;
        if (index >= m_Items.size() || !UI::RmlBridge::DrawnBox(*icons[i], Rml::BoxArea::Border, offset, size))
            continue;
        if (!detail && clip && (offset.y < clipOffset.y || offset.y + size.y > clipOffset.y + clipSize.y))
            continue;

        const ITEM& item = m_Items[index];
        RenderItem3D(offset.x, offset.y, size.x, size.y, item.Type, item.Level, item.ExcellentFlags,
                     item.AncientDiscriminator, false);
    }
}
