#include "stdafx.h"
#include "UI/Inventory/Touch/ItemPopover.h"

#include "Core/Input/TouchInput.h"
#include "Core/Utilities/StringUtils.h"
#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Items/ShopRestrictions.h"
#include "GameLogic/Items/TradeRestrictions.h"
#include "I18N/All.h"
#include "UI/Core/WindowSystem.h"
#include "UI/HUD/MainFrameWindow.h"
#include "UI/HUD/Touch/TouchFeedback.h"
#include "UI/Dialogs/GenericConfirmDialog.h"
#include "UI/Dialogs/GenericMenuDialog.h"
#include "UI/Dialogs/MessageBox.h"
#include "UI/Inventory/InventoryActionController.h"
#include "UI/Inventory/InventoryCtrl.h"
#include "UI/Inventory/ItemBankWindow.h"
#include "UI/Inventory/MyInventory.h"
#include "UI/Inventory/MyShopInventory.h"
#include "UI/Inventory/PurchaseShopInventory.h"
#include "UI/NPCs/NPCShop.h"
#include "UI/Inventory/Touch/ItemTransfer.h"
#include "UI/Inventory/Touch/PopoverPlacement.h"
#include "UI/Placement/WindowPlacement.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/RmlBridge/RmlSyncField.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

extern EGameScene SceneFlag;

namespace UI::Inventory::Touch
{
namespace
{
using mu::ui::window::CInventoryCtrl;
using mu::ui::window::IsNone;
using mu::ui::window::IsPress;
using mu::ui::window::IsRelease;

// After the touch HUD (100), which closes its own popovers first.
constexpr int ExtensionOrder = 110;
constexpr const char* DocumentName = "touch_item_popover.rml";
constexpr const char* PanelId = "ip_panel";
// Over every item window (6.6 at most) and the HUD's windows, under the tooltips (10.69) and the confirm dialogs
// (10.7) the popover's buttons open. The veil: over the touch HUD (1.06) and the event boards, under every item
// window (2.1 and up).
constexpr UI::RmlBridge::DocumentPlacement Placements[] = {
    {DocumentName, 8.45f, UI::RmlBridge::DocumentScene::Main},
    {ItemWindowVeil::DocumentName, 2.05f, UI::RmlBridge::DocumentScene::Main},
};
// The gap between the item and the popover, and the popover's least distance from the screen's edges, in px.
constexpr float ItemGap = 8.f;
constexpr float ScreenMargin = 6.f;
// How far the pointer may be from a tap's point, in px, and still be at it (the pointer takes it to whole pixels).
constexpr float TapPointTolerance = 1.f;

ItemPopover g_popover;

struct Registrar
{
    Registrar()
    {
        mu::ui::RegisterUiExtension(&g_popover, ExtensionOrder);
    }
};
const Registrar g_registrar;

Rml::String Narrow(const wchar_t* text)
{
    return StringUtils::WideToNarrow(text);
}

const char* ToneOf(int color)
{
    static constexpr std::array<const char*, 14> Tones = {
        "white",     "blue",      "red",        "gold", "green",      "dark-red", "purple",
        "dark-blue", "dark-gold", "green-blue", "gray", "red-purple", "violet",   "orange",
    };
    return color >= 0 && color < static_cast<int>(Tones.size()) ? Tones[static_cast<std::size_t>(color)] : "white";
}

const wchar_t* LabelOf(ItemAction action)
{
    switch (action)
    {
    case ItemAction::Use:
        return I18N::Game::TouchItemUse;
    case ItemAction::Shortcut:
        return I18N::Game::TouchItemShortcut;
    case ItemAction::ShortcutBack:
        return I18N::Game::TouchBack;
    case ItemAction::Apply:
        return I18N::Game::TouchItemApply;
    case ItemAction::Equip:
        return I18N::Game::TouchItemEquip;
    case ItemAction::Unequip:
        return I18N::Game::TouchItemUnequip;
    case ItemAction::Buy:
        return I18N::Game::TouchItemBuy;
    case ItemAction::Sell:
        return I18N::Game::TouchItemSell;
    case ItemAction::Deposit:
        return I18N::Game::TouchItemDeposit;
    case ItemAction::Move:
        return I18N::Game::TouchItemMove;
    case ItemAction::Drop:
        return I18N::Game::TouchItemDrop;
    case ItemAction::ChangePrice:
        return I18N::Game::TouchItemChangePrice;
    case ItemAction::TransferAll:
        return I18N::Game::TouchItemAllToMix;
    case ItemAction::Transfer:
    case ItemAction::ShortcutSlot:
    case ItemAction::Count:
        break;
    }
    return L"";
}

const wchar_t* TransferLabelOf(ItemPlace from, TransferTarget to)
{
    if (from == ItemPlace::MyShop)
        return I18N::Game::TouchItemOutOfShop;
    switch (to)
    {
    case TransferTarget::Inventory:
        return I18N::Game::TouchItemToInventory;
    case TransferTarget::Vault:
        return I18N::Game::TouchItemToVault;
    case TransferTarget::Trade:
        return I18N::Game::TouchItemToTrade;
    case TransferTarget::Mix:
        return I18N::Game::TouchItemToMix;
    case TransferTarget::None:
        break;
    }
    return L"";
}

// The item data has the gemstone's description in English in every language.
void TranslateGemstoneDescription(std::vector<ItemTooltipLine>& lines)
{
    for (ItemTooltipLine& line : lines)
    {
        if (line.text == L"Jewel with Impurities")
            line.text = I18N::Game::TouchGemstoneDescription;
    }
}

// What the tooltip shows for the item where it lies: a shop's price, a personal shop's.
std::vector<ItemTooltipLine> TooltipLines(const ItemTarget& target, const ITEM& item)
{
    ITEM copy = item;
    const bool npcShopOpen = g_pNewUISystem->IsVisible(mu::ui::window::INTERFACE_NPCSHOP);
    const bool sell = target.place == ItemPlace::NpcShop || (target.place == ItemPlace::Inventory && npcShopOpen);
    int inventoryType = 0;
    if (target.place == ItemPlace::MyShop)
        inventoryType = mu::ui::window::TOOLTIP_TYPE_MY_SHOP;
    else if (target.place == ItemPlace::PersonalShop)
        inventoryType = mu::ui::window::TOOLTIP_TYPE_PURCHASE_SHOP;
    std::vector<ItemTooltipLine> lines = BuildItemTooltipLines(&copy, sell, inventoryType);
    if (item.Type == ITEM_GEMSTONE)
        TranslateGemstoneDescription(lines);
    if (lines.empty())
        lines.push_back({DescribeItemTooltipName(item).text, DescribeItemTooltipName(item).color, true});
    return lines;
}

std::vector<ItemPopoverLine> ModelLines(const std::vector<ItemTooltipLine>& lines)
{
    std::vector<ItemPopoverLine> model;
    model.reserve(lines.size());
    for (const ItemTooltipLine& line : lines)
    {
        const bool spacer = line.text.empty() || line.text == L"\n" || line.text == L" ";
        model.push_back({spacer ? Rml::String() : StringUtils::WideToNarrow(line.text.c_str()), ToneOf(line.color),
                         line.bold, spacer});
    }
    return model;
}

// Whether the grid takes the item from where it lies: always its own items; the machine only what a recipe uses, the
// personal shop and the trade only what may be sold or traded there.
bool TakesMovedItem(const OpenGrid& open, const ItemTarget& target, const ITEM& item)
{
    if (open.place == ItemPlace::NpcShop || open.place == ItemPlace::PersonalShop ||
        open.place == ItemPlace::TradeOther)
        return false;
    if (open.place == target.place)
        return true;
    if (open.place == ItemPlace::MyShop)
        return !GameLogic::Items::IsPersonalShopBan(&item);
    if (open.place == ItemPlace::TradeOwn)
        return !GameLogic::Items::IsTradeBan(&item);
    if (open.place != ItemPlace::Mix)
        return true;
    ITEM mixItem = item;
    return g_pMixInventory->TakesItem(&mixItem);
}

// The grids a moving item is marked for: where a drop moves it.
std::vector<const CInventoryCtrl*> MoveTargetGrids(const ItemTarget& target, const ITEM& item)
{
    std::vector<const CInventoryCtrl*> grids;
    for (const OpenGrid& open : OpenGrids())
    {
        if (TakesMovedItem(open, target, item))
            grids.push_back(open.grid);
    }
    return grids;
}

bool IsDialogOpen()
{
    return mu::ui::window::g_pGenericConfirmDialog->IsVisible() || mu::ui::window::g_pGenericMenuDialog->IsVisible() ||
           !g_MessageBox->IsEmpty();
}

bool InRepairMode()
{
    return g_pMyInventory != nullptr && g_pMyInventory->GetRepairMode() == SEASON3B::REPAIR_MODE_ON;
}
} // namespace

bool ClosePopover()
{
    return g_popover.Close();
}

bool HoldRightClicksAtPointer()
{
    return !g_popover.IsMoving() && !ItemAtPointer().has_value();
}

bool HoldInspectsAtPointer()
{
    return !g_popover.IsMoving();
}

bool HidesItemTooltips()
{
    return Core::Input::Touch::IsEnabled();
}

bool ShowsItem()
{
    return g_popover.ShowsItem();
}

void SortInventory()
{
    g_popover.Sort();
}

std::span<const UI::RmlBridge::DocumentPlacement> ItemPopover::DocumentPlacements() const
{
    return Placements;
}

void ItemPopover::OnContextReleasing(Rml::Context& /*context*/)
{
    Release();
}

void ItemPopover::OnWindowSystemReleased()
{
    Release();
}

void ItemPopover::Release()
{
    m_target.reset();
    m_swallowing = false;
    m_pendingAction.reset();
    m_pendingBack = false;
    m_moving = false;
    m_holdOpened = false;
    m_dialogOpen = m_dialogTap = false;
    m_sorter.Stop();
    CInventoryCtrl::SetTouchSelection(0);
    CInventoryCtrl::SetTouchMoveTargets({});
    m_view.Release();
    m_veil.Release();
}

void ItemPopover::BindModel(Rml::DataModelConstructor& constructor, Model& model)
{
    auto line = constructor.RegisterStruct<ItemPopoverLine>();
    line.RegisterMember("text", &ItemPopoverLine::text);
    line.RegisterMember("tone", &ItemPopoverLine::tone);
    line.RegisterMember("bold", &ItemPopoverLine::bold);
    line.RegisterMember("spacer", &ItemPopoverLine::spacer);
    constructor.RegisterArray<std::vector<ItemPopoverLine>>();
    auto button = constructor.RegisterStruct<ItemPopoverButton>();
    button.RegisterMember("action", &ItemPopoverButton::action);
    button.RegisterMember("label", &ItemPopoverButton::label);
    button.RegisterMember("slot", &ItemPopoverButton::slot);
    button.RegisterMember("detail", &ItemPopoverButton::detail);
    button.RegisterMember("danger", &ItemPopoverButton::danger);
    constructor.RegisterArray<std::vector<ItemPopoverButton>>();

    constructor.Bind("open", &model.open);
    constructor.Bind("left", &model.left);
    constructor.Bind("top", &model.top);
    constructor.Bind("lines", &model.lines);
    constructor.Bind("buttons", &model.buttons);
    constructor.Bind("close_label", &model.closeLabel);
    constructor.Bind("moving", &model.moving);
    constructor.Bind("moving_text", &model.movingText);
    constructor.Bind("cancel_label", &model.cancelLabel);
    constructor.Bind("beside_items", &model.besideItems);

    constructor.BindEventCallback("item_popover_act",
                                  [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                                  {
                                      ItemAction action = ItemAction::Count;
                                      if (arguments.size() < 2 ||
                                          !ActionFromName(arguments[0].Get<Rml::String>(), action))
                                          return;
                                      m_pendingAction = action;
                                      m_pendingSlot = arguments[1].Get<int>();
                                  });
    constructor.BindEventCallback("item_popover_close", [this](Rml::DataModelHandle, Rml::Event&,
                                                               const Rml::VariantList&) { m_pendingClose = true; });
    constructor.BindEventCallback("item_popover_cancel", [this](Rml::DataModelHandle, Rml::Event&,
                                                                const Rml::VariantList&) { m_pendingCancel = true; });
}

bool ItemPopover::TakesWindowMouseInput()
{
    if (!Core::Input::Touch::IsEnabled())
        return false;
    const bool inWorld = SceneFlag == MAIN_SCENE && g_pNewUISystem != nullptr && g_pMyInventory != nullptr;
    m_veil.Sync(inWorld);
    const bool dialogTap = std::exchange(m_dialogTap, false);
    if (!inWorld)
    {
        if (m_target || m_moving)
            Release();
        return false;
    }
    // The dialog a tap closes is gone by the time the touch controls report the tap.
    m_dialogOpen = IsDialogOpen() || dialogTap;
    m_dialogTap = IsDialogOpen() || (dialogTap && !IsNone(VK_LBUTTON));
    if (m_pendingBack)
    {
        m_pendingBack = false;
        Core::Input::Touch::PressKeyNextFrame(VK_ESCAPE);
    }

    if (m_pendingCancel)
        EndMoving(true);
    if (m_pendingClose)
        Hide();
    if (m_pendingAction)
        Perform(*m_pendingAction, m_pendingSlot);
    m_pendingCancel = m_pendingClose = false;
    m_pendingAction.reset();

    m_sorter.Tick();
    Sync();
    if (m_sorter.IsRunning())
        return IsPointerOverItemCells() && !IsNone(VK_LBUTTON);
    if (m_moving)
        return HandleMoving();
    return HandleTap();
}

// A tap on an item opens its popover at once: the touch controls press a window only when a tap's finger lifts, so
// the press is the whole tap (ItemTapDecision.h). The windows then see nothing of it until the button is up again.
// The touch controls also report the tap itself (TakeUiTap), so it opens the item even if the UI took the press.
bool ItemPopover::HandleTap()
{
    HandleHold();
    TapSignals signals;
    signals.uiTap = TakeTapAtPointer();
    if (signals.uiTap)
        m_swallowing = false;
    else if (m_swallowing)
        return SwallowUntilUp();
    signals.pressEdge = IsPress(VK_LBUTTON);
    if (!HoldsPress(signals))
        return false;

    const std::optional<ItemTarget> here = ItemAtPointer();
    const PressOutcome outcome = DecidePress(FactsAtPointer(here));
    switch (outcome)
    {
    case PressOutcome::OpenItem:
        if (m_target != here)
            Open(*here);
        break;
    case PressOutcome::Close:
    case PressOutcome::CloseAndPassOn:
        Hide();
        break;
    case PressOutcome::Back:
        m_pendingBack = true;
        break;
    case PressOutcome::PassOn:
        break;
    }
    m_swallowing = SwallowsRelease(outcome);
    return m_swallowing;
}

PressFacts ItemPopover::FactsAtPointer(const std::optional<ItemTarget>& here)
{
    PressFacts facts;
    facts.dialogOpen = m_dialogOpen;
    facts.onItem = here.has_value();
    facts.popoverOpen = m_target.has_value();
    facts.onItemCells = facts.onItem || IsPointerOverItemCells();
    facts.onVeil = m_veil.IsPointerOnVeil();
    facts.windowDecides = CInventoryCtrl::GetPickedItem() != nullptr || InRepairMode();
    facts.onPopover = m_target.has_value() && UI::RmlBridge::IsPointerOver(m_view.Document());
    return facts;
}

// The touch controls' tap on a window in this frame. They moved the pointer to the tap's point before pressing, so
// ItemAtPointer() and the other pointer tests see what the tap landed on; a pointer that is elsewhere after all (a
// real mouse took it) leaves the tap out.
bool ItemPopover::TakeTapAtPointer()
{
    float x = 0.f;
    float y = 0.f;
    if (!Core::Input::Touch::TakeUiTap(x, y))
        return false;
    return std::fabs(g_fWindowMouseX - x) <= TapPointTolerance && std::fabs(g_fWindowMouseY - y) <= TapPointTolerance;
}

// The rest of a tap the popover took: the windows get neither its held button nor its release.
bool ItemPopover::SwallowUntilUp()
{
    if (IsNone(VK_LBUTTON))
    {
        m_swallowing = false;
        return false;
    }
    if (IsRelease(VK_LBUTTON))
        m_swallowing = false;
    return true;
}

// Holding still on an item shows its popover rather than the PC's tooltip, once per hold; lifting then does nothing
// (the touch controls click nothing after a hold).
void ItemPopover::HandleHold()
{
    if (!Core::Input::Touch::IsInspecting())
    {
        m_holdOpened = false;
        return;
    }
    if (m_holdOpened || CInventoryCtrl::GetPickedItem() != nullptr || InRepairMode() || m_dialogOpen)
        return;
    const std::optional<ItemTarget> here = ItemAtPointer();
    if (!here)
        return;
    m_holdOpened = true;
    if (m_target != here)
        Open(*here);
}

// The held item drops where the next tap on a grid or slot puts it, as a click does; a tap off them puts it back.
bool ItemPopover::HandleMoving()
{
    // A hidden item has been placed: it waits for the server or for a dialog (the price in the personal shop), whose
    // taps aren't for the item.
    const auto* picked = CInventoryCtrl::GetPickedItem();
    if (picked == nullptr || !picked->IsVisible())
    {
        EndMoving(false);
        return false;
    }
    if (IsPress(VK_LBUTTON) && !IsPointerOverItemCells())
    {
        EndMoving(true);
        m_swallowing = false;
        return true;
    }
    return false;
}

void ItemPopover::Open(const ItemTarget& target)
{
    const ITEM* item = Resolve(target);
    if (item == nullptr || !m_view.Ensure())
        return;
    m_target = target;
    m_choosingSlot = false;
    CInventoryCtrl::SetTouchSelection(target.IsEquipment() ? 0 : target.key);
    Model& model = m_view.GetModel();
    model.lines = ModelLines(TooltipLines(target, *item));
    m_view.MarkDirty("lines");
    // Off screen until placed next to the item, once its size is known.
    SyncField(m_view.Binder(), &Model::left, "left", -2000.f);
    SyncField(m_view.Binder(), &Model::open, "open", true);
    SyncContent(*item);
}

void ItemPopover::Hide()
{
    m_target.reset();
    m_choosingSlot = false;
    CInventoryCtrl::SetTouchSelection(0);
    if (m_view.IsBuilt())
        SyncField(m_view.Binder(), &Model::open, "open", false);
}

void ItemPopover::EndMoving(bool putBack)
{
    if (!m_moving)
        return;
    m_moving = false;
    if (putBack && CInventoryCtrl::GetPickedItem() != nullptr)
        CInventoryCtrl::BackupPickedItem();
    CInventoryCtrl::SetTouchMoveTargets({});
    if (m_view.IsBuilt())
        SyncField(m_view.Binder(), &Model::moving, "moving", false);
}

void ItemPopover::Sync()
{
    if (!m_view.IsBuilt())
        return;
    if (m_target)
    {
        if (const ITEM* item = Resolve(*m_target))
        {
            SyncContent(*item);
            Place();
        }
        else
        {
            Hide();
        }
    }
    SyncField(m_view.Binder(), &Model::besideItems, "beside_items", UI::Placement::AnyContainSlotOpen());
    const Model& model = m_view.GetModel();
    UI::RmlBridge::SyncDocumentVisibility(m_view.Document(), model.open || model.moving);
}

std::vector<ItemPopoverButton> ItemPopover::ActionButtons(const ITEM& item) const
{
    const ItemFacts facts = FactsFor(*m_target, item);
    std::vector<ItemPopoverButton> buttons;
    for (const ItemAction action : ActionsFor(facts))
    {
        const wchar_t* label =
            action == ItemAction::Transfer ? TransferLabelOf(facts.place, TransferTargetFor(facts)) : LabelOf(action);
        buttons.push_back(
            {.action = Rml::String(ActionName(action)), .label = Narrow(label), .danger = action == ItemAction::Drop});
    }
    return buttons;
}

// The potion strip's slots, numbered from the left, each with what it holds now.
std::vector<ItemPopoverButton> ItemPopover::SlotButtons() const
{
    std::vector<ItemPopoverButton> buttons;
    for (int slot = 0; slot < mu::ui::window::HOTKEY_COUNT; ++slot)
    {
        ItemPopoverButton button{.action = Rml::String(ActionName(ItemAction::ShortcutSlot)),
                                 .label = std::to_string(slot + 1),
                                 .slot = slot,
                                 .detail = "-"};
        ITEM held{};
        held.Type = static_cast<short>(g_pMainFrame->GetItemHotKey(slot));
        held.Level = g_pMainFrame->GetItemHotKeyLevel(slot);
        if (held.Type >= 0)
            button.detail = Narrow(DescribeItemTooltipName(held).text.c_str());
        buttons.push_back(std::move(button));
    }
    buttons.push_back({.action = Rml::String(ActionName(ItemAction::ShortcutBack)),
                       .label = Narrow(LabelOf(ItemAction::ShortcutBack))});
    return buttons;
}

void ItemPopover::SyncContent(const ITEM& item)
{
    std::vector<ItemPopoverButton> buttons = m_choosingSlot ? SlotButtons() : ActionButtons(item);
    Model& model = m_view.GetModel();
    if (model.buttons != buttons)
    {
        model.buttons = std::move(buttons);
        m_view.MarkDirty("buttons");
    }
    auto& binder = m_view.Binder();
    SyncField(binder, &Model::closeLabel, "close_label", Narrow(I18N::Game::TouchItemClose));
    SyncField(binder, &Model::cancelLabel, "cancel_label", Narrow(I18N::Game::TouchItemCancel));
}

// Beside the item windows when the workspace shows them side by side (in the column it leaves for the popover),
// else beside the item's grid on the side with more room; its middle level with the item's, kept on the screen.
void ItemPopover::Place()
{
    Rml::ElementDocument* document = m_view.Document();
    Rml::Element* panel = document != nullptr ? document->GetElementById(PanelId) : nullptr;
    float x = 0.f, y = 0.f, width = 0.f, height = 0.f;
    if (panel == nullptr || !TargetBox(*m_target, x, y, width, height))
        return;
    const Rml::Vector2f size = panel->GetBox().GetSize(Rml::BoxArea::Border);
    const Rml::Vector2i screen = document->GetContext()->GetDimensions();
    if (size.x <= 0.f || size.y <= 0.f)
        return;

    Span keep{x, x + width};
    bool preferLeft = false;
    if (!UI::Placement::ContainSlotsSpan(keep.left, keep.right))
    {
        float gridLeft = x;
        float gridRight = x + width;
        if (TargetGridSpan(*m_target, gridLeft, gridRight))
            keep = {std::min(x, gridLeft), std::max(x + width, gridRight)};
        preferLeft = x + width / 2.f > static_cast<float>(screen.x) / 2.f;
    }
    const PopoverRoom room{static_cast<float>(screen.x), ItemGap, ScreenMargin};
    float left = PopoverLeftBeside(keep, size.x, preferLeft, room);
    float top = y + height / 2.f - size.y / 2.f;
    left = std::clamp(left, ScreenMargin, std::max(ScreenMargin, static_cast<float>(screen.x) - size.x - ScreenMargin));
    top = std::clamp(top, ScreenMargin, std::max(ScreenMargin, static_cast<float>(screen.y) - size.y - ScreenMargin));
    SyncField(m_view.Binder(), &Model::left, "left", std::round(left));
    SyncField(m_view.Binder(), &Model::top, "top", std::round(top));
}

void ItemPopover::Perform(ItemAction action, int slot)
{
    if (!m_target)
        return;
    const ItemTarget target = *m_target;
    ITEM* item = Resolve(target);
    if (item == nullptr)
    {
        Hide();
        return;
    }

    const auto& controller = g_pMyInventory->GetActionController();
    switch (action)
    {
    case ItemAction::Use:
        controller.UseItem(target.grid, item);
        break;
    case ItemAction::Shortcut:
    case ItemAction::ShortcutBack:
        // The popover stays, with the slots or the actions again.
        m_choosingSlot = action == ItemAction::Shortcut;
        return;
    case ItemAction::ShortcutSlot:
        if (slot >= 0 && slot < mu::ui::window::HOTKEY_COUNT)
        {
            mu::ui::window::CMyInventory::AssignItemHotKey(slot, *item);
            UI::Touch::TapFeedback();
        }
        break;
    case ItemAction::Equip:
        controller.EquipItem(target.grid, item);
        break;
    case ItemAction::Unequip:
        g_pMyInventory->UnequipToInventory(target.equipmentSlot);
        break;
    case ItemAction::Buy:
        if (target.place == ItemPlace::NpcShop)
            g_pNPCShop->BuyItem(item);
        else if (target.place == ItemPlace::PersonalShop)
            g_pPurchaseShopInventory->BuyItemAt(target.grid->GetIndexByItem(item));
        break;
    case ItemAction::Sell:
        controller.SellItem(target.grid, item);
        break;
    case ItemAction::Deposit:
        if (g_pItemBankWindow != nullptr)
            g_pItemBankWindow->DepositOne(*item);
        break;
    case ItemAction::Move:
    case ItemAction::Apply:
        PickUp(*item, action == ItemAction::Apply);
        return;
    case ItemAction::Drop:
        AskToDrop(*item);
        break;
    case ItemAction::Transfer:
        TransferItem(target, *item, TransferTargetFor(FactsFor(target, *item)));
        break;
    case ItemAction::TransferAll:
        g_pMixInventory->PlaceAllOf(*item);
        break;
    case ItemAction::ChangePrice:
        g_pMyShopInventory->EditPriceOf(*item);
        break;
    case ItemAction::Count:
        break;
    }
    Hide();
}

// Picks the item up as a click on it does, and asks where it goes.
void ItemPopover::PickUp(ITEM& item, bool applying)
{
    const ItemTarget target = *m_target;
    // Asked before the item leaves its grid.
    std::vector<const CInventoryCtrl*> grids;
    if (!applying)
        grids = MoveTargetGrids(target, item);
    Hide();
    bool picked = false;
    if (target.IsEquipment())
    {
        picked = g_pMyInventory->PickUpEquipped(target.equipmentSlot);
    }
    // Held by its middle: the finger is on the popover's button, not on the item.
    else if (CInventoryCtrl::CreatePickedItem(target.grid, &item, false))
    {
        target.grid->RemoveItem(&item);
        picked = true;
    }
    if (!picked)
        return;

    m_moving = true;
    CInventoryCtrl::SetTouchMoveTargets(std::move(grids));
    auto& binder = m_view.Binder();
    SyncField(binder, &Model::movingText, "moving_text",
              Narrow(applying ? I18N::Game::TouchItemApplying : I18N::Game::TouchItemMoving));
    SyncField(binder, &Model::moving, "moving", true);
}

void ItemPopover::AskToDrop(ITEM& item)
{
    mu::ui::window::GenericDialogConfig config;
    config.showCancel = true;
    config.item3D = item;
    config.primaryLabel = I18N::Game::TouchItemDrop;
    config.cancelLabel = I18N::Game::TouchItemCancel;
    config.lines = {{I18N::Game::TouchItemDropConfirm, true}};
    config.onPrimary = [target = *m_target]
    {
        if (ITEM* dropped = Resolve(target); dropped != nullptr && target.grid != nullptr)
            g_pMyInventory->GetActionController().DropItem(target.grid, dropped);
    };
    mu::ui::window::g_pGenericConfirmDialog->Show(std::move(config));
}

bool ItemPopover::Close()
{
    if (m_moving)
    {
        EndMoving(true);
        return true;
    }
    if (m_sorter.IsRunning())
    {
        m_sorter.Stop();
        return true;
    }
    if (m_target)
    {
        Hide();
        return true;
    }
    return false;
}

void ItemPopover::Sort()
{
    if (!Core::Input::Touch::IsEnabled())
        return;
    Hide();
    m_sorter.Start();
}
} // namespace UI::Inventory::Touch
