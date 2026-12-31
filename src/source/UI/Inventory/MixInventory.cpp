
#include "stdafx.h"
#include "Core/Input/TouchInput.h"
#include "Core/Utilities/Random.h"
#include "UI/Inventory/MixInventory.h"
#include "UI/Inventory/HeldItemPlacement.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Placement/WindowPlacement.h"
#include "UI/RmlBridge/RmlElementBox.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/RmlBridge/RmlWindowClose.h"
#include "UI/Dialogs/CustomMessageBox.h"
#include "UI/Dialogs/GenericConfirmDialog.h"
#include "UI/Core/WindowCommon.h" // ShowChaosMixMenuDialog
#include "GameLogic/Items/MixMgr.h"
#include "GameLogic/Items/CraftingBonus.h"
#include "GameLogic/Items/CraftingPreview.h"
#include "Render/Models/ZzzBMD.h"
#include "Render/Effects/ZzzEffect.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzInventory.h"
#include "Engine/Object/ZzzInterface.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ZzzCharacter.h"
#include "I18N/All.h"
#include "Core/Text/WideFormat.h"

#include "Audio/DSPlaySound.h"
#include "Network/Server/SocketSystem.h"

// RmlUi migration -- see this class's header comment.
#include "Render/RmlUi/RmlUiRuntime.h"
#include "UI/RmlBridge/RmlTheme.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlNativeTextSize.h"
#include "Core/Utilities/StringUtils.h"
#include <RmlUi/Core/ComputedValues.h>
#include <algorithm>
#include <array>
#include "UI/RmlBridge/RmlSyncField.h"
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/ElementUtilities.h>

using namespace SEASON3B;
using namespace mu::ui::window;

namespace
{
// Native RenderText(x, y, text, boxWidth, ...) scales a line down to fit boxWidth
// (UI::Scaling::FontScaleForBounds). The factor for a line measured in `probe`'s font (a bold
// 1em element of this window); 1 = fits or no probe. `probeUnitsPerLayoutUnit` converts the
// probe's measurement to the window's own layout units, in which boxWidth is given (a theme may
// lay its text out in physical pixels inside a counter-scaled layer). Like native, a line never
// shrinks below the minimum font size (`minimumFit` of the current one); longer lines overflow.
float TextFitScale(Rml::Element* probe, const wchar_t* text, float boxWidth, float probeUnitsPerLayoutUnit,
                   float minimumFit)
{
    if (probe == nullptr || text == nullptr || text[0] == L'\0' || probeUnitsPerLayoutUnit <= 0.f)
        return 1.f;
    const float width =
        static_cast<float>(Rml::ElementUtilities::GetStringWidth(probe, StringUtils::WideToNarrow(text))) /
        probeUnitsPerLayoutUnit;
    return width <= boxWidth ? 1.f : std::max(boxWidth / width, minimumFit);
}

// The castle senior mix's description, in row order.
const wchar_t* const* const kCastleSeniorDescription[] = {
    &I18N::Game::BraveOne,        &I18N::Game::NowYouHaveBecome, &I18N::Game::ALordOfTheCastle,
    &I18N::Game::MayTheBlessings, &I18N::Game::OfTheGuardian,    &I18N::Game::BeUponYou,
};
constexpr int kCastleSeniorDescriptionRows = static_cast<int>(std::size(kCastleSeniorDescription));

// The success rate line of the mix window, for the mix types that show one.
struct SuccessRateLine
{
    bool show = false;
    std::wstring text;
    // A chaos-rate bonus of the Crywolf fortress is in the shown rate (the event tickets).
    bool boosted = false;
    // The success rate the line shows, the bonus included.
    int rate = 0;
};

// The format of the success rate line of a mix type that shows one; nullptr for the others.
const wchar_t* SuccessRateFormat(int mixType)
{
    switch (mixType)
    {
    case SEASON3A::MIXTYPE_GOBLIN_NORMAL:
    case SEASON3A::MIXTYPE_GOBLIN_CHAOSITEM:
    case SEASON3A::MIXTYPE_GOBLIN_ADD380:
    case SEASON3A::MIXTYPE_EXTRACT_SEED:
    case SEASON3A::MIXTYPE_SEED_SPHERE:
        return I18N::Game::MixSuccessRate;
    case SEASON3A::MIXTYPE_TRAINER:
        return I18N::Game::MixResurrectionRate;
    case SEASON3A::MIXTYPE_OSBOURNE:
    case SEASON3A::MIXTYPE_ELPIS:
        return I18N::Game::MixRefiningRate;
    default:
        return nullptr;
    }
}

SuccessRateLine DescribeSuccessRate(int mixType)
{
    SuccessRateLine line;
    const wchar_t* format = SuccessRateFormat(mixType);
    if (format == nullptr)
        return line;

    line.show = true;
    line.rate = g_MixRecipeMgr.GetSuccessRate();
    wchar_t text[256] = {};
    mu_swprintf(text, format, line.rate);
    line.boosted = g_MixRecipeMgr.IsReadyToMix() && g_MixRecipeMgr.GetPlusChaosRate() > 0 &&
                   g_MixRecipeMgr.GetCurRecipe()->m_bMixOption == 'F';
    if (line.boosted)
    {
        Core::Text::AppendFormatted(text, L" + %d%%", g_MixRecipeMgr.GetPlusChaosRate());
        constexpr int kMaximumSuccessRate = 100;
        line.rate = std::min(line.rate + g_MixRecipeMgr.GetPlusChaosRate(), kMaximumSuccessRate);
    }
    line.text = text;
    return line;
}

// The three kinds of combination of the Chaos Goblin, which its first step chooses between.
bool IsChaosGoblinMix(int mixType)
{
    return mixType == SEASON3A::MIXTYPE_GOBLIN_NORMAL || mixType == SEASON3A::MIXTYPE_GOBLIN_CHAOSITEM ||
           mixType == SEASON3A::MIXTYPE_GOBLIN_ADD380;
}

// The castle's tax the machine adds to the zen, in percent. A PC shows it for every machine and player, as it always
// did; the touch layout shows what the server takes (GameLogic/Items/CraftingBonus.h).
int ShownTaxRate(int mixType)
{
    if (!Core::Input::Touch::IsEnabled())
        return g_nChaosTaxRate;
    return GameLogic::Crafting::ChargedTaxRate(g_nChaosTaxRate, IsChaosGoblinMix(mixType),
                                               GameLogic::Crafting::CurrentCraftingBonus());
}

int CountItemsOfType(CInventoryCtrl& grid, int type)
{
    int count = 0;
    for (size_t i = 0; i < grid.GetNumberOfItems(); ++i)
    {
        if (grid.GetItem(static_cast<int>(i))->Type == type)
            ++count;
    }
    return count;
}

// The kind of a part of the bonus line, as the theme colours it.
const char* BonusPartKind(GameLogic::Crafting::CraftingBonusPart::Kind kind)
{
    using Kind = GameLogic::Crafting::CraftingBonusPart::Kind;
    switch (kind)
    {
    case Kind::Positive:
        return "bonus-positive";
    case Kind::Negative:
        return "bonus-negative";
    default:
        return "bonus-total";
    }
}
} // namespace

CMixInventory::CMixInventory()
{
    m_pNewUIMng = NULL;
    m_pNewInventoryCtrl = NULL;
    m_iMixState = MIX_READY;
    m_iMixEffectTimer = 0;
}
CMixInventory::~CMixInventory() { Release(); }

bool CMixInventory::Create(CManager* pNewUIMng)
{
    if (NULL == pNewUIMng || NULL == g_pNewItemMng)
        return false;

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(mu::ui::window::INTERFACE_MIXINVENTORY, this);

    m_pNewInventoryCtrl = new CInventoryCtrl;
    if (false == m_pNewInventoryCtrl->Create(STORAGE_TYPE::CHAOS_MIX, g_pNewItemMng, this, 8, 4))
    {
        SAFE_DELETE(m_pNewInventoryCtrl);
        return false;
    }


    m_pNewInventoryCtrl->GetSquareColorNormal(m_fInventoryColor);
    m_pNewInventoryCtrl->GetSquareColorWarning(m_fInventoryWarningColor);

    BuildRmlUi();

    Show(false);

    return true;
}

void CMixInventory::BindRmlModel(Rml::DataModelConstructor& c, MixInventoryRmlModel& model)
{
    UI::RmlBridge::BindWindowClose(c, mu::ui::window::INTERFACE_MIXINVENTORY);
    UI::Items::RegisterItemGridCells(c);
    c.Bind("grid_cells", &model.gridCells);
    c.Bind("text_px", &model.textPx);
    c.Bind("title", &model.title);
    c.Bind("touch", &model.touch);
    c.Bind("choosing", &model.choosing);
    c.Bind("choice_prompt", &model.choicePrompt);
    auto choice = c.RegisterStruct<MixChoice>();
    choice.RegisterMember("label", &MixChoice::label);
    choice.RegisterMember("detail", &MixChoice::detail);
    choice.RegisterMember("type", &MixChoice::type);
    c.RegisterArray<std::vector<MixChoice>>();
    c.Bind("choices", &model.choices);
    c.Bind("touch_mix_label", &model.touchMixLabel);
    c.Bind("touch_mix_ready", &model.touchMixReady);
    c.Bind("touch_back", &model.touchBack);
    c.Bind("touch_back_ready", &model.touchBackReady);
    c.Bind("touch_back_label", &model.touchBackLabel);
    c.Bind("touch_notice", &model.touchNotice);
    c.Bind("touch_notice_kind", &model.touchNoticeKind);
    c.Bind("mix_visible", &model.mixVisible);
    c.Bind("mix_locked", &model.mixLocked);
    c.Bind("mix_tooltip", &model.mixTooltip);

    c.Bind("show_tax_rate", &model.showTaxRate);
    c.Bind("tax_rate_text", &model.taxRateText);
    c.Bind("tax_rate_fit", &model.taxRateFit);

    c.Bind("show_recipe", &model.showRecipe);
    c.Bind("recipe_line1", &model.recipeLine1);
    c.Bind("recipe_line2", &model.recipeLine2);
    c.Bind("show_recipe_line2", &model.showRecipeLine2);
    c.Bind("recipe_ready", &model.recipeReady);

    // The lines are registered before the first of them is bound: RmlUi refuses to bind a variable of a type it
    // doesn't know yet (it only logs a warning), and the document then never shows it.
    auto mixLine = c.RegisterStruct<MixLine>();
    mixLine.RegisterMember("text", &MixLine::text);
    mixLine.RegisterMember("kind", &MixLine::kind);
    mixLine.RegisterMember("row", &MixLine::row);
    mixLine.RegisterMember("align_left", &MixLine::alignLeft);
    mixLine.RegisterMember("fit", &MixLine::fit);
    c.RegisterArray<std::vector<MixLine>>();

    c.Bind("show_success_rate", &model.showSuccessRate);
    c.Bind("success_rate_text", &model.successRateText);
    c.Bind("success_boosted", &model.successBoosted);
    c.Bind("bonus_parts", &model.bonusParts);

    c.Bind("show_required_zen", &model.showRequiredZen);
    c.Bind("required_zen_text", &model.requiredZenText);

    c.Bind("show_prediction", &model.showPrediction);
    c.Bind("prediction_text", &model.predictionText);

    c.Bind("source_lines", &model.sourceLines);
    c.Bind("status_lines", &model.statusLines);
    c.Bind("advice_lines", &model.adviceLines);
    c.Bind("description_lines", &model.descriptionLines);
    c.Bind("descriptions_lowered", &model.descriptionsLowered);
    c.Bind("touch_lines", &model.touchLines);

    c.Bind("show_socket_prompt", &model.showSocketPrompt);
    c.Bind("socket_prompt_text", &model.socketPromptText);

    c.Bind("show_socket_list", &model.showSocketList);
    auto socketLine = c.RegisterStruct<SocketListLine>();
    socketLine.RegisterMember("text", &SocketListLine::text);
    socketLine.RegisterMember("index", &SocketListLine::index);
    socketLine.RegisterMember("selected", &SocketListLine::selected);
    c.RegisterArray<std::vector<SocketListLine>>();
    c.Bind("socket_lines", &model.socketLines);

    c.BindEventCallback("mix_inventory_select_socket",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
        {
            if (arguments.size() == 1)
                SelectSocket(arguments[0].Get<int>(-1));
        });

    c.BindEventCallback("mix_inventory_choose",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                        {
                            if (arguments.size() == 1)
                                ChooseMixType(arguments[0].Get<int>(SEASON3A::MIXTYPE_GOBLIN_NORMAL));
                        });
    c.BindEventCallback("mix_inventory_back",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
                        {
                            PlayBuffer(SOUND_CLICK01);
                            StepBack();
                        });

    c.BindEventCallback("mix_inventory_mix_click",
        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
        {
            // Mirrors the old BtnProcess()'s MIX_FINISHED gate (native button was
            // simply not rendered/updated in that state; the RmlUi button is hidden
            // via mix_visible for the same reason, this is defense in depth).
            if (GetMixState() == MIX_FINISHED || m_ChoosingType || m_Returner.IsRunning() || m_Filler.IsRunning())
                return;
            Mix();
        });
}

void CMixInventory::OnRmlReloaded()
{
    m_SocketTextDirty = true;
}

void CMixInventory::BuildRmlUi()
{
    m_RmlView.Ensure();
}

void CMixInventory::Release()
{
    m_ItemTarget.Disable();

    SAFE_DELETE(m_pNewInventoryCtrl);

    if (m_pNewUIMng)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = NULL;
    }
    m_RmlView.Release();
}

void CMixInventory::SetMixState(int iMixState)
{
    m_iMixState = iMixState;

    if (iMixState == MIX_REQUESTED)
    {
        m_iMixEffectTimer = 50;
        m_pNewInventoryCtrl->LockInventory();
        g_pMyInventory->GetInventoryCtrl()->LockInventory();
    }
    else
    {
        m_pNewInventoryCtrl->UnlockInventory();
        g_pMyInventory->GetInventoryCtrl()->UnlockInventory();
    }
    // Mix button's locked look (mix_locked) is refreshed from SyncRmlModel() each Update(), same
    // as it reads GetMixState() -- no need to push it from here too.
}

bool CMixInventory::InsertItem(int iIndex, std::span<const BYTE> pbyItemPacket)
{
    if (m_pNewInventoryCtrl)
        return m_pNewInventoryCtrl->AddItem(iIndex, pbyItemPacket);
    return false;
}

void CMixInventory::DeleteItem(int iIndex)
{
    if (m_pNewInventoryCtrl)
    {
        ITEM* pItem = m_pNewInventoryCtrl->FindItem(iIndex);
        if (pItem != NULL)
            m_pNewInventoryCtrl->RemoveItem(pItem);
    }
}

void CMixInventory::DeleteAllItems()
{
    if (m_pNewInventoryCtrl)
        m_pNewInventoryCtrl->RemoveAllItems();
}

void CMixInventory::OpeningProcess()
{
    g_MixRecipeMgr.SetPlusChaosRate(0);
    GameLogic::Crafting::ClearCurrentCraftingPreview();
    SocketClient->ToGameServer()->SendCrywolfChaosRateBenefitRequest();

    SetMixState(mu::ui::window::CMixInventory::MIX_READY);
    m_ChoosingType = false;
    m_Returner.Stop();
    m_Filler.Stop();
    ClearNotice();

    if (g_MixRecipeMgr.GetMixInventoryType() == SEASON3A::MIXTYPE_GOBLIN_NORMAL)
    {
        // On a phone the kind is chosen in the window itself.
        if (Core::Input::Touch::IsEnabled())
            ShowTypeChoice();
        else
            mu::ui::window::ShowChaosMixMenuDialog();
    }
}

bool CMixInventory::ClosingProcess()
{
    if (g_pMixInventory->GetInventoryCtrl()->GetNumberOfItems() > 0 || CInventoryCtrl::GetPickedItem() != NULL)
    {
        Report(Core::Input::Touch::IsEnabled() ? I18N::Game::TouchMixTakeOutFirst
                                               : I18N::Game::CloseInventoryAfterMovingYourItemsInTheInventory);
        return false;
    }

    switch (g_MixRecipeMgr.GetMixInventoryType())
    {
    case SEASON3A::MIXTYPE_GOBLIN_NORMAL:
    case SEASON3A::MIXTYPE_GOBLIN_CHAOSITEM:
    case SEASON3A::MIXTYPE_GOBLIN_ADD380:
    case SEASON3A::MIXTYPE_CASTLE_SENIOR:
    case SEASON3A::MIXTYPE_OSBOURNE:
    case SEASON3A::MIXTYPE_JERRIDON:
    case SEASON3A::MIXTYPE_ELPIS:
    case SEASON3A::MIXTYPE_CHAOS_CARD:
    case SEASON3A::MIXTYPE_CHERRYBLOSSOM:
    case SEASON3A::MIXTYPE_EXTRACT_SEED:
    case SEASON3A::MIXTYPE_SEED_SPHERE:
        SocketClient->ToGameServer()->SendCraftingDialogCloseRequest();
        break;
    case SEASON3A::MIXTYPE_TRAINER:
        SocketClient->ToGameServer()->SendCloseNpcRequest();
        break;
    case SEASON3A::MIXTYPE_ATTACH_SOCKET:
    case SEASON3A::MIXTYPE_DETACH_SOCKET:
        m_SocketSelection.ClearSelection();
        SocketClient->ToGameServer()->SendCraftingDialogCloseRequest();
        break;
    default:
        break;
    }
    g_pMixInventory->DeleteAllItems();
    g_MixRecipeMgr.ClearCheckRecipeResult();
    return true;
}

void CMixInventory::ShowTypeChoice()
{
    m_ChoosingType = true;
    ClearNotice();
    // After a finished mix the machine is ready for the next one.
    SetMixState(MIX_READY);
}

void CMixInventory::ChooseMixType(int type)
{
    if (!m_ChoosingType || !IsVisible() || !IsChaosGoblinMix(type))
        return;
    PlayBuffer(SOUND_CLICK01);
    g_MixRecipeMgr.SetMixType(type);
    m_ChoosingType = false;
}

bool CMixInventory::StepBack()
{
    if (!Core::Input::Touch::IsEnabled() || !IsVisible() || m_ChoosingType ||
        !IsChaosGoblinMix(g_MixRecipeMgr.GetMixInventoryType()))
        return false;
    // A mix or a move the server hasn't answered yet, or the items on their way: Back waits, and closes nothing.
    if (GetMixState() == MIX_REQUESTED || m_Returner.IsRunning() || m_Filler.IsRunning() || EquipmentItem)
        return true;
    if (CInventoryCtrl::GetPickedItem() != nullptr)
        CInventoryCtrl::BackupPickedItem();
    ClearNotice();
    m_Returner.Start();
    UpdateReturn();
    return true;
}

void CMixInventory::UpdateReturn()
{
    using Result = UI::Inventory::Touch::MixReturner::Result;
    const std::optional<Result> result = m_Returner.Tick();
    if (!result)
        return;
    if (*result == Result::Done)
    {
        ShowTypeChoice();
        return;
    }
    Report(*result == Result::NoRoom ? I18N::Game::TouchMixNoRoom : I18N::Game::TouchMixReturnStopped);
}

void CMixInventory::Report(const std::wstring& text)
{
    if (Core::Input::Touch::IsEnabled())
        m_Notice = {text, Notice::Kind::Error};
    else
        g_pSystemLogBox->AddText(text.c_str(), mu::ui::window::TYPE_ERROR_MESSAGE);
}

void CMixInventory::ClearNotice()
{
    m_Notice = {};
}

void CMixInventory::ShowResult(bool succeeded, const std::wstring& text)
{
    if (!Core::Input::Touch::IsEnabled() || !IsVisible())
        return;
    const wchar_t* plain = succeeded ? I18N::Game::ChaosCombinationHasSucceeded : I18N::Game::ChaosCombinationHasFailed;
    m_Notice = {text.empty() ? std::wstring(plain) : text, succeeded ? Notice::Kind::Good : Notice::Kind::Error};
}

void CMixInventory::UpdateNotice()
{
    if (!Core::Input::Touch::IsEnabled())
        return;
    const bool handBusy = CInventoryCtrl::GetPickedItem() != nullptr;
    if (handBusy && !m_HandWasBusy)
        ClearNotice();
    m_HandWasBusy = handBusy;
    // Several combinations in one visit: on a PC the window is closed and opened again for the next.
    if (GetMixState() == MIX_FINISHED && !handBusy && !EquipmentItem && m_pNewInventoryCtrl->GetNumberOfItems() == 0)
        SetMixState(MIX_READY);
}

std::wstring CMixInventory::NoticeText() const
{
    std::wstring text = m_Notice.text;
    const bool finished = m_iMixState == MIX_FINISHED && m_pNewInventoryCtrl->GetNumberOfItems() > 0;
    // The Elpis tells how many of the gemstones became jewels: the result alone only says whether any did.
    if (finished && m_Notice.kind == Notice::Kind::Good && m_RefinedGemstones > 0 &&
        g_MixRecipeMgr.GetMixInventoryType() == SEASON3A::MIXTYPE_ELPIS)
    {
        wchar_t counted[128] = {};
        mu_swprintf(counted, I18N::Game::TouchMixGemstonesRefined,
                    CountItemsOfType(*m_pNewInventoryCtrl, ITEM_JEWEL_OF_HARMONY), m_RefinedGemstones);
        text = counted;
    }
    if (finished)
    {
        if (!text.empty())
        {
            // Some of the game's results end without a full stop.
            if (std::wstring_view(L".!?").find(text.back()) == std::wstring_view::npos)
                text += L'.';
            text += L' ';
        }
        text += I18N::Game::TouchMixTakeOut;
    }
    return text;
}

bool CMixInventory::TakesAllOf(ITEM* item)
{
    return Core::Input::Touch::IsEnabled() && item != nullptr && item->Type == ITEM_GEMSTONE &&
           g_MixRecipeMgr.GetMixInventoryType() == SEASON3A::MIXTYPE_ELPIS && !m_Filler.IsRunning() &&
           TakesItem(item) && CountItemsOfType(*g_pMyInventory->GetInventoryCtrl(), item->Type) > 1;
}

void CMixInventory::PlaceAllOf(const ITEM& item)
{
    ClearNotice();
    m_Filler.Start(item.Type);
}

void CMixInventory::FollowLayout()
{
    if (!Core::Input::Touch::IsEnabled())
        return;
    const auto& model = m_RmlView.GetModel();
    const bool tall = !model.descriptionLines.empty() || model.showSocketList || model.showSocketPrompt;
    if (tall != m_TallLayout)
    {
        m_TallLayout = tall;
        // The document takes the class over with its next update, so this frame would still measure the old size.
        constexpr int FramesUntilLaidOut = 2;
        m_FramesToPlace = FramesUntilLaidOut;
    }
    if (m_FramesToPlace > 0)
    {
        --m_FramesToPlace;
        UI::Placement::Invalidate();
    }
}

bool CMixInventory::IsTakingItems() const
{
    return m_iMixState == MIX_READY && !m_ChoosingType && !m_Returner.IsRunning();
}

bool CMixInventory::IsPointerOverPanel()
{
    // #panel takes no pointer events, so the grid's clicks stay native; its drawn box still holds
    // the pointer.
    Rml::ElementDocument* document = m_RmlView.Document();
    return UI::RmlBridge::IsPointerWithin(document != nullptr ? document->GetElementById("panel") : nullptr);
}

bool CMixInventory::UpdateMouseEvent()
{
    if (m_pNewInventoryCtrl && false == m_pNewInventoryCtrl->UpdateMouseEvent())
        return false;

    if (true == InventoryProcess())
        return false;


    if (IsPointerOverPanel())
    {
        if (mu::ui::window::IsPress(VK_RBUTTON))
        {
            // Right-click sends a craft-box item back to the inventory.
            ProcessMixItemAutoMoveToInventory();
            MouseRButton = false;
            MouseRButtonPop = false;
            MouseRButtonPush = false;
            return false;
        }

        if (mu::ui::window::IsNone(VK_LBUTTON) == false)
        {
            return false;
        }
    }

    return true;
}
bool CMixInventory::UpdateKeyEvent()
{
    return true;
}
bool CMixInventory::Update()
{
    if (m_pNewInventoryCtrl && false == m_pNewInventoryCtrl->Update())
        return false;

    if (IsVisible())
    {
        // The mix sparkle runs down while it shows.
        if (m_iMixEffectTimer > 0)
            m_iMixEffectTimer -= REFERENCE_FRAME_STEP;
        UpdateReturn();
        if (m_Filler.Tick())
            Report(I18N::Game::TouchMixFillStopped);
        UpdateNotice();
        CheckMixInventory();
        RefreshSocketOptions();
    }

    SyncRmlModel();
    return true;
}
bool CMixInventory::Render()
{
    if (m_pNewInventoryCtrl)
        m_pNewInventoryCtrl->Render();
    return true;
}

void CMixInventory::SyncRmlModel()
{
    m_ItemTarget.Sync(m_RmlView.Document() ? m_RmlView.Document()->GetElementById("item_view") : nullptr, IsVisible());
    if (!m_RmlView.Document()) return;
    UI::RmlBridge::SyncDocumentVisibility(m_RmlView.Document(), IsVisible());
    if (!IsVisible())
        return;

    if (m_pNewInventoryCtrl)
        m_pNewInventoryCtrl->FollowGridPx(m_RmlView.Document(), "item_grid");
    if (m_pNewInventoryCtrl && m_RmlView.GetModel().gridCells != m_pNewInventoryCtrl->Cells())
    {
        m_RmlView.GetModel().gridCells = m_pNewInventoryCtrl->Cells();
        m_RmlView.MarkDirty("grid_cells");
    }
    UI::RmlBridge::SyncNativeTextSize(m_RmlView.Binder());

    auto& model = m_RmlView.GetModel();
    auto syncWide = [&](Rml::String MixInventoryRmlModel::* field, const char* boundName, const wchar_t* text)
    {
        const Rml::String value = StringUtils::WideToNarrow(text);
        if (model.*field != value) { model.*field = value; m_RmlView.MarkDirty(boundName); }
    };
    auto syncBool = [&](bool MixInventoryRmlModel::* field, const char* boundName, bool value)
    {
        if (model.*field != value) { model.*field = value; m_RmlView.MarkDirty(boundName); }
    };

    // Former RenderFrame() title switch -- same cases, same strings, now driving this RmlUi title
    // span instead of a native RenderText() call.
    const wchar_t* titleText = I18N::Game::Chaos;
    switch (g_MixRecipeMgr.GetMixInventoryType())
    {
    case SEASON3A::MIXTYPE_GOBLIN_NORMAL:    titleText = I18N::Game::RegularCombination; break;
    case SEASON3A::MIXTYPE_GOBLIN_CHAOSITEM: titleText = I18N::Game::ChaosWeaponCombination; break;
    case SEASON3A::MIXTYPE_GOBLIN_ADD380:    titleText = I18N::Game::ItemOptionCombination; break;
    case SEASON3A::MIXTYPE_CASTLE_SENIOR:    titleText = I18N::Game::Store1640; break;
    case SEASON3A::MIXTYPE_TRAINER:          titleText = I18N::Game::ResurrectSpirit; break;
    case SEASON3A::MIXTYPE_OSBOURNE:         titleText = I18N::Game::Refine; break;
    case SEASON3A::MIXTYPE_JERRIDON:         titleText = I18N::Game::Restore; break;
    case SEASON3A::MIXTYPE_ELPIS:            titleText = I18N::Game::Refine; break;
    case SEASON3A::MIXTYPE_CHAOS_CARD:       titleText = I18N::Game::ChaosCardCombination; break;
    case SEASON3A::MIXTYPE_CHERRYBLOSSOM:    titleText = I18N::Game::SpiritOfCherryBlossoms; break;
    case SEASON3A::MIXTYPE_EXTRACT_SEED:     titleText = I18N::Game::Extraction; break;
    case SEASON3A::MIXTYPE_SEED_SPHERE:      titleText = I18N::Game::Assembly; break;
    case SEASON3A::MIXTYPE_ATTACH_SOCKET:    titleText = I18N::Game::Application; break;
    case SEASON3A::MIXTYPE_DETACH_SOCKET:    titleText = I18N::Game::Destruction; break;
    default:                                 titleText = I18N::Game::Chaos; break;
    }
    if (m_ChoosingType)
        titleText = I18N::Game::TouchMixTitle;
    syncWide(&MixInventoryRmlModel::title, "title", titleText);

    // Mirrors RenderFrame()'s former end-of-function tooltip switch (m_BtnMix.ChangeToolTipText()
    // per mix type) -- same cases, same strings, now driving the RmlUi Mix button's tooltip span.
    const wchar_t* tooltipText = I18N::Game::Combining;
    switch (g_MixRecipeMgr.GetMixInventoryType())
    {
    case SEASON3A::MIXTYPE_TRAINER:       tooltipText = I18N::Game::Resurrection; break;
    case SEASON3A::MIXTYPE_OSBOURNE:      tooltipText = I18N::Game::Refine; break;
    case SEASON3A::MIXTYPE_JERRIDON:      tooltipText = I18N::Game::Restore; break;
    case SEASON3A::MIXTYPE_ELPIS:         tooltipText = I18N::Game::Refine; break;
    case SEASON3A::MIXTYPE_EXTRACT_SEED:  tooltipText = I18N::Game::Extraction; break;
    case SEASON3A::MIXTYPE_SEED_SPHERE:   tooltipText = I18N::Game::Assembly; break;
    case SEASON3A::MIXTYPE_ATTACH_SOCKET: tooltipText = I18N::Game::Application; break;
    case SEASON3A::MIXTYPE_DETACH_SOCKET: tooltipText = I18N::Game::Destruction; break;
    default:                              tooltipText = I18N::Game::Combining; break;
    }
    syncWide(&MixInventoryRmlModel::mixTooltip, "mix_tooltip", tooltipText);

    // Mirrors RenderFrame()'s former early-return-at-MIX_FINISHED (which stopped the button from
    // rendering at all) and SetMixState()'s former m_BtnMix.Lock()/UnLock() calls.
    syncBool(&MixInventoryRmlModel::mixVisible, "mix_visible", GetMixState() != MIX_FINISHED);
    syncBool(&MixInventoryRmlModel::mixLocked, "mix_locked", GetMixState() == MIX_REQUESTED);

    SyncTouchModel();
    SyncMixContentModel();
    SyncSocketListModel();
    FollowLayout();
}

void CMixInventory::SyncTouchModel()
{
    using Model = MixInventoryRmlModel;
    auto& binder = m_RmlView.Binder();
    const bool touch = Core::Input::Touch::IsEnabled();
    SyncField(binder, &Model::touch, "touch", touch);
    SyncField(binder, &Model::choosing, "choosing", m_ChoosingType);
    if (!touch)
        return;

    const auto narrow = [](const wchar_t* text) { return Rml::String(StringUtils::WideToNarrow(text)); };
    SyncField(binder, &Model::choicePrompt, "choice_prompt", narrow(I18N::Game::TouchMixPrompt));
    std::vector<MixChoice> choices = {
        {narrow(I18N::Game::RegularCombination), narrow(I18N::Game::TouchMixRegularDetail),
         SEASON3A::MIXTYPE_GOBLIN_NORMAL},
        {narrow(I18N::Game::ChaosWeaponCombination), narrow(I18N::Game::TouchMixWeaponDetail),
         SEASON3A::MIXTYPE_GOBLIN_CHAOSITEM},
        {narrow(I18N::Game::ItemOptionCombination), narrow(I18N::Game::TouchMixOptionDetail),
         SEASON3A::MIXTYPE_GOBLIN_ADD380},
    };
    SyncField(binder, &Model::choices, "choices", choices);

    const bool goblin = IsChaosGoblinMix(g_MixRecipeMgr.GetMixInventoryType());
    SyncField(binder, &Model::touchMixLabel, "touch_mix_label",
              goblin ? narrow(I18N::Game::TouchMixCombine) : m_RmlView.GetModel().mixTooltip);
    SyncField(binder, &Model::touchMixReady, "touch_mix_ready",
              IsTakingItems() && !m_Filler.IsRunning() && g_MixRecipeMgr.IsReadyToMix() == TRUE);
    SyncField(binder, &Model::touchBack, "touch_back", goblin && !m_ChoosingType);
    SyncField(binder, &Model::touchBackReady, "touch_back_ready",
              GetMixState() != MIX_REQUESTED && !m_Returner.IsRunning() && !m_Filler.IsRunning());
    SyncField(binder, &Model::touchBackLabel, "touch_back_label", narrow(I18N::Game::TouchBack));
    SyncField(binder, &Model::touchNotice, "touch_notice", narrow(NoticeText().c_str()));
    const char* noticeKind = "";
    if (m_Notice.kind == Notice::Kind::Error)
        noticeKind = "error";
    else if (m_Notice.kind == Notice::Kind::Good)
        noticeKind = "good";
    SyncField(binder, &Model::touchNoticeKind, "touch_notice_kind", Rml::String(noticeKind));
    SyncTouchLines(g_MixRecipeMgr.GetMixInventoryType());
}

// The descriptions of the mixes that have one, whole sentences in the lists' column: the PC's are cut into the rows of
// its taller window.
void CMixInventory::SyncTouchLines(int mixType)
{
    std::vector<MixLine> lines;
    const auto add = [&lines](const wchar_t* text, const char* kind)
    { lines.push_back({StringUtils::WideToNarrow(text), kind}); };
    switch (mixType)
    {
    case SEASON3A::MIXTYPE_OSBOURNE:
        add(I18N::Game::TouchMixRefineAbout, "normal");
        add(I18N::Game::TouchMixRefineOnly, "normal");
        add(I18N::Game::TouchMixRefineLoss, "loss");
        break;
    case SEASON3A::MIXTYPE_JERRIDON:
        add(I18N::Game::TouchMixRestoreAbout, "normal");
        break;
    case SEASON3A::MIXTYPE_ELPIS:
        add(I18N::Game::TouchMixGemstoneAbout, "normal");
        break;
    case SEASON3A::MIXTYPE_CASTLE_SENIOR:
        for (const wchar_t* const* line : kCastleSeniorDescription)
            add(*line, "dim");
        break;
    case SEASON3A::MIXTYPE_CHAOS_CARD:
        add(I18N::Game::CombinationsCanBeUsedOnceAtATime, "normal");
        add(I18N::Game::MoreThan2X4SpaceInInventoryIsNeeded, "normal");
        break;
    case SEASON3A::MIXTYPE_CHERRYBLOSSOM:
        add(I18N::Game::_255GoldenCherryBlossomBranches, "normal");
        add(I18N::Game::OnlyTheSameTypeOfCherryBlossomsBranchesCanBeUploaded, "normal");
        add(I18N::Game::MoreThan2X4SpaceInInventoryIsNeeded, "normal");
        break;
    default:
        break;
    }
    SyncField(m_RmlView.Binder(), &MixInventoryRmlModel::touchLines, "touch_lines", lines);
}

bool CMixInventory::RefreshSocketOptions()
{
    const int mixType = g_MixRecipeMgr.GetMixInventoryType();
    const bool shown = mixType == SEASON3A::MIXTYPE_ATTACH_SOCKET || mixType == SEASON3A::MIXTYPE_DETACH_SOCKET;
    const int count = shown ? std::clamp(g_MixRecipeMgr.GetFirstItemSocketCount(), 0, MAX_SOCKETS) : 0;
    std::array<UI::Inventory::SocketListSelection::Option, MAX_SOCKETS> options{};
    for (int i = 0; i < count; ++i)
        options[i] = {g_MixRecipeMgr.GetFirstItemSocketSeedID(i), g_MixRecipeMgr.GetFirstItemSocketShpereLv(i)};
    const bool changed = m_SocketSelection.Update(mixType, {options.data(), static_cast<size_t>(count)});
    m_SocketTextDirty |= changed;
    return changed;
}

void CMixInventory::SelectSocket(int index)
{
    if (!IsVisible() || GetMixState() != MIX_READY)
        return;
    const bool itemsChanged = CheckMixInventory();
    const bool optionsChanged = RefreshSocketOptions();
    if (itemsChanged || optionsChanged)
        return;
    if (m_SocketSelection.Select(index))
        SyncSocketListModel();
}

float CMixInventory::GetLayerDepth()
{
    return 3.4f;
}

CInventoryCtrl* CMixInventory::GetInventoryCtrl() const
{
    return m_pNewInventoryCtrl;
}

void CMixInventory::SyncSocketListModel()
{
    auto& model = m_RmlView.GetModel();
    const int mixType = g_MixRecipeMgr.GetMixInventoryType();
    const bool shown = mixType == SEASON3A::MIXTYPE_ATTACH_SOCKET || mixType == SEASON3A::MIXTYPE_DETACH_SOCKET;
    SyncField(m_RmlView.Binder(), &MixInventoryRmlModel::showSocketList, "show_socket_list", shown);
    if (m_SocketTextDirty)
    {
        model.socketLines.clear();
        const auto options = m_SocketSelection.Options();
        for (size_t i = 0; i < options.size(); ++i)
        {
            wchar_t description[64] = {};
            if (options[i].seed == SOCKET_EMPTY)
                mu_swprintf(description, I18N::Game::NoItemApplication);
            else
                g_SocketItemMgr.CreateSocketOptionText(description, options[i].seed, options[i].sphereLevel);
            wchar_t text[128] = {};
            mu_swprintf(text, L"%d: %ls", static_cast<int>(i) + 1, description);
            model.socketLines.push_back({StringUtils::WideToNarrow(text), static_cast<int>(i), false});
        }
        m_SocketTextDirty = false;
        m_RmlView.MarkDirty("socket_lines");
    }
    for (auto& row : model.socketLines)
    {
        const bool selected = row.index == m_SocketSelection.Selected();
        if (row.selected == selected)
            continue;
        row.selected = selected;
        m_RmlView.MarkDirty("socket_lines");
    }
}

float CMixInventory::DrawnPanelScale()
{
    Rml::Element* panel = m_RmlView.Document() != nullptr ? m_RmlView.Document()->GetElementById("panel") : nullptr;
    return panel != nullptr ? UI::RmlBridge::DrawnScale(*panel) : 1.f;
}

void CMixInventory::SyncMixContentModel()
{
    if (!m_RmlView.Document())
        return;

    // The bold title measures lines in the window's own text font (the theme sizes it 1em). A
    // counter-scaled title (legacy .sharp-text) measures in physical pixels: the panel's drawn
    // scale converts them.
    Rml::Element* fitProbe = m_RmlView.Document()->GetElementById("title");
    float probeUnitsPerLayoutUnit = 1.f;
    if (fitProbe != nullptr && fitProbe->GetComputedValues().has_local_transform())
        probeUnitsPerLayoutUnit = DrawnPanelScale();
    const float minimumFit = UI::Scaling::MinimumTextPixelSize(UI::Scaling::FontRole::Normal) /
                             UI::RmlBridge::NativeTextPx(UI::Scaling::FontRole::Normal);
    auto& model = m_RmlView.GetModel();
    auto syncWide = [&](Rml::String MixInventoryRmlModel::* field, const char* boundName, const wchar_t* text)
    {
        const Rml::String value = StringUtils::WideToNarrow(text);
        if (model.*field != value) { model.*field = value; m_RmlView.MarkDirty(boundName); }
    };
    auto syncBool = [&](bool MixInventoryRmlModel::* field, const char* boundName, bool value)
    {
        if (model.*field != value) { model.*field = value; m_RmlView.MarkDirty(boundName); }
    };
    auto makeColor = [](int r, int g, int b, int a) -> Rml::String
    {
        wchar_t buf[32];
        mu_swprintf(buf, L"rgba(%d,%d,%d,%d)", r, g, b, a);
        return StringUtils::WideToNarrow(buf);
    };
    auto syncColor = [&](Rml::String MixInventoryRmlModel::* field, const char* boundName, int r, int g, int b, int a)
    {
        const Rml::String value = makeColor(r, g, b, a);
        if (model.*field != value) { model.*field = value; m_RmlView.MarkDirty(boundName); }
    };
    auto syncLines = [&](std::vector<MixLine> MixInventoryRmlModel::* field, const char* boundName,
        std::vector<MixLine> newLines)
    {
        if (model.*field != newLines) { model.*field = std::move(newLines); m_RmlView.MarkDirty(boundName); }
    };

    wchar_t szText[256] = {};
    const int mixType = g_MixRecipeMgr.GetMixInventoryType();

    // Tax rate -- former RenderFrame() first switch's TaxRateDChangedInRealTime line. NOT gated by
    // MIX_FINISHED below (this rendered before RenderFrame()'s own early-return check).
    bool showTax = false;
    switch (mixType)
    {
    case SEASON3A::MIXTYPE_GOBLIN_NORMAL:
    case SEASON3A::MIXTYPE_GOBLIN_CHAOSITEM:
    case SEASON3A::MIXTYPE_GOBLIN_ADD380:
    case SEASON3A::MIXTYPE_TRAINER:
        // On a phone the line goes for a player who pays no tax.
        showTax = !Core::Input::Touch::IsEnabled() || ShownTaxRate(mixType) > 0;
        mu_swprintf(szText, I18N::Game::TaxRateDChangedInRealTime, g_nChaosTaxRate);
        break;
    default:
        break;
    }
    syncBool(&MixInventoryRmlModel::showTaxRate, "show_tax_rate", showTax);
    if (showTax)
    {
        constexpr float kTaxRateBoxWidth = 160.f; // native RenderText(..., 160.0f, ...)
        syncWide(&MixInventoryRmlModel::taxRateText, "tax_rate_text", szText);
        const float fit = TextFitScale(fitProbe, szText, kTaxRateBoxWidth, probeUnitsPerLayoutUnit, minimumFit);
        if (model.taxRateFit != fit)
        {
            model.taxRateFit = fit;
            m_RmlView.MarkDirty("tax_rate_fit");
        }
    }

    // Recipe result name onward -- hidden entirely once MIX_FINISHED, mirroring RenderFrame()'s own
    // early return (nothing past that point ever rendered either).
    const bool showRecipe = (GetMixState() != MIX_FINISHED) && !m_ChoosingType;
    syncBool(&MixInventoryRmlModel::showRecipe, "show_recipe", showRecipe);
    if (!showRecipe)
        return;

    syncBool(&MixInventoryRmlModel::recipeReady, "recipe_ready", g_MixRecipeMgr.IsReadyToMix() == TRUE);

    // On a phone an empty machine shows only the line which asks for the items: no recipe, chance, bonus or zen. A
    // recipe still missing items has no wrong ones either, and the red stays for errors.
    const bool touch = Core::Input::Touch::IsEnabled();
    const bool emptyOnTouch = touch && g_MixRecipeMgr.IsMixInit();
    const bool incompleteOnTouch =
        touch && !g_MixRecipeMgr.IsReadyToMix() && g_MixRecipeMgr.GetMostSimilarRecipe() != nullptr;
    if (emptyOnTouch || incompleteOnTouch)
        szText[0] = L'\0';
    else
        g_MixRecipeMgr.GetCurRecipeName(szText, 1);
    syncWide(&MixInventoryRmlModel::recipeLine1, "recipe_line1", szText);
    szText[0] = L'\0';
    const bool showRecipeLine2 = (g_MixRecipeMgr.GetCurRecipeName(szText, 2) == TRUE);
    syncBool(&MixInventoryRmlModel::showRecipeLine2, "show_recipe_line2", showRecipeLine2);
    if (showRecipeLine2)
        syncWide(&MixInventoryRmlModel::recipeLine2, "recipe_line2", szText);

    // Success rate -- type-gated exactly like RenderFrame()'s own second switch -- and the server's crafting bonus
    // after it.
    const SuccessRateLine successRate = emptyOnTouch ? SuccessRateLine{} : DescribeSuccessRate(mixType);
    syncBool(&MixInventoryRmlModel::showSuccessRate, "show_success_rate", successRate.show);
    std::vector<MixLine> bonusParts;
    if (successRate.show)
    {
        syncWide(&MixInventoryRmlModel::successRateText, "success_rate_text", successRate.text.c_str());
        syncBool(&MixInventoryRmlModel::successBoosted, "success_boosted", successRate.boosted);
        // The server's crafting bonus (GameLogic/Items/CraftingBonus.h). A phone leaves out one that changes nothing,
        // as that of a mix which can't fail.
        const GameLogic::Crafting::CraftingBonus& bonus = GameLogic::Crafting::CurrentCraftingBonus();
        const bool changesRate =
            GameLogic::Crafting::ApplyCraftingBonus(successRate.rate, bonus.total) != successRate.rate;
        const auto parts = touch && !changesRate
                               ? std::vector<GameLogic::Crafting::CraftingBonusPart>{}
                               : GameLogic::Crafting::DescribeCraftingBonus(
                                     successRate.rate, bonus, I18N::Game::MixBonusCastle, I18N::Game::MixBonusCrywolf);
        for (const auto& part : parts)
            bonusParts.push_back({StringUtils::WideToNarrow(part.text.c_str()), BonusPartKind(part.kind)});
    }
    syncLines(&MixInventoryRmlModel::bonusParts, "bonus_parts", std::move(bonusParts));

    // Required zen -- type-gated exactly like RenderFrame()'s own third switch. Always rendered in
    // the same (210,230,255) tone natively by the time this ran (every branch above it resets to
    // that color before falling through), so no separate color field is needed.
    bool showZen = false;
    switch (mixType)
    {
    case SEASON3A::MIXTYPE_GOBLIN_NORMAL:
    case SEASON3A::MIXTYPE_GOBLIN_CHAOSITEM:
    case SEASON3A::MIXTYPE_GOBLIN_ADD380:
    case SEASON3A::MIXTYPE_CASTLE_SENIOR:
    case SEASON3A::MIXTYPE_TRAINER:
    case SEASON3A::MIXTYPE_JERRIDON:
    case SEASON3A::MIXTYPE_EXTRACT_SEED:
    case SEASON3A::MIXTYPE_SEED_SPHERE:
    case SEASON3A::MIXTYPE_ATTACH_SOCKET:
    case SEASON3A::MIXTYPE_DETACH_SOCKET:
    {
        showZen = true;
        wchar_t szGoldText[32];
        wchar_t szGoldText2[32];
        ConvertGold(g_MixRecipeMgr.GetReqiredZen(), szGoldText);
        ConvertChaosTaxGold(g_MixRecipeMgr.GetReqiredZen(), szGoldText2);
        if (touch)
        {
            const int taxRate = ShownTaxRate(mixType);
            ConvertGold(Rtn_MixRequireZen(static_cast<int>(g_MixRecipeMgr.GetReqiredZen()), taxRate), szGoldText2);
            if (taxRate > 0)
                mu_swprintf(szText, I18N::Game::TouchMixZenTaxed, szGoldText2, taxRate);
            else
                mu_swprintf(szText, I18N::Game::TouchMixZen, szGoldText2);
        }
        else if (g_MixRecipeMgr.IsReadyToMix() && g_MixRecipeMgr.GetCurRecipe()->m_bRequiredZenType == 'C')
            mu_swprintf(szText, I18N::Game::RequiredZenForPotionSS, szGoldText2, szGoldText);
        else
            mu_swprintf(szText, I18N::Game::RequiredZenSS, szGoldText2, szGoldText);
        break;
    }
    default:
        break;
    }
    showZen = showZen && !emptyOnTouch;
    syncBool(&MixInventoryRmlModel::showRequiredZen, "show_required_zen", showZen);
    if (showZen)
        syncWide(&MixInventoryRmlModel::requiredZenText, "required_zen_text", szText);

    // Prediction / source checklist / status message -- former fLine_y=203 block. Long strings are
    // bound whole, for RmlUi's own text layout to wrap (mix_inventory.rcss), rather than
    // pre-splitting them with the native CutStr()/pixel-width measurement RenderFrame() used to --
    // that measurement is native-GDI-calibrated, a different system than RmlUi's own font
    // rendering (see NPCDialogue.cpp's own comment on this same class of problem).
    std::vector<MixLine> sourceLines;
    std::vector<MixLine> statusLines;
    bool showPrediction = false;
    wchar_t predictionText[256] = {};

    if (g_MixRecipeMgr.GetMostSimilarRecipe() != NULL)
    {
        wchar_t szName[100] = {};
        if (!g_MixRecipeMgr.IsReadyToMix() && g_MixRecipeMgr.GetMostSimilarRecipeName(szName, 1) == TRUE)
        {
            showPrediction = true;
            mu_swprintf(predictionText, I18N::Game::AssemblyPredictionS, szName);
        }

        for (int iLine = 0; iLine < 8; ++iLine)
        {
            const int iResult = g_MixRecipeMgr.GetSourceName(iLine, szText);
            if (iResult == SEASON3A::MIX_SOURCE_ERROR) break;

            Rml::String kind;
            if (iResult == SEASON3A::MIX_SOURCE_NO)
                kind = touch ? "dim" : "missing";
            else if (iResult == SEASON3A::MIX_SOURCE_PARTIALLY) kind = "partial";
            else if (iResult == SEASON3A::MIX_SOURCE_YES) kind = "ready";

            sourceLines.push_back({ StringUtils::WideToNarrow(szText), kind });
        }
    }
    else if (g_MixRecipeMgr.IsMixInit())
    {
        statusLines.push_back(
            {StringUtils::WideToNarrow(I18N::Game::PleaseUploadTheAssemblyItems), touch ? "normal" : "missing"});
    }
    else
    {
        mu_swprintf(szText, I18N::Game::AssemblyPredictionS, L" ");
        statusLines.push_back({ StringUtils::WideToNarrow(szText), "missing" });
        statusLines.push_back({ StringUtils::WideToNarrow(I18N::Game::ImproperItemsForCombination), "missing" });
    }

    syncBool(&MixInventoryRmlModel::showPrediction, "show_prediction", showPrediction);
    if (showPrediction)
        syncWide(&MixInventoryRmlModel::predictionText, "prediction_text", predictionText);
    syncLines(&MixInventoryRmlModel::sourceLines, "source_lines", sourceLines);
    syncLines(&MixInventoryRmlModel::statusLines, "status_lines", statusLines);

    // Recipe description (ready to mix) or advice for the closest match (not ready) -- former
    // trailing block, always rendered in the same reddish tone natively.
    std::vector<MixLine> adviceLines;
    const Rml::String adviceColor = touch ? "dim" : "missing";
    // The Osbourne's only advice, that a failure destroys the item, is one of the touch layout's own lines.
    const bool showAdvice = !touch || mixType != SEASON3A::MIXTYPE_OSBOURNE;
    if (showAdvice && g_MixRecipeMgr.IsReadyToMix())
    {
        if (g_MixRecipeMgr.GetCurRecipeDesc(szText, 1) == TRUE) adviceLines.push_back({ StringUtils::WideToNarrow(szText), adviceColor });
        if (g_MixRecipeMgr.GetCurRecipeDesc(szText, 2) == TRUE) adviceLines.push_back({ StringUtils::WideToNarrow(szText), adviceColor });
        if (g_MixRecipeMgr.GetCurRecipeDesc(szText, 3) == TRUE) adviceLines.push_back({ StringUtils::WideToNarrow(szText), adviceColor });
    }
    else if (showAdvice && g_MixRecipeMgr.GetMostSimilarRecipe() != NULL)
    {
        if (g_MixRecipeMgr.GetRecipeAdvice(szText, 1) == TRUE) adviceLines.push_back({ StringUtils::WideToNarrow(szText), adviceColor });
        if (g_MixRecipeMgr.GetRecipeAdvice(szText, 2) == TRUE) adviceLines.push_back({ StringUtils::WideToNarrow(szText), adviceColor });
        if (g_MixRecipeMgr.GetRecipeAdvice(szText, 3) == TRUE) adviceLines.push_back({ StringUtils::WideToNarrow(szText), adviceColor });
    }
    syncLines(&MixInventoryRmlModel::adviceLines, "advice_lines", adviceLines);

    // Former RenderMixDescriptions() -- static per-mix-type instructional text, with the native
    // position of every line (a theme may place them there or simply flow them).
    std::vector<MixLine> descriptionLines;
    bool showSocketPrompt = false;
    wchar_t socketPromptText[128] = {};
    const Rml::String white = "normal";
    const Rml::String warning = "warning";
    // Native boxes: 160 centred at x+15, or 200 left-aligned from x+5 -- which runs 15 past the
    // 190-wide window; the left box is kept inside it (180) so no line overflows the frame.
    constexpr float kCentredDescriptionWidth = 160.f;
    constexpr float kLeftDescriptionWidth = 180.f;
    // RenderMixDescriptions() walked its own block in 13-unit rows, skipping some; the row it
    // chose is what travels, and the theme turns it into a top.
    bool descriptionsLowered = false;
    auto describeAt = [&](bool lowered, const wchar_t* text, const Rml::String& kind, int row, bool alignLeft)
    {
        descriptionsLowered = lowered;
        const float fit = TextFitScale(fitProbe, text, alignLeft ? kLeftDescriptionWidth : kCentredDescriptionWidth,
                                       probeUnitsPerLayoutUnit, minimumFit);
        descriptionLines.push_back({StringUtils::WideToNarrow(text), kind, row, alignLeft, fit});
    };
    auto describe = [&](const wchar_t* text, const Rml::String& kind, int row, bool alignLeft = false)
    { describeAt(false, text, kind, row, alignLeft); };
    switch (mixType)
    {
    case SEASON3A::MIXTYPE_CASTLE_SENIOR:
        for (int i = 0; i < kCastleSeniorDescriptionRows; ++i)
            describeAt(true, *kCastleSeniorDescription[i], "dim", i, false);
        break;
    case SEASON3A::MIXTYPE_OSBOURNE:
        describe(I18N::Game::RefineTheItemToCreate, white, 0);
        describe(I18N::Game::TheRefiningStone, white, 1);
        mu_swprintf(szText, I18N::Game::SForOnlyS, I18N::Game::OperationRefining, I18N::Game::WeaponsOrShields);
        describe(szText, white, 2);
        describe(I18N::Game::Allowed, white, 3);
        describe(I18N::Game::ItemWillDisappearWhenFailed, "loss", 4);
        break;
    case SEASON3A::MIXTYPE_JERRIDON:
        describe(I18N::Game::RestorationIsDeletingThe, white, 0);
        describe(I18N::Game::ReinforcementOption, white, 1);
        describe(I18N::Game::OfTheWeapons, white, 2);
        describe(I18N::Game::ForRestoringReinforcedItem, white, 3);
        describe(I18N::Game::ReinforcementOptionHasToBe, white, 4);
        describe(I18N::Game::DeletedThroughRestoration, white, 5);
        break;
    case SEASON3A::MIXTYPE_ELPIS:
        describe(I18N::Game::GettingThroughRefiningProcess, white, 0);
        describe(I18N::Game::OfJewelOfHarmonyOrignal, white, 1);
        describe(I18N::Game::GemstoneWillGiveMorePower, white, 2);
        break;
    case SEASON3A::MIXTYPE_CHAOS_CARD:
        describe(I18N::Game::Warning2223, warning, 4);
        describe(I18N::Game::CombinationsCanBeUsedOnceAtATime, white, 6, true);
        describe(I18N::Game::MoreThan2X4SpaceInInventoryIsNeeded, white, 7, true);
        describe(I18N::Game::YouCanAchieveSpecialItemsWithCombinations, white, 8, true);
        break;
    case SEASON3A::MIXTYPE_CHERRYBLOSSOM:
        describe(I18N::Game::Warning2223, warning, 0);
        describe(I18N::Game::_255GoldenCherryBlossomBranches, white, 2, true);
        describe(I18N::Game::OnlyTheSameTypeOfCherryBlossomsBranchesCanBeUploaded, white, 3, true);
        describe(I18N::Game::MoreThan2X4SpaceInInventoryIsNeeded, white, 4, true);
        break;
    case SEASON3A::MIXTYPE_ATTACH_SOCKET:
        showSocketPrompt = true;
        mu_swprintf(socketPromptText, L"%ls", I18N::Game::SelectApplicableSocket);
        break;
    case SEASON3A::MIXTYPE_DETACH_SOCKET:
        showSocketPrompt = true;
        mu_swprintf(socketPromptText, L"%ls", I18N::Game::SelectDestructibleSocket);
        break;
    default:
        break;
    }
    // The touch layout has them in its own words (SyncTouchLines).
    if (touch)
        descriptionLines.clear();
    syncLines(&MixInventoryRmlModel::descriptionLines, "description_lines", descriptionLines);
    syncBool(&MixInventoryRmlModel::descriptionsLowered, "descriptions_lowered", descriptionsLowered);
    syncBool(&MixInventoryRmlModel::showSocketPrompt, "show_socket_prompt", showSocketPrompt);
    if (showSocketPrompt)
        syncWide(&MixInventoryRmlModel::socketPromptText, "socket_prompt_text", socketPromptText);
}

// _nTax: the tax in percent.
int CMixInventory::Rtn_MixRequireZen(int _nMixZen, int _nTax)
{
    _nMixZen += static_cast<int>((static_cast<LONGLONG>(_nMixZen) * _nTax) / 100);
    return _nMixZen;
}

bool CMixInventory::PrepareSocketMix()
{
    if (g_MixRecipeMgr.GetMixInventoryType() == SEASON3A::MIXTYPE_ATTACH_SOCKET)
    {
        const int iSelectedLine = m_SocketSelection.Selected();

        for (int i = 0; i < g_MixRecipeMgr.GetFirstItemSocketCount(); ++i)
        {
            BYTE bySocketSeedID = g_MixRecipeMgr.GetFirstItemSocketSeedID(i);
            if (bySocketSeedID != SOCKET_EMPTY)
            {
                BYTE bySeedSphereID = g_MixRecipeMgr.GetSeedSphereID(0);
                if (bySocketSeedID == bySeedSphereID)
                {
                    Report(I18N::Game::YouCannotApplyTheSameTypeOfSphere);
                    return false;
                }
            }
        }

        if (iSelectedLine < 0)
        {
            Report(I18N::Game::YouMustSelectTheSocket);
            return false;
        }
        else if (iSelectedLine >= g_MixRecipeMgr.GetFirstItemSocketCount()
            || g_MixRecipeMgr.GetFirstItemSocketSeedID(iSelectedLine) != SOCKET_EMPTY)
        {
            Report(I18N::Game::ItSAlreadyAppliedOnTheCharacter);
            return false;
        }

        g_MixRecipeMgr.SetMixSubType(iSelectedLine);
    }
    else if (g_MixRecipeMgr.GetMixInventoryType() == SEASON3A::MIXTYPE_DETACH_SOCKET)
    {
        const int iSelectedLine = m_SocketSelection.Selected();
        if (iSelectedLine < 0)
        {
            Report(I18N::Game::YouMustSelectTheDestructibleSocket);
            return false;
        }
        else if (iSelectedLine >= g_MixRecipeMgr.GetFirstItemSocketCount()
            || g_MixRecipeMgr.GetFirstItemSocketSeedID(iSelectedLine) == SOCKET_EMPTY)
        {
            Report(I18N::Game::ThereAreNoDestructibleSeedSpheres);
            return false;
        }
        g_MixRecipeMgr.SetMixSubType(iSelectedLine);
    }

    return true;
}

void CMixInventory::ConfirmMix(int mixType, int mixId, int socketIndex, const std::vector<DWORD>& itemKeys)
{
    if (!IsVisible() || !IsTakingItems())
        return;
    CheckMixInventory();
    RefreshSocketOptions();
    if (g_MixRecipeMgr.GetMixInventoryType() != mixType || g_MixRecipeMgr.GetCurMixID() != mixId)
        return;
    if (mixType == SEASON3A::MIXTYPE_ATTACH_SOCKET || mixType == SEASON3A::MIXTYPE_DETACH_SOCKET)
    {
        if (itemKeys != m_SocketItemKeys || socketIndex != m_SocketSelection.Selected() || !PrepareSocketMix())
            return;
    }
    ClearNotice();
    m_RefinedGemstones = CountItemsOfType(*m_pNewInventoryCtrl, ITEM_GEMSTONE);
    SetMixState(MIX_REQUESTED);
    SocketClient->ToGameServer()->SendChaosMachineMixRequest(
        static_cast<ChaosMachineMixType>(mixId), g_MixRecipeMgr.GetMixSubType());
}

std::vector<std::wstring> CMixInventory::ConfirmationLines() const
{
    if (Core::Input::Touch::IsEnabled())
    {
        switch (g_MixRecipeMgr.GetMixInventoryType())
        {
        case SEASON3A::MIXTYPE_OSBOURNE:
            return {I18N::Game::TouchMixConfirmRefine, I18N::Game::TouchMixRefineLoss};
        case SEASON3A::MIXTYPE_JERRIDON:
            return {I18N::Game::TouchMixConfirmRestore, I18N::Game::TouchMixConfirmRestoreLoss};
        case SEASON3A::MIXTYPE_ELPIS:
            return {I18N::Game::TouchMixConfirmGemstone, I18N::Game::TouchMixConfirmGemstoneLoss};
        default:
            break;
        }
        wchar_t name[256] = {};
        g_MixRecipeMgr.GetCurRecipeName(name, 1);
        return {name, I18N::Game::DoYouWantToCombineYourItems};
    }

    std::wstring name;
    for (const int textId : g_MixRecipeMgr.GetCurRecipe()->m_iMixName)
    {
        if (textId == 0)
            break;
        if (!name.empty())
            name += L' ';
        name += SEASON3A::GetMixRecipeText(textId);
    }
    return {name, I18N::Game::DoYouWantToCombineYourItems};
}

bool CMixInventory::Mix()
{
    CheckMixInventory();
    RefreshSocketOptions();

    PlayBuffer(SOUND_CLICK01);
    ClearNotice();

    DWORD dwGold = CharacterMachine->Gold;
    int	  nMixZen = g_MixRecipeMgr.GetReqiredZen();

    nMixZen = Rtn_MixRequireZen(nMixZen, ShownTaxRate(g_MixRecipeMgr.GetMixInventoryType()));

    if (nMixZen > (int)dwGold)
    {
        Report(I18N::Game::NotEnoughZenToCombineItems);
        return false;
    }

    if (!g_MixRecipeMgr.IsReadyToMix())
    {
        wchar_t szText[100];
        mu_swprintf(szText, I18N::Game::YouAreLackOfSItems, I18N::Game::Combining);
        Report(szText);
        return false;
    }

    int iLevel = CharacterAttribute->Level;
    if (iLevel < g_MixRecipeMgr.GetCurRecipe()->m_iRequiredLevel)
    {
        wchar_t szText[100];
        wchar_t szText2[100];
        g_MixRecipeMgr.GetCurRecipeName(szText2, 1);
        mu_swprintf(szText, I18N::Game::FromAboveTheLevelDSEnabledAndOn, g_MixRecipeMgr.GetCurRecipe()->m_iRequiredLevel, szText2);
        Report(szText);
        return false;
    }

    if (g_MixRecipeMgr.GetCurRecipe()->m_iWidth != -1 &&
        g_pMyInventory->FindEmptySlot(g_MixRecipeMgr.GetCurRecipe()->m_iWidth, g_MixRecipeMgr.GetCurRecipe()->m_iHeight) == -1)
    {
        wchar_t needed[128] = {};
        mu_swprintf(needed, I18N::Game::TouchMixNeedsRoom, g_MixRecipeMgr.GetCurRecipe()->m_iWidth,
                    g_MixRecipeMgr.GetCurRecipe()->m_iHeight);
        Report(Core::Input::Touch::IsEnabled() ? needed : I18N::Game::CombineItemsAfterOrganizingYourInventory);
        return false;
    }

    if (!PrepareSocketMix())
        return false;

#ifdef LJH_MOD_CANNOT_USE_CHARMITEM_AND_CHAOSCHARMITEM_SIMULTANEOUSLY
    if (g_MixRecipeMgr.GetTotalChaosCharmCount() > 0 && g_MixRecipeMgr.GetTotalCharmCount() > 0)
    {
        Report(I18N::Game::YouCannotUseTheTalismanOf);
        return FALSE;
    }
#endif //LJH_MOD_CANNOT_USE_CHARMITEM_AND_CHAOSCHARMITEM_SIMULTANEOUSLY

    if (CInventoryCtrl::GetPickedItem() == NULL)
    {
        mu::ui::window::GenericDialogConfig cfg;
        cfg.showCancel = true;
        const std::vector<std::wstring> lines = ConfirmationLines();
        cfg.lines = {{lines[0], true}, {lines[1], false}};
        cfg.onPrimary = [mixType = g_MixRecipeMgr.GetMixInventoryType(), mixId = g_MixRecipeMgr.GetCurMixID(),
                         socketIndex = m_SocketSelection.Selected(), itemKeys = m_SocketItemKeys]
        {
            g_pMixInventory->ConfirmMix(mixType, mixId, socketIndex, itemKeys);
        };
        mu::ui::window::g_pGenericConfirmDialog->Show(std::move(cfg));
        return true;
    }

    return false;
}

bool CMixInventory::InventoryProcess()
{
    CPickedItem* pPickedItem = CInventoryCtrl::GetPickedItem();
    if (m_pNewInventoryCtrl == nullptr || pPickedItem == nullptr)
        return false;

    if (!AcceptsHeldItem(pPickedItem))
    {
        m_pNewInventoryCtrl->SetSquareColorNormal(m_fInventoryWarningColor[0], m_fInventoryWarningColor[1],
                                                  m_fInventoryWarningColor[2]);
        return false;
    }

    m_pNewInventoryCtrl->SetSquareColorNormal(m_fInventoryColor[0], m_fInventoryColor[1], m_fInventoryColor[2]);
    if (!mu::ui::window::IsRelease(VK_LBUTTON))
        return false;

    const auto move =
        UI::Items::Placement::FindHeldItemMove(m_pNewInventoryCtrl, g_MixRecipeMgr.GetMixInventoryEquipmentIndex());
    return move && UI::Items::Placement::SendHeldItemMove(*move);
}

bool CMixInventory::AcceptsHeldItem(CPickedItem* pPickedItem)
{
    if (pPickedItem->GetOwnerInventory() == m_pNewInventoryCtrl)
        return true;
    return TakesItem(pPickedItem->GetItem());
}

bool CMixInventory::TakesItem(ITEM* item)
{
    return IsTakingItems() && g_MixRecipeMgr.IsMixSource(item);
}

// Shared core for right-click moves: the item under the cursor in srcCtrl goes to an empty slot in dstCtrl.
bool CMixInventory::AutoMoveItem(CInventoryCtrl* srcCtrl, STORAGE_TYPE srcType,
    CInventoryCtrl* dstCtrl, STORAGE_TYPE dstType, bool requireMixSource)
{
    // Items go into the craft box only while it's ready for a mix; they come out of it after a mix, too
    // (the results), as dragging them out does. Nothing moves while a mix is requested.
    const int mixState = GetMixState();
    if (mixState == MIX_REQUESTED || (requireMixSource && !IsTakingItems()))
        return false;

    return UI::Items::Placement::AutoMoveItemAtCursor(
        srcCtrl, srcType, dstCtrl, dstType,
        [requireMixSource](ITEM* item) { return !requireMixSource || g_MixRecipeMgr.IsMixSource(item); });
}

bool CMixInventory::ProcessMyInvenItemAutoMove(CInventoryCtrl* sourceCtrl)
{
    if (sourceCtrl == nullptr)
        sourceCtrl = g_pMyInventory ? g_pMyInventory->GetInventoryCtrl() : nullptr;

    if (sourceCtrl == nullptr || sourceCtrl->GetStorageType() != STORAGE_TYPE::INVENTORY)
        return false;

    return AutoMoveItem(sourceCtrl, STORAGE_TYPE::INVENTORY,
        m_pNewInventoryCtrl, g_MixRecipeMgr.GetMixInventoryEquipmentIndex(),
        /*requireMixSource*/ true);
}

bool CMixInventory::ProcessMixItemAutoMoveToInventory()
{
    CInventoryCtrl* dstCtrl = g_pMyInventory ? g_pMyInventory->GetInventoryCtrl() : nullptr;
    return AutoMoveItem(m_pNewInventoryCtrl, g_MixRecipeMgr.GetMixInventoryEquipmentIndex(),
        dstCtrl, STORAGE_TYPE::INVENTORY,
        /*requireMixSource*/ false);
}

bool CMixInventory::CheckMixInventory()
{
    g_MixRecipeMgr.ResetMixItemInventory();
    const size_t count = m_pNewInventoryCtrl->GetNumberOfItems();
    bool changed = count != m_SocketItemKeys.size();
    m_SocketItemKeys.resize(count);
    for (size_t i = 0; i < count; ++i)
    {
        ITEM* item = m_pNewInventoryCtrl->GetItem(static_cast<int>(i));
        changed |= m_SocketItemKeys[i] != item->Key;
        m_SocketItemKeys[i] = item->Key;
        g_MixRecipeMgr.AddItemToMixItemInventory(item);
    }
    if (changed)
        m_SocketSelection.ClearSelection();
    g_MixRecipeMgr.CheckMixInventory();
    return changed;
}

void CMixInventory::RenderMixEffect()
{
    if (m_iMixEffectTimer <= 0)
        return;
    EnableAlphaBlend();

    for (int i = 0; i < (int)m_pNewInventoryCtrl->GetNumberOfItems(); ++i)
    {
        int iWidth = ItemAttribute[m_pNewInventoryCtrl->GetItem(i)->Type].Width;
        int iHeight = ItemAttribute[m_pNewInventoryCtrl->GetItem(i)->Type].Height;

        for (int h = 0; h < iHeight; ++h)
        {
            for (int w = 0; w < iWidth; ++w)
            {
                // Every pass of the frame draws the cell's sparkle alike.
                const void* item = m_pNewInventoryCtrl->GetItem(i);
                const auto salt = static_cast<std::uint32_t>((h * 16 + w) * 8);
                const BYTE red = static_cast<BYTE>((Random::DrawRand(item, salt) % 6 + 6) * 0.1f * 255.f);
                const BYTE green = static_cast<BYTE>((Random::DrawRand(item, salt + 1) % 4 + 4) * 0.1f * 255.f);
                const DWORD sparkleColor = RGBA(red, green, 51, 255);
                float Rotate = (float)((int)(WorldTime) % 100) * 20.f;
                const UI::Items::GridRect cell = m_pNewInventoryCtrl->Geometry().CellsRect(
                    m_pNewInventoryCtrl->GetItem(i)->x + w, m_pNewInventoryCtrl->GetItem(i)->y + h, 1, 1);
                // The original's sizes, for its 20-unit cell, at the cell's drawn size.
                float Scale = (5.f + (Random::DrawRand(item, salt + 2) % 10)) * cell.width / 20.f;
                float x = cell.x + (Random::DrawRand(item, salt + 3) % (std::max)(1, static_cast<int>(cell.width)));
                float y = cell.y + (Random::DrawRand(item, salt + 4) % (std::max)(1, static_cast<int>(cell.height)));
                RenderBitmapRotate(BITMAP_SHINY, x, y, Scale, Scale, 0, 0.f, 0.f, 1.f, 1.f, sparkleColor);
                RenderBitmapRotate(BITMAP_SHINY, x, y, Scale, Scale, Rotate, 0.f, 0.f, 1.f, 1.f, sparkleColor);
                RenderBitmapRotate(BITMAP_SHINY + 1, x, y, Scale * 3.f, Scale * 3.f, Rotate,
                    0.f, 0.f, 1.f, 1.f, sparkleColor);
                RenderBitmapRotate(BITMAP_LIGHT, x, y, Scale * 6.f, Scale * 6.f, 0,
                    0.f, 0.f, 1.f, 1.f, sparkleColor);
            }
        }
    }
    DisableAlphaBlend();
}

int mu::ui::window::CMixInventory::GetPointedItemIndex()
{
    return m_pNewInventoryCtrl->GetPointedSquareIndex();
}

// Into #item_view (m_ItemTarget), in window pixels (the grids' FollowGridPx()).
void CMixInventory::RenderItems()
{
    if (m_pNewInventoryCtrl && m_pNewInventoryCtrl->IsVisible())
        m_pNewInventoryCtrl->Render3D();
    // The sparkle over the items while the mix runs.
    if (GetMixState() >= MIX_REQUESTED)
    {
        DisableDepthTest();
        EnableAlphaTest();
        RenderMixEffect();
        DisableAlphaBlend();
    }
}
