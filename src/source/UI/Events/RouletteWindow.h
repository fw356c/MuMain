#pragma once

#include "UI/Core/WindowObject.h"
#include "UI/Inventory/ItemCameraTarget.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <RmlUi/Core/Types.h>

#include <chrono>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace mu::ui::window
{
class CManager;

// One cell of the reel.
struct RouletteCellEntry
{
    Rml::String name;
    int rarity = 0;
    float namePx = 0.f; // the name's text size, shrunk to fit its cell

    bool operator==(const RouletteCellEntry&) const = default;
};

struct RouletteRmlModel
{
    float textPx = 0.f;     // native normal text size in physical px (RmlNativeTextSize.h)
    float boldTextPx = 0.f; // native bold text size
    Rml::String title;
    Rml::String balanceLine;
    Rml::String spinLabel;
    Rml::String spinManyLabel;
    Rml::String closeLabel;
    Rml::String resultLine;
    int resultRarity = 0; // the rarity of the won prize; 9 for a failure
    bool canSpin = false;
    bool canSpinMany = false;
    bool showWon = false; // the prizes of several spins at once, over the reel
    std::vector<RouletteCellEntry> won;
    Rml::String reelTransform; // how far the reel has run left: translateX(-x px), in reference px
    std::vector<RouletteCellEntry> cells;
};

// The roulette, a custom extension of the server (packets C1/C2 FB): a reel of the prizes runs under
// a marker and stops on the prize which the server drew, as a case opens. The server keeps the
// chances, takes the price and gives the prize; the window only shows it. The prize's "obtained"
// line of the chat waits until the reel stops, so that it doesn't tell the prize before.
class CRouletteWindow : public CObject
{
public:
    // A prize, as the server sent it.
    struct Prize
    {
        int group = 0;
        int number = 0;
        int level = 0;
        int count = 1;
        int rarity = 0;
    };

    // What a spin costs.
    struct Price
    {
        int currency = 0; // RouletteCurrency of the server: 0 item, 1 zen, 2 WCoin (C), 3 WCoin (P), 4 goblin points
        int group = 0;
        int number = 0;
        int level = 0;
        uint32_t amount = 0;
    };

    CRouletteWindow();
    ~CRouletteWindow() override;

    bool Create(CManager* manager);
    void Release();

    bool UpdateMouseEvent() override;
    bool UpdateKeyEvent() override;
    bool Update() override;
    bool Render() override;
    float GetLayerDepth() override { return 10.5f; }
    float GetKeyEventOrder() override { return 10.5f; }

    void SetInformation(const Price& price, uint32_t balance, std::vector<Prize> prizes);
    void SetResult(int result, int prizeIndex, uint32_t balance);
    // The result of several spins at once: the reel stops on the rarest prize, then the window lists all.
    void SetMultiResult(int result, std::vector<int> prizeIndexes, uint32_t balance);
    // The reel runs: a chat line which tells the prize waits until it stops.
    bool IsSpinning() const { return m_State == State::Spinning || m_State == State::Waiting; }
    void DeferMessage(std::wstring message) { m_DeferredMessages.push_back(std::move(message)); }
    void ClosingProcess();

private:
    enum class State
    {
        Idle,
        Waiting,  // the spin was asked for; the server's result hasn't arrived
        Spinning, // the reel runs to the prize
        Stopped,  // the reel shows the prize
    };

    void BindModel(Rml::DataModelConstructor& c, RouletteRmlModel& model);
    void Spin();
    void SpinMany();
    void BuildIdleReel();
    void BuildReelTo(int prizeIndex);
    int RandomPrizeIndex() const;
    void Animate();
    void Stop();
    void SyncModel();
    std::wstring PrizeName(const Prize& prize) const;
    RouletteCellEntry CellOf(const Prize& prize) const;
    std::wstring CurrencyName() const;
    void RenderItems();

    UI::RmlBridge::ThemedView<RouletteRmlModel> m_View;
    CManager* m_Manager = nullptr;
    Price m_Price;
    uint32_t m_Balance = 0;
    std::vector<Prize> m_Prizes;
    std::vector<int> m_Reel; // the prize of each cell
    State m_State = State::Idle;
    int m_WonPrize = -1;
    bool m_Many = false;          // the spin is one of several at once
    std::vector<int> m_WonPrizes; // the prizes of several spins at once
    int m_FailedResult = 0;
    float m_ReelX = 0.f;
    float m_StartX = 0.f;
    float m_TargetX = 0.f;
    int m_LastTickCell = -1;
    std::chrono::steady_clock::time_point m_SpinStart;
    std::vector<std::wstring> m_DeferredMessages;
    UI::Items::ItemCameraTarget m_ItemTarget{[this](const Rml::Vector2f&, const Rml::Vector2f&) { RenderItems(); }};
};
} // namespace mu::ui::window

// The feature operations of the roulette, for the network, the window menu and the chat.
namespace UI::Roulette
{
// Asks the server for the prizes; the window opens when they arrive.
void RequestOpen();
void ReceiveInformation(std::span<const BYTE> packet);
void ReceiveResult(std::span<const BYTE> packet);
void ReceiveMultiResult(std::span<const BYTE> packet);
// While the reel runs, the line is kept and shown when it stops; otherwise false.
bool DeferWhileSpinning(const wchar_t* message);
} // namespace UI::Roulette
