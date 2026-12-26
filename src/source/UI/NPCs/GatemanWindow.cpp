
#include "stdafx.h"
#include "UI/NPCs/GatemanWindow.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Core/WindowGeometry.h"
#include "UI/Dialogs/CustomMessageBox.h"
#include "UI/Dialogs/GenericConfirmDialog.h"
#include "Render/Models/ZzzBMD.h"
#include "Render/Effects/ZzzEffect.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzInventory.h"
#include "Engine/Object/ZzzInterface.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ZzzCharacter.h"
#include "I18N/All.h"

#include "Audio/DSPlaySound.h"
#include "UI/NPCs/UIGateKeeper.h"
#include "UI/NPCs/CastleHuntFeeClient.h"

#include "Core/Utilities/StringUtils.h"
#include "Render/RmlUi/RmlUiRuntime.h"
#include "Render/Text/CUIRenderTextSDLTtf.h"
#include "UI/RmlBridge/RmlSyncField.h"
#include "UI/RmlBridge/RmlPanelGeometry.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/RmlBridge/RmlColor.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlNativeTextSize.h"
#include "UI/RmlBridge/RmlTheme.h"
#include "Render/Text/CUIRenderText.h"

#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <array>
#include <string>

extern CUIGateKeeper* g_pUIGateKeeper;

using namespace SEASON3B;
using namespace mu::ui::window;
using GameLogic::Castle::FeeCoin;
using GameLogic::Castle::HuntFeeInfo;

namespace
{
// The boxes the native renderer shrank a line's font to fit: the title, a page's centred lines, the public
// checkbox's label (from its left edge to the frame) and the fee being set.
constexpr float TitleBoxWidth = 160.f;
constexpr float PageBoxWidth = 190.f;
constexpr float ToggleLabelBoxWidth = 125.f;
constexpr float ViewFeeBoxWidth = 200.f;

// One of the window's own lines: the document places it, so only what it says and the size the native renderer
// would have shrunk it to for its box (none: 0) travel through the model.
GatemanLine MakeLine(const wchar_t* text, bool boldFont, float boxWidth)
{
    if (text == nullptr || text[0] == L'\0')
        return {};
    g_pRenderText->SetFont(boldFont ? g_hFontBold : g_hFont);
    const int measured = g_pRenderText->MeasureText(text, static_cast<int>(wcslen(text))).cx;
    const auto role = boldFont ? UI::Scaling::FontRole::Bold : UI::Scaling::FontRole::Normal;
    const float px = boxWidth > 0.f ? UI::RmlBridge::NativeTextPxInBox(role, static_cast<float>(measured), boxWidth)
                                    : UI::RmlBridge::NativeTextPx(role);
    return {StringUtils::WideToNarrow(text), px};
}

// A page's line: the original's 190-unit centring box.
GatemanLine MakePageLine(const wchar_t* text, bool boldFont)
{
    return MakeLine(text, boldFont, PageBoxWidth);
}

// A line that wraps in its box: it keeps the native size.
GatemanLine MakeFlowLine(const wchar_t* text)
{
    return {StringUtils::WideToNarrow(text), UI::RmlBridge::NativeTextPx(UI::Scaling::FontRole::Normal)};
}

Rml::String Narrow(const wchar_t* text)
{
    return StringUtils::WideToNarrow(text);
}

std::wstring Amount(std::uint32_t amount)
{
    wchar_t text[64]{};
    ConvertGold(static_cast<double>(amount), text);
    return text;
}

// What a coin's field holds as an amount: its digits (a typed group separator is skipped), at most UINT32_MAX.
std::uint32_t ParseAmount(const Rml::String& text)
{
    std::uint64_t amount = 0;
    for (const char digit : text)
    {
        if (digit >= '0' && digit <= '9')
            amount = std::min<std::uint64_t>(amount * 10 + static_cast<std::uint64_t>(digit - '0'), UINT32_MAX);
    }
    return static_cast<std::uint32_t>(amount);
}

// The custom fee page's coin fields, in the order they show.
struct CoinFieldBinding
{
    FeeCoin coin;
    GatemanCoinField GatemanRmlModel::*field;
    const char* fieldName;
    Rml::String GatemanRmlModel::*value;
    const char* valueName;
};

constexpr std::array<CoinFieldBinding, GameLogic::Castle::FeeCoinCount> CoinFields{{
    {FeeCoin::Zen, &GatemanRmlModel::zenField, "zen_field", &GatemanRmlModel::zenValue, "zen_value"},
    {FeeCoin::WCoinC, &GatemanRmlModel::wcoinCField, "wcoinc_field", &GatemanRmlModel::wcoinCValue, "wcoinc_value"},
    {FeeCoin::WCoinP, &GatemanRmlModel::wcoinPField, "wcoinp_field", &GatemanRmlModel::wcoinPValue, "wcoinp_value"},
    {FeeCoin::GoblinPoints, &GatemanRmlModel::goblinField, "goblin_field", &GatemanRmlModel::goblinValue,
     "goblin_value"},
}};
} // namespace

CGatemanWindow::CGatemanWindow()
{
    m_pNewUIMng = NULL;
}

CGatemanWindow::~CGatemanWindow()
{
    Release();
}

bool CGatemanWindow::Create(CManager* pNewUIMng)
{
    if (NULL == pNewUIMng)
        return false;

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(mu::ui::window::INTERFACE_GATEKEEPER, this);

    BuildRmlUi();

    Show(false);

    return true;
}

void CGatemanWindow::Release()
{

    if (m_pNewUIMng)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = NULL;
    }

    m_RmlView.Release();
}

bool CGatemanWindow::UpdateMouseEvent()
{
    return !UI::RmlBridge::IsPointerOver(m_RmlView.Document());
}

bool CGatemanWindow::UpdateKeyEvent()
{
    if (g_pNewUISystem->IsVisible(mu::ui::window::INTERFACE_GATEKEEPER) == true)
    {
        if (mu::ui::window::IsPress(VK_ESCAPE) == true)
        {
            g_pNewUISystem->Hide(mu::ui::window::INTERFACE_GATEKEEPER);
            PlayBuffer(SOUND_CLICK01);
            return false;
        }
    }
    return true;
}

bool CGatemanWindow::Update()
{
    // A button RmlUi reported (the original's CButton handling in UpdateMouseEvent()).
    const GATEMAN_BUTTON button = m_PendingButton;
    const bool publicToggle = m_PendingPublicToggle;
    m_PendingButton = GATEMAN_BUTTON_NONE;
    m_PendingPublicToggle = false;
    const HuntFeeInfo* fee = UI::CastleFee::Info();
    if (IsVisible() && publicToggle && fee != nullptr && fee->isOwnerGuildMaster)
    {
        GameLogic::Castle::HuntFeeDraft& draft = UI::CastleFee::Draft();
        draft.SetOpenToOthers(!draft.OpenToOthers());
    }
    else if (IsVisible() && publicToggle && fee == nullptr && g_pUIGateKeeper->GetType() == TOUCH_TYPE_GUILD_MASTER)
        g_pUIGateKeeper->SendPublicSetting();
    if (IsVisible() && button == GATEMAN_BUTTON_EXIT)
    {
        g_pNewUISystem->Hide(mu::ui::window::INTERFACE_GATEKEEPER);
    }
    else if (IsVisible() && button != GATEMAN_BUTTON_NONE && fee != nullptr)
    {
        UpdateFeeMode(*fee, button);
    }
    else if (IsVisible() && button != GATEMAN_BUTTON_NONE)
    {
        switch (g_pUIGateKeeper->GetType())
        {
        case TOUCH_TYPE_PERSON:
            UpdateGuestMode(button);
            break;
        case TOUCH_TYPE_GUILD_STAFF:
            UpdateGuildMemeberMode(button);
            break;
        case TOUCH_TYPE_GUILD_MASTER:
            UpdateGuildMasterMode(button);
            break;
        }
    }

    SyncRmlModel();
    return true;
}

bool CGatemanWindow::Render()
{
    // Nothing native left: the frame, the page and the buttons are RmlUi. Kept because CObject
    // requires the override.
    return true;
}

void CGatemanWindow::OpeningProcess()
{
    // A server with the custom fee answers with the whole fee; until it does (an older server never does), the
    // window shows the Zen-only pages.
    UI::CastleFee::RequestInfo();
}

void CGatemanWindow::ClosingProcess()
{
    SocketClient->ToGameServer()->SendCloseNpcRequest();
}

float CGatemanWindow::GetLayerDepth()
{
    return 5.0f;
}

void CGatemanWindow::UpdateGuildMasterMode(GATEMAN_BUTTON button)
{
    if (button == GATEMAN_BUTTON_SET)
    {
        g_pUIGateKeeper->SendEnteranceFee();
    }
    else if (button == GATEMAN_BUTTON_FEE_UP)
    {
        g_pUIGateKeeper->EnteranceFeeUp();
    }
    else if (button == GATEMAN_BUTTON_FEE_DOWN)
    {
        g_pUIGateKeeper->EnteranceFeeDown();
    }
    else if (button == GATEMAN_BUTTON_ENTER)
    {
        g_pUIGateKeeper->SendEnter();
        g_pNewUISystem->Hide(mu::ui::window::INTERFACE_GATEKEEPER);
    }
}

void CGatemanWindow::UpdateFeeMode(const HuntFeeInfo& fee, GATEMAN_BUTTON button)
{
    // The window stays open until the server answers: a refusal says why, an entry closes it.
    if (button == GATEMAN_BUTTON_SET && fee.isOwnerGuildMaster)
    {
        PlayBuffer(SOUND_CLICK01);
        UI::CastleFee::SendDraft();
    }
    else if (button == GATEMAN_BUTTON_ENTER && (fee.isOwnerGuildMaster || fee.isExempt || fee.openToOthers))
    {
        PlayBuffer(SOUND_CLICK01);
        UI::CastleFee::SendEnter();
    }
}

void CGatemanWindow::UpdateGuildMemeberMode(GATEMAN_BUTTON button)
{
    if (button == GATEMAN_BUTTON_ENTER)
    {
        g_pUIGateKeeper->SendEnter();
        g_pNewUISystem->Hide(mu::ui::window::INTERFACE_GATEKEEPER);
    }
}

void CGatemanWindow::UpdateGuestMode(GATEMAN_BUTTON button)
{
    // Enter is locked (no click) while the castle is closed to guests.
    if (button == GATEMAN_BUTTON_ENTER && g_pUIGateKeeper->IsPublic())
    {
        if ((int)CharacterMachine->Gold >= g_pUIGateKeeper->GetEnteranceFee())
        {
            g_pUIGateKeeper->SendEnter();
            g_pNewUISystem->Hide(mu::ui::window::INTERFACE_GATEKEEPER);
        }
        else
        {
            mu::ui::window::GenericDialogConfig cfg;
            cfg.lines = {
                { I18N::Game::EnteringIsNotAllowed, false },
                { I18N::Game::InsufficientZenForEntering, false },
            };
            mu::ui::window::g_pGenericConfirmDialog->Show(std::move(cfg));
        }
    }
}

void CGatemanWindow::BindRmlModel(Rml::DataModelConstructor& c, GatemanRmlModel& model)
{
    c.Bind("text_px", &model.textPx);
    c.Bind("line_height_px", &model.lineHeightPx);
    auto lineType = c.RegisterStruct<GatemanLine>();
    lineType.RegisterMember("text", &GatemanLine::text);
    lineType.RegisterMember("text_px", &GatemanLine::textPx);
    c.Bind("title", &model.title);
    c.Bind("restriction", &model.restriction);
    c.Bind("members_line1", &model.membersLine1);
    c.Bind("members_line2", &model.membersLine2);
    c.Bind("open_to_non_members", &model.openToNonMembers);
    c.Bind("entrance_fee", &model.entranceFee);
    c.Bind("fee_setting_label", &model.feeSettingLabel);
    c.Bind("view_fee", &model.viewFee);
    c.Bind("fee_range", &model.feeRange);
    c.Bind("fee_range_for", &model.feeRangeFor);
    c.Bind("fee_increment", &model.feeIncrement);
    c.Bind("member_question", &model.memberQuestion);
    c.Bind("guest_fee", &model.guestFee);
    c.Bind("guest_pay_prompt", &model.guestPayPrompt);
    c.Bind("guest_question", &model.guestQuestion);
    c.Bind("denied_line1", &model.deniedLine1);
    c.Bind("denied_line2", &model.deniedLine2);
    c.Bind("denied_line3", &model.deniedLine3);
    c.Bind("denied_line4", &model.deniedLine4);
    auto actionButton = c.RegisterStruct<GatemanActionButton>();
    actionButton.RegisterMember("label", &GatemanActionButton::label);
    actionButton.RegisterMember("shown", &GatemanActionButton::shown);
    actionButton.RegisterMember("locked", &GatemanActionButton::locked);
    c.Bind("confirm_button", &model.confirmButton);
    c.Bind("enter_button", &model.enterButton);
    c.Bind("page", &model.page);
    c.Bind("is_public", &model.isPublic);
    c.Bind("guest_can_afford", &model.guestCanAfford);
    c.Bind("exit_tooltip", &model.exitTooltip);
    BindFeeModel(c, model);
    c.BindEventCallback("gateman_public_toggle",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
                        { m_PendingPublicToggle = true; });
    c.BindEventCallback("gateman_button",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                        {
                            if (arguments.size() == 1)
                                m_PendingButton = static_cast<GATEMAN_BUTTON>(arguments[0].Get<int>(-1));
                        });
}

void CGatemanWindow::BuildRmlUi()
{
    m_RmlView.Ensure();
}

void CGatemanWindow::SyncRmlModel()
{
    BuildRmlUi();
    if (!m_RmlView.Document())
        return;

    // Layer depth 5: over the HUD like every panel the original opened.
    UI::RmlBridge::SyncDocumentVisibilityInFront(m_RmlView.Document(), IsVisible());
    if (!IsVisible())
        return;

    UI::RmlBridge::SyncNativeTextSize(m_RmlView.Binder());
    SyncContent();
}

void CGatemanWindow::SyncContent()
{
    if (const HuntFeeInfo* fee = UI::CastleFee::Info())
    {
        SyncFeeContent(*fee);
        return;
    }

    auto line = MakeLine;
    auto pageLine = MakePageLine;

    // RenderFrame(): the title, in the bold font, which the page then inherited.
    GatemanLine title = line(I18N::Game::GuardNPC, true, TitleBoxWidth);

    GatemanLine restriction, membersLine1, membersLine2;
    GatemanLine openToNonMembers, entranceFee, feeSettingLabel, viewFee;
    GatemanLine feeRange, feeRangeFor, feeIncrement;
    GatemanLine memberQuestion;
    GatemanLine guestFee, guestPayPrompt, guestQuestion;
    GatemanLine deniedLine1, deniedLine2, deniedLine3, deniedLine4;
    GatemanActionButton confirmButton, enterButton;
    bool guestCanAfford = true;

    wchar_t szText[256] = {};
    wchar_t szGold[64] = {};
    const BYTE type = g_pUIGateKeeper->GetType();
    int page = 0;
    if (type == TOUCH_TYPE_GUILD_MASTER)
    {
        // RenderGuildMasterMode().
        page = 1;
        restriction = pageLine(I18N::Game::EntranceRestriction, true);
        // Who may enter now: the original's lines read "Only the guild members / are allowed to enter." whatever
        // the checkbox said, with a stray third line ("is allowed").
        const bool open = g_pUIGateKeeper->IsPublic() == TRUE;
        membersLine1 = pageLine(open ? I18N::Game::CastleFeeNonMembersLine1 : I18N::Game::OnlyTheGuildMembers, false);
        membersLine2 = pageLine(open ? I18N::Game::CastleFeeNonMembersLine2 : I18N::Game::AreAllowedToEnter, false);
        openToNonMembers = line(I18N::Game::CastleFeeOpenToNonMembers, false, ToggleLabelBoxWidth);
        ConvertGold(g_pUIGateKeeper->GetEnteranceFee(), szGold);
        mu_swprintf(szText, I18N::Game::EntranceFeeSZen, szGold);
        entranceFee = line(szText, false, 0.f);
        feeSettingLabel = pageLine(I18N::Game::EntranceFeeSetting, true);
        ConvertGold(g_pUIGateKeeper->GetViewEnteranceFee(), szGold);
        mu_swprintf(szText, L"%ls %ls", szGold, I18N::Game::Zen);
        viewFee = line(szText, false, ViewFeeBoxWidth);
        confirmButton = {StringUtils::WideToNarrow(I18N::Game::Confirm), true, false};
        ConvertGold(g_pUIGateKeeper->GetMaxEnteranceFee(), szGold);
        mu_swprintf(szText, I18N::Game::EntranceFeeRange0SZen, szGold);
        feeRange = pageLine(szText, false);
        feeRangeFor = pageLine(I18N::Game::ForSetting, false);
        ConvertGold(g_pUIGateKeeper->GetAddEnteranceFee(), szGold);
        mu_swprintf(szText, I18N::Game::IncreaseUnitSZen, szGold);
        feeIncrement = pageLine(szText, false);
        enterButton = {StringUtils::WideToNarrow(I18N::Game::Enter), true, false};
    }
    else if (type == TOUCH_TYPE_GUILD_STAFF)
    {
        // RenderGuildMemberMode(): the title's bold font was still set.
        page = 2;
        memberQuestion = pageLine(I18N::Game::WouldYouLikeToEnter, true);
        enterButton = {StringUtils::WideToNarrow(I18N::Game::Enter), true, false};
    }
    else if (type == TOUCH_TYPE_PERSON)
    {
        // RenderGuestMode(): likewise still bold.
        page = 3;
        if (g_pUIGateKeeper->IsPublic())
        {
            ConvertGold(g_pUIGateKeeper->GetEnteranceFee(), szGold);
            mu_swprintf(szText, I18N::Game::EntranceFeeSzen, szGold);
            guestCanAfford = g_pUIGateKeeper->GetEnteranceFee() <= (int)CharacterMachine->Gold;
            guestFee = pageLine(szText, true);
            guestPayPrompt = pageLine(I18N::Game::PayEntranceFeeToEnter, true);
            guestQuestion = pageLine(I18N::Game::WouldYouLikeToEnter, true);
        }
        else
        {
            deniedLine1 = pageLine(I18N::Game::EnteringIsNotAllowed, true);
            deniedLine2 = pageLine(I18N::Game::ApprovalFromTheLordOfACastleIsRequired, true);
            deniedLine3 = pageLine(I18N::Game::ForEntering, true);
            deniedLine4 = pageLine(I18N::Game::PleaseGoBack, true);
        }
        enterButton = {StringUtils::WideToNarrow(I18N::Game::Enter), true,
                       g_pUIGateKeeper->IsPublic() == FALSE};
    }

    SyncField(m_RmlView.Binder(), &GatemanRmlModel::restriction, "restriction", std::move(restriction));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::membersLine1, "members_line1", std::move(membersLine1));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::membersLine2, "members_line2", std::move(membersLine2));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::openToNonMembers, "open_to_non_members", std::move(openToNonMembers));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::entranceFee, "entrance_fee", std::move(entranceFee));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::feeSettingLabel, "fee_setting_label", std::move(feeSettingLabel));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::viewFee, "view_fee", std::move(viewFee));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::feeRange, "fee_range", std::move(feeRange));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::feeRangeFor, "fee_range_for", std::move(feeRangeFor));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::feeIncrement, "fee_increment", std::move(feeIncrement));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::memberQuestion, "member_question", std::move(memberQuestion));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::guestFee, "guest_fee", std::move(guestFee));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::guestPayPrompt, "guest_pay_prompt", std::move(guestPayPrompt));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::guestQuestion, "guest_question", std::move(guestQuestion));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::deniedLine1, "denied_line1", std::move(deniedLine1));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::deniedLine2, "denied_line2", std::move(deniedLine2));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::deniedLine3, "denied_line3", std::move(deniedLine3));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::deniedLine4, "denied_line4", std::move(deniedLine4));
    SyncField(m_RmlView.Binder(), &GatemanRmlModel::guestCanAfford, "guest_can_afford", guestCanAfford);
    SyncFrame(std::move(title), page, g_pUIGateKeeper->IsPublic() == TRUE, std::move(confirmButton),
              std::move(enterButton));
}

void CGatemanWindow::SyncFrame(GatemanLine title, int page, bool isPublic, GatemanActionButton confirmButton,
                               GatemanActionButton enterButton)
{
    auto& binder = m_RmlView.Binder();
    SyncField(binder, &GatemanRmlModel::title, "title", std::move(title));
    SyncField(binder, &GatemanRmlModel::confirmButton, "confirm_button", std::move(confirmButton));
    SyncField(binder, &GatemanRmlModel::enterButton, "enter_button", std::move(enterButton));
    SyncField(binder, &GatemanRmlModel::page, "page", page);
    SyncField(binder, &GatemanRmlModel::isPublic, "is_public", isPublic);
    SyncField(binder, &GatemanRmlModel::lineHeightPx, "line_height_px",
              CUIRenderTextSDLTtf::LineHeightPx(UI::Scaling::FontRole::Normal));
    SyncField(binder, &GatemanRmlModel::exitTooltip, "exit_tooltip", StringUtils::WideToNarrow(I18N::Game::Close388));
}

void CGatemanWindow::BindFeeModel(Rml::DataModelConstructor& c, GatemanRmlModel& model)
{
    auto coinField = c.RegisterStruct<GatemanCoinField>();
    coinField.RegisterMember("shown", &GatemanCoinField::shown);
    coinField.RegisterMember("label", &GatemanCoinField::label);
    coinField.RegisterMember("maximum", &GatemanCoinField::maximum);
    c.Bind("zen_field", &model.zenField);
    c.Bind("wcoinc_field", &model.wcoinCField);
    c.Bind("wcoinp_field", &model.wcoinPField);
    c.Bind("goblin_field", &model.goblinField);
    c.Bind("zen_value", &model.zenValue);
    c.Bind("wcoinc_value", &model.wcoinCValue);
    c.Bind("wcoinp_value", &model.wcoinPValue);
    c.Bind("goblin_value", &model.goblinValue);

    auto itemRow = c.RegisterStruct<GatemanItemRow>();
    itemRow.RegisterMember("name", &GatemanItemRow::name);
    itemRow.RegisterMember("quantity", &GatemanItemRow::quantity);
    itemRow.RegisterMember("has_item", &GatemanItemRow::hasItem);
    c.RegisterArray<std::vector<GatemanItemRow>>();
    c.Bind("item_rows", &model.itemRows);
    c.Bind("items_label", &model.itemsLabel);
    c.Bind("fee_status", &model.feeStatus);
    c.Bind("fee_status_failed", &model.feeStatusFailed);
    c.Bind("visitor_fee", &model.visitorFee);
    c.Bind("fee_version", &model.feeVersion);

    // An item row's item and quantity: the custom fee page's arrows and steppers.
    c.BindEventCallback("castlefee_item",
                        [](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                        {
                            if (arguments.size() != 2)
                                return;
                            PlayBuffer(SOUND_CLICK01);
                            UI::CastleFee::Draft().CycleItem(static_cast<std::size_t>(arguments[0].Get<int>(-1)),
                                                             arguments[1].Get<int>(0));
                        });
    c.BindEventCallback("castlefee_quantity",
                        [](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                        {
                            if (arguments.size() != 2)
                                return;
                            UI::CastleFee::Draft().StepQuantity(static_cast<std::size_t>(arguments[0].Get<int>(-1)),
                                                                arguments[1].Get<int>(0));
                        });
}

void CGatemanWindow::SyncFeeContent(const HuntFeeInfo& fee)
{
    GatemanActionButton confirmButton;
    GatemanActionButton enterButton{StringUtils::WideToNarrow(I18N::Game::Enter), true, false};
    bool isPublic = fee.openToOthers;
    int page = 0;
    if (fee.isOwnerGuildMaster)
    {
        page = 4;
        isPublic = UI::CastleFee::Draft().OpenToOthers();
        confirmButton = {StringUtils::WideToNarrow(I18N::Game::Confirm), true, false};
        SyncFeeOwnerPage(fee);
    }
    else if (fee.isExempt)
    {
        page = 2;
        SyncField(m_RmlView.Binder(), &GatemanRmlModel::memberQuestion, "member_question",
                  MakePageLine(I18N::Game::WouldYouLikeToEnter, true));
    }
    else if (fee.openToOthers)
    {
        page = 5;
        SyncFeeVisitorPage(fee);
    }
    else
    {
        page = 3;
        enterButton.locked = true;
        SyncDeniedLines();
    }

    SyncFrame(MakeLine(I18N::Game::GuardNPC, true, TitleBoxWidth), page, isPublic, std::move(confirmButton),
              std::move(enterButton));
}

void CGatemanWindow::SyncDeniedLines()
{
    auto& binder = m_RmlView.Binder();
    SyncField(binder, &GatemanRmlModel::deniedLine1, "denied_line1",
              MakePageLine(I18N::Game::EnteringIsNotAllowed, true));
    SyncField(binder, &GatemanRmlModel::deniedLine2, "denied_line2",
              MakePageLine(I18N::Game::ApprovalFromTheLordOfACastleIsRequired, true));
    SyncField(binder, &GatemanRmlModel::deniedLine3, "denied_line3", MakePageLine(I18N::Game::ForEntering, true));
    SyncField(binder, &GatemanRmlModel::deniedLine4, "denied_line4", MakePageLine(I18N::Game::PleaseGoBack, true));
}

void CGatemanWindow::SyncFeeOwnerPage(const HuntFeeInfo& fee)
{
    auto& binder = m_RmlView.Binder();
    const bool open = UI::CastleFee::Draft().OpenToOthers();
    SyncField(binder, &GatemanRmlModel::restriction, "restriction",
              MakePageLine(I18N::Game::EntranceRestriction, true));
    SyncField(binder, &GatemanRmlModel::membersLine1, "members_line1",
              MakePageLine(open ? I18N::Game::CastleFeeNonMembersLine1 : I18N::Game::OnlyTheGuildMembers, false));
    SyncField(binder, &GatemanRmlModel::membersLine2, "members_line2",
              MakePageLine(open ? I18N::Game::CastleFeeNonMembersLine2 : I18N::Game::AreAllowedToEnter, false));
    SyncField(binder, &GatemanRmlModel::openToNonMembers, "open_to_non_members",
              MakeLine(I18N::Game::CastleFeeOpenToNonMembers, false, ToggleLabelBoxWidth));
    SyncField(binder, &GatemanRmlModel::feeSettingLabel, "fee_setting_label",
              MakePageLine(I18N::Game::EntranceFeeSetting, true));
    SyncCoinFields(fee);
    SyncItemRows(fee);

    const UI::CastleFee::StatusLine& status = UI::CastleFee::FeeStatus();
    SyncField(binder, &GatemanRmlModel::feeStatus, "fee_status", MakePageLine(status.text.c_str(), false));
    SyncField(binder, &GatemanRmlModel::feeStatusFailed, "fee_status_failed", status.failed);
}

void CGatemanWindow::SyncCoinFields(const HuntFeeInfo& fee)
{
    // What was typed changes the draft, which keeps it within the limits; a new fee from the server replaces it.
    const std::uint32_t revision = UI::CastleFee::DraftRevision();
    const bool reload = revision != m_DraftRevision;
    m_DraftRevision = revision;

    auto& binder = m_RmlView.Binder();
    GameLogic::Castle::HuntFeeDraft& draft = UI::CastleFee::Draft();
    for (const CoinFieldBinding& binding : CoinFields)
    {
        if (!reload)
            draft.SetCoin(binding.coin, ParseAmount(binder.GetModel().*binding.value));

        GatemanCoinField field;
        field.shown = fee.IsCoinEnabled(binding.coin);
        field.label = Narrow(UI::CastleFee::CoinName(binding.coin));
        wchar_t maximum[64]{};
        mu_swprintf(maximum, I18N::Game::CastleFeeMaximum,
                    Amount(fee.maximumCoins[static_cast<std::size_t>(binding.coin)]).c_str());
        field.maximum = Narrow(maximum);
        SyncField(binder, binding.field, binding.fieldName, std::move(field));
        SyncField(binder, binding.value, binding.valueName, Rml::String(std::to_string(draft.Coin(binding.coin))));
    }
}

void CGatemanWindow::SyncItemRows(const HuntFeeInfo& fee)
{
    auto& binder = m_RmlView.Binder();
    const GameLogic::Castle::HuntFeeDraft& draft = UI::CastleFee::Draft();
    std::vector<GatemanItemRow> rows;
    // Without items the server allows, the fee has no item rows.
    for (std::size_t row = 0; row < draft.Rows().size() && !fee.allowedItems.empty(); ++row)
    {
        const GameLogic::Castle::AllowedFeeItem* item = draft.AllowedItemOf(row);
        if (item == nullptr)
        {
            rows.push_back({Narrow(I18N::Game::CastleFeeNoItem), {}, false});
            continue;
        }
        const std::wstring name = UI::CastleFee::ItemName(item->group, item->number, item->level);
        rows.push_back({Narrow(name.c_str()), Rml::String(std::to_string(draft.Rows()[row].quantity)), true});
    }

    GatemanRmlModel& model = binder.GetModel();
    if (model.itemRows != rows)
    {
        model.itemRows = std::move(rows);
        binder.MarkDirty("item_rows");
    }
    SyncField(binder, &GatemanRmlModel::itemsLabel, "items_label",
              fee.allowedItems.empty() ? GatemanLine{} : MakePageLine(I18N::Game::CastleFeeItems, true));
}

void CGatemanWindow::SyncFeeVisitorPage(const HuntFeeInfo& fee)
{
    auto& binder = m_RmlView.Binder();
    wchar_t text[512]{};
    mu_swprintf(text, I18N::Game::CastleFeeLine, UI::CastleFee::FeeText(fee.fee).c_str());
    SyncField(binder, &GatemanRmlModel::visitorFee, "visitor_fee", MakeFlowLine(text));
    mu_swprintf(text, I18N::Game::CastleFeeVersion, fee.feeVersion);
    SyncField(binder, &GatemanRmlModel::feeVersion, "fee_version", MakePageLine(text, false));
    SyncField(binder, &GatemanRmlModel::guestQuestion, "guest_question",
              MakePageLine(I18N::Game::WouldYouLikeToEnter, true));
}
