#pragma once

#include "GameLogic/NPCs/CastleHuntFee.h"
#include "UI/Core/WindowObject.h"
#include "UI/Inventory/ItemCameraTarget.h"
#include "UI/NPCs/CastleHuntFeeClient.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <RmlUi/Core/Types.h>

#include <cstdint>
#include <vector>

namespace mu::ui::window
{
class CManager;

// A row of the chest's list: a coin balance or an item. `index` is what castlechest_select() is called with.
struct CastleChestRowEntry
{
    int index = 0;
    Rml::String name;
    Rml::String detail;

    bool operator==(const CastleChestRowEntry&) const = default;
};

// A button of the detail page; `action` is what castlechest_press() is called with.
struct CastleChestButtonEntry
{
    int action = 0;
    Rml::String label;

    bool operator==(const CastleChestButtonEntry&) const = default;
};

struct CastleChestRmlModel
{
    float textPx = 0.f;
    float boldTextPx = 0.f;
    Rml::String title;
    Rml::String coinsLabel;
    Rml::String itemsLabel;
    Rml::String emptyText;
    bool showEmpty = false;
    std::vector<CastleChestRowEntry> coins;
    std::vector<CastleChestRowEntry> items;

    // 0 the list, 1 a coin's page (an amount to withdraw), 2 an item's page.
    int page = 0;
    Rml::String detailLine;
    Rml::String detailNote;
    Rml::String amountLabel;
    Rml::String amountText = "0";
    std::vector<CastleChestButtonEntry> buttons;

    Rml::String status;
    bool statusFailed = false;
};

// The castle chest (custom extension of the server, packets F4 10-12), docked beside the Senior NPC's window: the
// coins and the items the hunting zone's entrance fee brought in. The castle owner's guild master withdraws the coins
// to his account and takes the items into his inventory.
class CCastleChestWindow : public CObject
{
public:
    CCastleChestWindow();
    ~CCastleChestWindow() override;

    bool Create(CManager* manager);
    void Release();

    bool UpdateMouseEvent() override;
    bool UpdateKeyEvent() override;
    bool Update() override;
    bool Render() override;
    float GetLayerDepth() override
    {
        return 5.0f;
    }
    float GetKeyEventOrder() override
    {
        return 5.0f;
    }
    Rml::ElementDocument* GetPlacedDocument() const override
    {
        return m_View.Document();
    }

    // The contents the server sent; the first ones open the window.
    void SetContents(GameLogic::Castle::ChestContents contents);
    void SetStatus(UI::CastleFee::StatusLine status);
    void ClosingProcess();

private:
    enum Action
    {
        ActionWithdraw = 1,
        ActionAll,
        ActionTake,
        ActionBack,
    };
    // Rows of the list: the coins first, then the items from this index on.
    static constexpr int FirstItemRow = 100;

    void BindModel(Rml::DataModelConstructor& c, CastleChestRmlModel& model);
    void Select(int row);
    void Press(int action);
    void SyncModel();
    void SyncList();
    void SyncDetail();
    std::uint32_t TypedAmount() const;
    void RenderItems();

    UI::RmlBridge::ThemedView<CastleChestRmlModel> m_View;
    CManager* m_Manager = nullptr;
    GameLogic::Castle::ChestContents m_Contents;
    // The items as the client builds them from their data (name, look).
    std::vector<ITEM> m_Items;
    int m_SelectedCoin = -1; // a FeeCoin on its page
    int m_SelectedItem = -1; // an index of m_Items on its page
    UI::CastleFee::StatusLine m_Status;
    UI::Items::ItemCameraTarget m_ItemTarget{[this](const Rml::Vector2f&, const Rml::Vector2f&) { RenderItems(); }};
};
} // namespace mu::ui::window
