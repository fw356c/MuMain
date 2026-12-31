#pragma once

#include "UI/Core/WindowObject.h"
#include "UI/Inventory/ItemCameraTarget.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <RmlUi/Core/Types.h>

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace mu::ui::window
{
class CManager;

// One item of the list page.
struct ItemBankRowEntry
{
    int index = 0; // the item's position in the server's list, which is the id it is asked for by
    Rml::String name;
    Rml::String count;

    bool operator==(const ItemBankRowEntry&) const = default;
};

// One button of the item page; `action` is what itembank_press() is called with.
struct ItemBankButtonEntry
{
    int action = 0;
    Rml::String label;
    bool checked = false;

    bool operator==(const ItemBankButtonEntry&) const = default;
};

struct ItemBankRmlModel
{
    float textPx = 0.f;     // native normal text size in physical px (RmlNativeTextSize.h)
    float boldTextPx = 0.f; // native bold text size
    Rml::String title;
    bool detailOpen = false;
    Rml::String detailLine;
    std::vector<ItemBankRowEntry> rows;
    std::vector<ItemBankButtonEntry> buttons;

    // The touch controls are on: larger texts.
    bool touch = false;
    // With the touch controls on, the item page's amount: a field that opens the phone's number keyboard, quick
    // steps (1, 10, all) and withdraw / deposit buttons for that amount.
    bool touchAmount = false;
    Rml::String amountText = "1";
    Rml::String amountLabel;
    Rml::String stepAllLabel;
};

// The item bank, a custom extension of the server (packets C1 FA): the items the server keeps for
// the account, outside of the vault and the inventory. A list page with one row per item and its
// balance, and the page of one item, which withdraws it into the inventory or deposits the ones of
// the inventory. The server says which items there are, so an item added to its configuration
// shows here without a new client.
class CItemBankWindow : public CObject
{
public:
    // The balance of one item, as the server sent it.
    struct Balance
    {
        int group = 0;
        int number = 0;
        int level = 0;
        uint32_t amount = 0;
        bool hasPack = false;
    };

    CItemBankWindow();
    ~CItemBankWindow() override;

    bool Create(CManager* manager);
    void Release();

    bool UpdateMouseEvent() override;
    bool UpdateKeyEvent() override;
    bool Update() override;
    bool Render() override;
    float GetLayerDepth() override { return 4.2f; }
    float GetKeyEventOrder() override { return 4.2f; }
    Rml::ElementDocument* GetPlacedDocument() const override { return m_View.Document(); }

    // The balances the server sent; the first ones also open the window.
    void SetBalances(std::vector<Balance> balances);
    // Back to the list page, for the next time the window opens.
    void ClosingProcess();
    // The balance this inventory item is kept in, a single item of the bank's (not its pack), or -1.
    int BalanceOf(const ITEM& item) const;
    // Deposits one item of that kind (the server takes it from the inventory); false when the bank keeps none such.
    bool DepositOne(const ITEM& item);

private:
    // What a button of the item page does.
    enum Action
    {
        ActionWithdraw1 = 1,
        ActionWithdraw10 = 10,
        ActionWithdraw20 = 20,
        ActionWithdraw30 = 30,
        ActionWithdrawMax = 1000,
        ActionDepositAll,
        ActionTogglePacks,
        ActionBack,
        // With the touch controls on: the amount's steps (item_bank.rml names them by number), and withdrawing or
        // depositing that amount.
        ActionStep1 = 1101,
        ActionStep10,
        ActionStepAll,
        ActionWithdrawAmount,
        ActionDepositAmount,
    };

    void BindModel(Rml::DataModelConstructor& c, ItemBankRmlModel& model);
    void SyncModel();
    void SyncTouchAmount(const Balance* selected, std::vector<ItemBankButtonEntry>& buttons);
    // The amount the touch field holds, at least 1 and at most what one request carries.
    uint16_t TouchAmount() const;
    void SetTouchAmount(uint32_t amount);
    void Press(int action);
    const Balance* SelectedBalance() const;
    std::wstring ItemName(const Balance& balance) const;
    // With the touch controls on: the size of the items, for the boxes of the page that shows.
    void SyncTouchIconSize(Rml::ElementDocument& document);
    void RenderItems(const Rml::Vector2f& imageOffset, const Rml::Vector2f& imageSize);

    UI::RmlBridge::ThemedView<ItemBankRmlModel> m_View;
    CManager* m_Manager = nullptr;
    std::vector<Balance> m_Balances;
    int m_Selected = -1; // the item of the item page; -1 on the list page
    bool m_AsPacks = false;
    // The pitch of the cells the items are drawn for, in window pixels; 0 (always on a PC) draws them into their boxes.
    float m_TouchIconPitch = 0.f;
    UI::Items::ItemCameraTarget m_ItemTarget{[this](const Rml::Vector2f& offset, const Rml::Vector2f& size)
                                             { RenderItems(offset, size); }};
};
} // namespace mu::ui::window

// The feature operations of the item bank, for the network and the hotkeys.
namespace UI::JewelBank
{
// Asks the server for the balances; the window opens when they arrive.
void RequestOpen();
// J: opens the window, or closes it when it is open.
void Toggle();
void ReceiveBalances(std::span<const BYTE> packet);
} // namespace UI::JewelBank
