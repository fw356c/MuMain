#include "stdafx.h"

#include "UI/Events/RouletteWindow.h"

#include "Audio/DSPlaySound.h"
#include "Core/Utilities/Random.h"
#include "Core/Utilities/StringUtils.h"
#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Items/CComGem.h"
#include "I18N/All.h"
#include "Network/Server/WSclient.h"
#include "Render/Text/CUIRenderText.h"
#include "UI/Chat/ChatMessages.h"
#include "UI/Core/WindowManager.h"
#include "UI/Core/WindowSystem.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlElementBox.h"
#include "UI/RmlBridge/RmlNativeTextSize.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/RmlBridge/RmlSyncField.h"

#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace mu::ui::window;

namespace
{
// The layout of C2 FB 00: the header (C2, size, size, code, sub code), the currency, the item of the
// price (group, number little endian, level), the price and the balance (little endian), the number of
// prizes, then one entry per prize: group, number (little endian), level, count and rarity.
constexpr size_t InformationCurrencyOffset = 5;
constexpr size_t InformationBalanceOffset = 14;
constexpr size_t InformationCountOffset = 18;
constexpr size_t InformationFirstPrizeOffset = 19;
constexpr size_t PrizeSize = 6;

// The layout of C1 FB 01: the header (C1, size, code, sub code), the result, the prize and the balance.
constexpr size_t ResultSize = 10;

// The layout of C1 FB 02: the header (C1, size, code, sub code), the result, the balance (little endian), the
// number of prizes, then the index of each won prize.
constexpr size_t MultiResultBalanceOffset = 5;
constexpr size_t MultiResultCountOffset = 9;
constexpr size_t MultiResultFirstPrizeOffset = 10;

// The spins of the button "x10"; the server allows up to its configured maximum, 10 by default.
constexpr uint32_t SpinsAtOnce = 10;

// The server's results (RouletteSpinResult).
constexpr int ResultWon = 0;
constexpr int ResultNotEnough = 1;
constexpr int ResultInventoryFull = 2;

// The reel: its cells are as wide as the theme's .rl-cell with its margins, and its window shows five.
constexpr float CellPitch = 88.f;
constexpr float ReelWindowWidth = 440.f;
constexpr int ReelLength = 60;
constexpr int WinnerCell = 52;
constexpr double SpinSeconds = 6.0;
// The rarity which the result line wears for a failure.
constexpr int FailureRarity = 9;
// From this rarity on, the prize is greeted as a big win (the server announces it to everybody).
constexpr int BigWinRarity = 3;

uint32_t ReadUInt32(std::span<const BYTE> packet, size_t offset)
{
    return packet[offset] | (packet[offset + 1] << 8) | (packet[offset + 2] << 16)
           | (static_cast<uint32_t>(packet[offset + 3]) << 24);
}

Rml::String Narrow(const std::wstring& text)
{
    return StringUtils::WideToNarrow(text.c_str());
}

std::wstring Format(const wchar_t* format, uint32_t number, const std::wstring& text)
{
    wchar_t buffer[256]{};
    mu_swprintf_s(buffer, std::size(buffer), format, number, text.c_str());
    return buffer;
}

std::wstring Format(const wchar_t* format, uint32_t number)
{
    wchar_t buffer[256]{};
    mu_swprintf_s(buffer, std::size(buffer), format, number);
    return buffer;
}

std::wstring Format(const wchar_t* format, const std::wstring& text)
{
    wchar_t buffer[256]{};
    mu_swprintf_s(buffer, std::size(buffer), format, text.c_str());
    return buffer;
}

// The reel stops with a long, smooth braking, as a case does.
double EaseOut(double t)
{
    return 1.0 - std::pow(1.0 - t, 4.0);
}
} // namespace

CRouletteWindow::CRouletteWindow()
    : m_View("roulette", [this](Rml::DataModelConstructor& c, RouletteRmlModel& model) { BindModel(c, model); },
             {{"Data/Interface/RmlUi/roulette.rml"}}, {.stacking = UI::RmlBridge::ThemedStacking::Front})
{
}

CRouletteWindow::~CRouletteWindow()
{
    Release();
}

bool CRouletteWindow::Create(CManager* manager)
{
    if (manager == nullptr)
    {
        return false;
    }

    m_Manager = manager;
    m_Manager->AddUIObj(INTERFACE_ROULETTE, this);
    m_View.Ensure();
    Show(false);
    return true;
}

void CRouletteWindow::Release()
{
    m_ItemTarget.Disable();
    m_View.Release();
    if (m_Manager != nullptr)
    {
        m_Manager->RemoveUIObj(this);
        m_Manager = nullptr;
    }
}

void CRouletteWindow::BindModel(Rml::DataModelConstructor& c, RouletteRmlModel& model)
{
    c.Bind("text_px", &model.textPx);
    c.Bind("bold_text_px", &model.boldTextPx);
    c.Bind("title", &model.title);
    c.Bind("balance_line", &model.balanceLine);
    c.Bind("spin_label", &model.spinLabel);
    c.Bind("spin_many_label", &model.spinManyLabel);
    c.Bind("close_label", &model.closeLabel);
    c.Bind("result_line", &model.resultLine);
    c.Bind("result_rarity", &model.resultRarity);
    c.Bind("can_spin", &model.canSpin);
    c.Bind("can_spin_many", &model.canSpinMany);
    c.Bind("show_won", &model.showWon);
    c.Bind("reel_transform", &model.reelTransform);

    auto cell = c.RegisterStruct<RouletteCellEntry>();
    cell.RegisterMember("name", &RouletteCellEntry::name);
    cell.RegisterMember("rarity", &RouletteCellEntry::rarity);
    cell.RegisterMember("name_px", &RouletteCellEntry::namePx);
    c.RegisterArray<std::vector<RouletteCellEntry>>();
    c.Bind("cells", &model.cells);
    c.Bind("won", &model.won);

    c.BindEventCallback("roulette_spin", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { Spin(); });
    c.BindEventCallback("roulette_spin_many", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { SpinMany(); });
    c.BindEventCallback("roulette_close", [](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
                        { g_pNewUISystem->Hide(INTERFACE_ROULETTE); });
}

void CRouletteWindow::SetInformation(const Price& price, uint32_t balance, std::vector<Prize> prizes)
{
    m_Price = price;
    m_Balance = balance;
    m_Prizes = std::move(prizes);
    if (!IsSpinning())
    {
        m_State = State::Idle;
        m_WonPrize = -1;
        m_Many = false;
        m_WonPrizes.clear();
        m_FailedResult = 0;
        BuildIdleReel();
    }

    if (!IsVisible())
    {
        g_pNewUISystem->Show(INTERFACE_ROULETTE);
    }
}

void CRouletteWindow::SetResult(int result, int prizeIndex, uint32_t balance)
{
    m_Balance = balance;
    if (m_State != State::Waiting || m_Many)
    {
        return;
    }

    if (result != ResultWon || prizeIndex < 0 || prizeIndex >= static_cast<int>(m_Prizes.size()))
    {
        m_State = State::Idle;
        m_FailedResult = result == ResultWon ? -1 : result;
        return;
    }

    m_WonPrize = prizeIndex;
    m_FailedResult = 0;
    BuildReelTo(prizeIndex);
    m_State = State::Spinning;
    m_SpinStart = std::chrono::steady_clock::now();
}

void CRouletteWindow::SetMultiResult(int result, std::vector<int> prizeIndexes, uint32_t balance)
{
    m_Balance = balance;
    if (m_State != State::Waiting || !m_Many)
    {
        return;
    }

    const bool valid = !prizeIndexes.empty()
                       && std::ranges::all_of(prizeIndexes, [this](int index)
                                              { return index >= 0 && index < static_cast<int>(m_Prizes.size()); });
    if (result != ResultWon || !valid)
    {
        m_State = State::Idle;
        m_FailedResult = result == ResultWon ? -1 : result;
        return;
    }

    // The reel stops on the rarest prize, the first of them if several are as rare.
    int best = prizeIndexes.front();
    for (const int index : prizeIndexes)
    {
        if (m_Prizes[index].rarity > m_Prizes[best].rarity)
        {
            best = index;
        }
    }

    m_WonPrizes = std::move(prizeIndexes);
    m_WonPrize = best;
    m_FailedResult = 0;
    BuildReelTo(best);
    m_State = State::Spinning;
    m_SpinStart = std::chrono::steady_clock::now();
}

void CRouletteWindow::SpinMany()
{
    if (m_State == State::Waiting || m_State == State::Spinning || m_Prizes.empty()
        || m_Balance < static_cast<uint64_t>(m_Price.amount) * SpinsAtOnce || SocketClient == nullptr)
    {
        return;
    }

    PlayBuffer(SOUND_CLICK01);
    m_State = State::Waiting;
    m_Many = true;
    m_WonPrize = -1;
    m_WonPrizes.clear();
    m_FailedResult = 0;
    SocketClient->ToGameServer()->SendRouletteMultiSpin(static_cast<BYTE>(SpinsAtOnce));
}

void CRouletteWindow::Spin()
{
    if (m_State == State::Waiting || m_State == State::Spinning || m_Prizes.empty() || m_Balance < m_Price.amount
        || SocketClient == nullptr)
    {
        return;
    }

    PlayBuffer(SOUND_CLICK01);
    m_State = State::Waiting;
    m_Many = false;
    m_WonPrize = -1;
    m_WonPrizes.clear();
    m_FailedResult = 0;
    SocketClient->ToGameServer()->SendRouletteSpin();
}

int CRouletteWindow::RandomPrizeIndex() const
{
    // The cells around the prize are filled the way a case shows its contents: mostly the common
    // prizes, the rarer the fewer. The chances themselves stay on the server.
    static constexpr int RarityWeights[] = {40, 25, 15, 8, 4};
    int total = 0;
    for (const Prize& prize : m_Prizes)
    {
        total += RarityWeights[std::clamp(prize.rarity, 0, 4)];
    }

    int roll = Random::RangeInt(0, std::max(total, 1) - 1);
    for (size_t i = 0; i < m_Prizes.size(); ++i)
    {
        roll -= RarityWeights[std::clamp(m_Prizes[i].rarity, 0, 4)];
        if (roll < 0)
        {
            return static_cast<int>(i);
        }
    }

    return 0;
}

void CRouletteWindow::BuildIdleReel()
{
    m_Reel.clear();
    for (int i = 0; i < ReelLength; ++i)
    {
        m_Reel.push_back(m_Prizes.empty() ? 0 : static_cast<int>(i % m_Prizes.size()));
    }

    m_ReelX = 0.f;
    m_LastTickCell = -1;
}

void CRouletteWindow::BuildReelTo(int prizeIndex)
{
    // The reel starts with what the window shows, so that it doesn't jump.
    const int shownFirst = static_cast<int>(m_ReelX / CellPitch);
    std::vector<int> reel;
    for (int i = 0; i < ReelLength; ++i)
    {
        const int shown = shownFirst + i;
        reel.push_back(i < 8 && shown < static_cast<int>(m_Reel.size()) ? m_Reel[shown] : RandomPrizeIndex());
    }

    reel[WinnerCell] = prizeIndex;
    m_Reel = std::move(reel);
    m_ReelX -= static_cast<float>(shownFirst) * CellPitch;

    // The prize stops in the middle, in the theme's frame.
    m_TargetX = WinnerCell * CellPitch + CellPitch / 2.f - ReelWindowWidth / 2.f;
    m_StartX = m_ReelX;
    m_LastTickCell = static_cast<int>((m_ReelX + ReelWindowWidth / 2.f) / CellPitch);
}

void CRouletteWindow::Animate()
{
    if (m_State != State::Spinning)
    {
        return;
    }

    const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - m_SpinStart).count();
    const double t = std::clamp(elapsed / SpinSeconds, 0.0, 1.0);
    m_ReelX = m_StartX + static_cast<float>(EaseOut(t)) * (m_TargetX - m_StartX);

    // A click each time a cell passes the marker.
    const int cell = static_cast<int>((m_ReelX + ReelWindowWidth / 2.f) / CellPitch);
    if (cell != m_LastTickCell)
    {
        m_LastTickCell = cell;
        PlayBuffer(SOUND_CLICK01);
    }

    if (t >= 1.0)
    {
        Stop();
    }
}

void CRouletteWindow::Stop()
{
    if (m_State != State::Spinning && m_State != State::Waiting)
    {
        return;
    }

    if (m_State == State::Spinning)
    {
        m_ReelX = m_TargetX;
        const bool bigWin = m_WonPrize >= 0 && m_Prizes[m_WonPrize].rarity >= BigWinRarity;
        PlayBuffer(bigWin ? SOUND_LEVEL_UP : SOUND_JEWEL01);
        m_State = State::Stopped;
    }
    else
    {
        m_State = State::Idle;
    }

    for (const std::wstring& message : m_DeferredMessages)
    {
        UI::Chat::PostSystem(message, TYPE_SYSTEM_MESSAGE);
    }

    m_DeferredMessages.clear();
}

void CRouletteWindow::ClosingProcess()
{
    // Closed while the reel runs: the prize is already in the inventory, so its line shows now.
    Stop();
    m_State = State::Idle;
    m_WonPrize = -1;
    m_Many = false;
    m_WonPrizes.clear();
    m_FailedResult = 0;
}

std::wstring CRouletteWindow::PrizeName(const Prize& prize) const
{
    if (prize.group < 0 || prize.group >= MAX_ITEM_TYPE || prize.number < 0 || prize.number >= MAX_ITEM_INDEX)
    {
        return {};
    }

    std::wstring name = GetItemName(prize.group * MAX_ITEM_INDEX + prize.number, prize.level);
    // A packed jewel is named by its jewel and how many it holds, its level the pack of 10, 20 or 30: the name of
    // the bundle is too long for a cell.
    ITEM packed{};
    packed.Type = static_cast<short>(prize.group * MAX_ITEM_INDEX + prize.number);
    packed.Level = prize.level;
    if (const int jewels = COMGEM::CalcCompiledCount(&packed); jewels > 0)
    {
        const std::wstring jewel = COMGEM::GetJewelName(COMGEM::Check_Jewel_Com(packed.Type));
        name = (jewel.empty() ? name : jewel) + L" x" + std::to_wstring(jewels);
    }
    if (prize.count > 1)
    {
        name = std::to_wstring(prize.count) + L"x " + name;
    }

    return name;
}

RouletteCellEntry CRouletteWindow::CellOf(const Prize& prize) const
{
    // The name shrinks to fit the 84 wide cell, as RenderText() shrinks a text wider than its box.
    constexpr float NameBoxWidth = 80.f;
    const std::wstring name = PrizeName(prize);
    g_pRenderText->SetFont(g_hFont);
    const int measured = g_pRenderText->MeasureText(name.c_str(), static_cast<int>(name.size())).cx;
    return {Narrow(name), prize.rarity,
            UI::RmlBridge::NativeTextPxInBox(UI::Scaling::FontRole::Normal, static_cast<float>(measured), NameBoxWidth)};
}

std::wstring CRouletteWindow::CurrencyName() const
{
    switch (m_Price.currency)
    {
    case 1:
        return I18N::Game::Zen;
    case 2:
        return I18N::Game::RouletteWCoinC;
    case 3:
        return I18N::Game::RouletteWCoinP;
    case 4:
        return I18N::Game::RouletteGoblinPoints;
    default:
        return PrizeName({m_Price.group, m_Price.number, m_Price.level, 1, 0});
    }
}

bool CRouletteWindow::UpdateMouseEvent()
{
    return !UI::RmlBridge::IsPointerOver(m_View.Document());
}

bool CRouletteWindow::UpdateKeyEvent()
{
    if (IsVisible() && IsPress(VK_ESCAPE))
    {
        g_pNewUISystem->Hide(INTERFACE_ROULETTE);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }

    return true;
}

bool CRouletteWindow::Update()
{
    m_View.Ensure();
    Rml::ElementDocument* document = m_View.Document();
    if (document == nullptr)
    {
        return true;
    }

    UI::RmlBridge::SyncDocumentVisibilityInFront(document, IsVisible());
    m_ItemTarget.Sync(document->GetElementById("rl_icons"), IsVisible());
    if (!IsVisible())
    {
        return true;
    }

    Animate();
    SyncModel();
    return true;
}

bool CRouletteWindow::Render()
{
    // The window is RmlUi; its items are drawn into #rl_icons by m_ItemTarget.
    return true;
}

void CRouletteWindow::SyncModel()
{
    auto& binder = m_View.Binder();
    UI::RmlBridge::SyncNativeTextSize(binder);
    SyncField(binder, &RouletteRmlModel::boldTextPx, "bold_text_px", UI::RmlBridge::NativeTextPx(UI::Scaling::FontRole::Bold));
    SyncField(binder, &RouletteRmlModel::title, "title", Narrow(I18N::Game::Roulette));
    const std::wstring currency = CurrencyName();
    SyncField(binder, &RouletteRmlModel::balanceLine, "balance_line",
              Narrow(Format(I18N::Game::RouletteBalanceULs, m_Balance, currency)));
    SyncField(binder, &RouletteRmlModel::spinLabel, "spin_label",
              Narrow(Format(I18N::Game::RouletteSpinULs, m_Price.amount, currency)));
    SyncField(binder, &RouletteRmlModel::spinManyLabel, "spin_many_label",
              Narrow(Format(I18N::Game::RouletteSpinManyU, SpinsAtOnce)));
    SyncField(binder, &RouletteRmlModel::closeLabel, "close_label", Narrow(I18N::Game::RouletteClose));
    const bool ready = (m_State == State::Idle || m_State == State::Stopped) && !m_Prizes.empty();
    SyncField(binder, &RouletteRmlModel::canSpin, "can_spin", ready && m_Balance >= m_Price.amount);
    SyncField(binder, &RouletteRmlModel::canSpinMany, "can_spin_many",
              ready && m_Balance >= static_cast<uint64_t>(m_Price.amount) * SpinsAtOnce);
    const bool showWon = m_State == State::Stopped && m_Many && !m_WonPrizes.empty();
    SyncField(binder, &RouletteRmlModel::showWon, "show_won", showWon);
    char transform[64]{};
    std::snprintf(transform, sizeof(transform), "translateX(%.1fpx)", -m_ReelX);
    SyncField(binder, &RouletteRmlModel::reelTransform, "reel_transform", Rml::String(transform));

    std::wstring result;
    int resultRarity = 0;
    if (showWon)
    {
        result = Format(I18N::Game::RouletteYouWonManyU, static_cast<uint32_t>(m_WonPrizes.size()));
        resultRarity = m_Prizes[m_WonPrize].rarity;
    }
    else if (m_State == State::Stopped && m_WonPrize >= 0)
    {
        result = Format(I18N::Game::RouletteYouWonLs, PrizeName(m_Prizes[m_WonPrize]));
        resultRarity = m_Prizes[m_WonPrize].rarity;
    }
    else if (m_FailedResult == ResultNotEnough)
    {
        result = Format(I18N::Game::RouletteNotEnoughLs, currency);
        resultRarity = FailureRarity;
    }
    else if (m_FailedResult == ResultInventoryFull)
    {
        result = I18N::Game::RouletteInventoryFull;
        resultRarity = FailureRarity;
    }
    else if (m_FailedResult != 0)
    {
        result = I18N::Game::RouletteUnavailable;
        resultRarity = FailureRarity;
    }

    SyncField(binder, &RouletteRmlModel::resultLine, "result_line", Narrow(result));
    SyncField(binder, &RouletteRmlModel::resultRarity, "result_rarity", resultRarity);

    std::vector<RouletteCellEntry> cells;
    cells.reserve(m_Reel.size());
    for (const int prize : m_Reel)
    {
        if (prize >= 0 && prize < static_cast<int>(m_Prizes.size()))
        {
            cells.push_back(CellOf(m_Prizes[prize]));
        }
    }

    RouletteRmlModel& model = binder.GetModel();
    if (model.cells != cells)
    {
        model.cells = std::move(cells);
        binder.MarkDirty("cells");
    }

    std::vector<RouletteCellEntry> won;
    if (showWon)
    {
        for (const int prize : m_WonPrizes)
        {
            won.push_back(CellOf(m_Prizes[prize]));
        }
    }

    if (model.won != won)
    {
        model.won = std::move(won);
        binder.MarkDirty("won");
    }
}

void CRouletteWindow::RenderItems()
{
    Rml::ElementDocument* document = m_View.Document();
    if (document == nullptr)
    {
        return;
    }

    Rml::Vector2f windowOffset{0.f, 0.f};
    Rml::Vector2f windowSize{0.f, 0.f};
    Rml::Element* window = document->GetElementById("rl_window");
    if (window == nullptr || !UI::RmlBridge::DrawnBox(*window, Rml::BoxArea::Border, windowOffset, windowSize))
    {
        return;
    }

    // The icons follow the reel's offset of this frame, not the boxes of the last layout, which lag
    // a frame behind while the reel runs. Their place in a cell and their size are the first icon's.
    Rml::Element* first = document->QuerySelector(".rl-icon");
    Rml::Element* firstCell = document->QuerySelector(".rl-cell");
    Rml::Vector2f iconOffset;
    Rml::Vector2f iconSize;
    Rml::Vector2f cellOffset;
    Rml::Vector2f cellSize;
    if (first == nullptr || firstCell == nullptr
        || !UI::RmlBridge::DrawnBox(*first, Rml::BoxArea::Border, iconOffset, iconSize)
        || !UI::RmlBridge::DrawnBox(*firstCell, Rml::BoxArea::Border, cellOffset, cellSize))
    {
        return;
    }

    if (m_State == State::Stopped && m_Many && !m_WonPrizes.empty())
    {
        // The list of the prizes of several spins: each item in its entry's icon box.
        Rml::ElementList icons;
        document->QuerySelectorAll(icons, ".rl-won-icon");
        for (size_t i = 0; i < icons.size() && i < m_WonPrizes.size(); ++i)
        {
            Rml::Vector2f offset;
            Rml::Vector2f size;
            if (!UI::RmlBridge::DrawnBox(*icons[i], Rml::BoxArea::Border, offset, size))
            {
                continue;
            }

            const Prize& p = m_Prizes[m_WonPrizes[i]];
            RenderItem3D(offset.x, offset.y, size.x, size.y, p.group * MAX_ITEM_INDEX + p.number, p.level, 0, 0, false);
        }

        return;
    }

    const float scale = windowSize.x / ReelWindowWidth;
    const float iconInCell = iconOffset.x - cellOffset.x;
    const float firstCellX = windowOffset.x + (CellPitch - cellSize.x / scale) / 2.f * scale;
    for (size_t i = 0; i < m_Reel.size(); ++i)
    {
        const int prize = m_Reel[i];
        const float x = firstCellX + (static_cast<float>(i) * CellPitch - m_ReelX) * scale + iconInCell;
        if (prize < 0 || prize >= static_cast<int>(m_Prizes.size()) || x + iconSize.x < windowOffset.x
            || x > windowOffset.x + windowSize.x)
        {
            continue;
        }

        const Prize& p = m_Prizes[prize];
        RenderItem3D(x, iconOffset.y, iconSize.x, iconSize.y, p.group * MAX_ITEM_INDEX + p.number, p.level, 0, 0, false);
    }
}

namespace UI::Roulette
{
void RequestOpen()
{
    if (SocketClient != nullptr)
    {
        SocketClient->ToGameServer()->SendRouletteOpen();
    }
}

void ReceiveInformation(std::span<const BYTE> packet)
{
    if (g_pRouletteWindow == nullptr || packet.size() <= InformationCountOffset)
    {
        return;
    }

    CRouletteWindow::Price price;
    price.currency = packet[InformationCurrencyOffset];
    price.group = packet[InformationCurrencyOffset + 1];
    price.number = packet[InformationCurrencyOffset + 2] | (packet[InformationCurrencyOffset + 3] << 8);
    price.level = packet[InformationCurrencyOffset + 4];
    price.amount = ReadUInt32(packet, InformationCurrencyOffset + 5);
    const uint32_t balance = ReadUInt32(packet, InformationBalanceOffset);

    std::vector<CRouletteWindow::Prize> prizes;
    const size_t count = packet[InformationCountOffset];
    for (size_t i = 0; i < count; ++i)
    {
        const size_t offset = InformationFirstPrizeOffset + (i * PrizeSize);
        if (offset + PrizeSize > packet.size())
        {
            break;
        }

        CRouletteWindow::Prize prize;
        prize.group = packet[offset];
        prize.number = packet[offset + 1] | (packet[offset + 2] << 8);
        prize.level = packet[offset + 3];
        prize.count = std::max<int>(packet[offset + 4], 1);
        prize.rarity = std::clamp<int>(packet[offset + 5], 0, 4);
        prizes.push_back(prize);
    }

    g_pRouletteWindow->SetInformation(price, balance, std::move(prizes));
}

void ReceiveResult(std::span<const BYTE> packet)
{
    if (g_pRouletteWindow == nullptr || packet.size() < ResultSize)
    {
        return;
    }

    g_pRouletteWindow->SetResult(packet[4], packet[5], ReadUInt32(packet, 6));
}

void ReceiveMultiResult(std::span<const BYTE> packet)
{
    if (g_pRouletteWindow == nullptr || packet.size() < MultiResultFirstPrizeOffset)
    {
        return;
    }

    std::vector<int> prizes;
    const size_t count = packet[MultiResultCountOffset];
    for (size_t i = 0; i < count && MultiResultFirstPrizeOffset + i < packet.size(); ++i)
    {
        prizes.push_back(packet[MultiResultFirstPrizeOffset + i]);
    }

    g_pRouletteWindow->SetMultiResult(packet[4], std::move(prizes), ReadUInt32(packet, MultiResultBalanceOffset));
}

bool DeferWhileSpinning(const wchar_t* message)
{
    if (g_pRouletteWindow == nullptr || !g_pRouletteWindow->IsSpinning())
    {
        return false;
    }

    g_pRouletteWindow->DeferMessage(message);
    return true;
}
} // namespace UI::Roulette
