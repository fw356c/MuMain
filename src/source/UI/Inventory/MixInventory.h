
#pragma once

#include "UI/Inventory/ItemCameraTarget.h"
#include "UI/Inventory/ItemGridModel.h"
#include "Render/RmlUi/RmlUiRuntime.h"
#include "UI/Core/WindowObject.h"
#include "UI/Inventory/InventoryCtrl.h"
#include "UI/Inventory/MyInventory.h"
#include "UI/Inventory/SocketListSelection.h"
#include "UI/Inventory/Touch/MixFiller.h"
#include "UI/Inventory/Touch/MixReturner.h"
#include "UI/RmlBridge/RmlThemedView.h"
#include <span>
#include <string>
#include <vector>

namespace Rml { class ElementDocument; }

namespace mu::ui::window
{
    class CMixInventory : public CObject
    {
    public:
        enum MIX_STATE
        {
            MIX_READY = 0,
            MIX_REQUESTED,
            MIX_FINISHED
        };

    private:

        CManager* m_pNewUIMng;
        CInventoryCtrl* m_pNewInventoryCtrl;


        int m_iMixState;
        int m_iMixEffectTimer;
        float m_fInventoryColor[3];
        float m_fInventoryWarningColor[3];

        UI::Inventory::SocketListSelection m_SocketSelection;
        std::vector<DWORD> m_SocketItemKeys;
        bool m_SocketTextDirty = true;

        struct SocketListLine
        {
            Rml::String text;
            int index = 0;
            bool selected = false;
            bool operator==(const SocketListLine&) const = default;
        };
        struct MixLine
        {
            Rml::String text;
            // What the line is telling the player, which each theme colours: "missing" (a source
            // this recipe has none of), "partial", "ready", or for a description "normal",
            // "warning", "loss" (the item is destroyed on failure) and "dim".
            Rml::String kind;
            // Which row of the description block the line occupies -- RenderMixDescriptions()
            // skipped rows between some lines, so this is the row it chose, not its position in
            // the list. The theme turns it into a top. Unused (0/false) for the other line lists.
            int row = 0;
            bool alignLeft = false;
            // Native RenderText() shrinks a line to its box (FontScaleForBounds); this is that
            // factor for description lines, against a box kept inside the window (measured in the
            // window's own RmlUi font). 1 = fits.
            float fit = 1.f;
            bool operator==(const MixLine&) const = default;
        };
        // One kind of combination of the Chaos Goblin, as the touch layout offers it.
        struct MixChoice
        {
            Rml::String label;
            Rml::String detail;
            int type = 0;
            bool operator==(const MixChoice&) const = default;
        };
        struct MixInventoryRmlModel
        {
            // The touch layout (docs/touch-controls.md, The Chaos Machine): it never shows on a PC.
            bool touch = false;
            // The kind of combination is being chosen: the choices stand in the grid's place.
            bool choosing = false;
            Rml::String choicePrompt;
            std::vector<MixChoice> choices;
            Rml::String touchMixLabel;
            // The recipe is complete: Mix does something.
            bool touchMixReady = false;
            // Back leads to the choice.
            bool touchBack = false;
            bool touchBackReady = false;
            Rml::String touchBackLabel;
            // What went wrong or how the combination ended, in the lists' place; empty when there is nothing to tell.
            Rml::String touchNotice;
            // The notice's colour: "error" red, "good" green, "" plain.
            Rml::String touchNoticeKind;
            // What the machine does and costs, under the lists: descriptionLines in the touch layout's one column.
            std::vector<MixLine> touchLines;
            float textPx = 0.f; // native text size in physical px (RmlNativeTextSize.h)
            Rml::String title;
            bool mixVisible = true;
            bool mixLocked = false;
            Rml::String mixTooltip;

            // Former RenderFrame()/RenderMixDescriptions() native text block, ported here --
            // see SyncMixContentModel()'s own comment for the byte-for-byte translation of each
            // field's source condition/color.
            bool showTaxRate = false;
            Rml::String taxRateText;
            float taxRateFit = 1.f; // MixLine::fit for the tax line (native 160 box)

            bool showRecipe = false;
            Rml::String recipeLine1, recipeLine2;
            bool showRecipeLine2 = false;
            bool recipeReady = false; // IsReadyToMix(); the theme colours the recipe name

            bool showSuccessRate = false;
            Rml::String successRateText;
            bool successBoosted = false; // a chaos-rate bonus is in the shown rate
            // The server's crafting bonus after the success rate ("+5% CS", "-10% Crywolf", "= 55%"); kind is
            // bonus-positive, bonus-negative or bonus-total. Empty without a bonus.
            std::vector<MixLine> bonusParts;

            bool showRequiredZen = false;
            Rml::String requiredZenText;

            bool showPrediction = false;
            Rml::String predictionText;

            std::vector<MixLine> sourceLines;
            std::vector<MixLine> statusLines;
            std::vector<MixLine> adviceLines;
            std::vector<MixLine> descriptionLines;
        // The castle senior recipe's block starts a row lower than every other mix's.
        bool descriptionsLowered = false;

            bool showSocketPrompt = false;
            Rml::String socketPromptText;

            bool showSocketList = false;
            std::vector<SocketListLine> socketLines;
            // The grids as their documents draw them (CInventoryCtrl::Cells()).
            UI::Items::ItemGridCells gridCells;
        };
        void BindRmlModel(Rml::DataModelConstructor& c, MixInventoryRmlModel& model);
        friend struct MixInventoryRmlTestAccess;
        void OnRmlReloaded();
        UI::RmlBridge::ThemedView<MixInventoryRmlModel> m_RmlView{"mix_inventory",
            [this](Rml::DataModelConstructor& c, MixInventoryRmlModel& model) { BindRmlModel(c, model); },
            {{"Data/Interface/RmlUi/mix_inventory.rml"}},
            {.afterReload = [this] { OnRmlReloaded(); }}};

        // The grids' items, into the document's #item_view.
        void RenderItems();
        UI::Items::ItemCameraTarget m_ItemTarget{[this](const Rml::Vector2f&, const Rml::Vector2f&) { RenderItems(); }};

        void BuildRmlUi();
        void SyncRmlModel();

    public:
        CMixInventory();
        virtual ~CMixInventory();

        bool Create(CManager* pNewUIMng);
        void Release();

        bool InsertItem(int iIndex, std::span<const BYTE> pbyItemPacket);
        bool ProcessMyInvenItemAutoMove(CInventoryCtrl* sourceCtrl = nullptr);
        bool ProcessMixItemAutoMoveToInventory();
        void DeleteItem(int iIndex);
        void DeleteAllItems();

        // Back on a phone (the corner arrow, the system's Back, Voltar): from the grid to the choice of the kind of
        // combination, the items going back to the inventory first. False when there is no such step and Back closes
        // the window: at the choice, at the other NPCs' machines and on a PC.
        bool StepBack();

        void OpeningProcess();
        bool ClosingProcess();

        void SetMixState(int iMixState);
        int GetMixState() { return m_iMixState; }

        int GetPointedItemIndex();

        bool UpdateMouseEvent() override;
        bool UpdateKeyEvent() override;
        bool Update() override;
        bool Render() override;
        Rml::ElementDocument* GetPlacedDocument() const override { return m_RmlView.Document(); }
        // The pointer over the drawn panel.
        bool IsPointerOverPanel();

        float GetLayerDepth() override; //. 3.4f

        CInventoryCtrl* GetInventoryCtrl() const;

        // Whether the item may go into the machine now: no mix is running or done, and a recipe uses it.
        bool TakesItem(ITEM* item);

        // Whether the touch layout offers to put all items like this one in at once: gemstones at the Elpis, which
        // refines each by itself.
        bool TakesAllOf(ITEM* item);
        // Moves them from the inventory, one after the other.
        void PlaceAllOf(const ITEM& item);

        // How the combination ended, shown in the window with the touch controls on (the dark behind it covers the
        // chat, which has the message too). An empty text stands for the plain "it worked" or "it failed".
        void ShowResult(bool succeeded, const std::wstring& text);

    private:
        void ChooseMixType(int type);
        void ShowTypeChoice();
        // Whether the machine takes items now: it is ready, its kind of combination chosen, nothing on its way out.
        bool IsTakingItems() const;
        // Carries the return of the items on, and shows the choice or the notice at its end.
        void UpdateReturn();
        void SyncTouchModel();

        // What the touch layout tells in the lists' place, until the player picks an item up or starts anew.
        struct Notice
        {
            std::wstring text;
            enum class Kind
            {
                None,
                Error,
                Good,
            } kind = Kind::None;
        };
        // An error of the window: in the chat on a PC, in the window with the touch controls on.
        void Report(const std::wstring& text);
        void ClearNotice();
        // Drops the notice once it is outdated, and readies an emptied machine for the next combination.
        void UpdateNotice();
        // The notice's text now: a finished machine with items also says how to take them out.
        std::wstring NoticeText() const;
        void SyncTouchLines(int mixType);
        // The confirmation's two lines.
        std::vector<std::wstring> ConfirmationLines() const;
        // The tall layout takes over or goes (the socket lists): the window is placed anew at its new size.
        void FollowLayout();

        bool m_ChoosingType = false;
        UI::Inventory::Touch::MixReturner m_Returner;
        UI::Inventory::Touch::MixFiller m_Filler;
        Notice m_Notice;
        // An item was held in the last frame.
        bool m_HandWasBusy = false;
        // The gemstones the Elpis was asked to refine.
        int m_RefinedGemstones = 0;
        bool m_TallLayout = false;
        int m_FramesToPlace = 0;

        bool InventoryProcess();
        // Items from the machine's own grid can always move; other items only
        // while the machine is ready and the item is a source of the recipe.
        bool AcceptsHeldItem(CPickedItem* pPickedItem);

        bool AutoMoveItem(CInventoryCtrl* srcCtrl, STORAGE_TYPE srcType,
            CInventoryCtrl* dstCtrl, STORAGE_TYPE dstType, bool requireMixSource);

        // Former RenderFrame()/RenderMixDescriptions() native text -- see its own comment
        // (MixInventory.cpp) for the full per-field translation.
        // #panel\'s drawn size over its laid-out size: the scale its placement gives it.
        float DrawnPanelScale();
        void SyncMixContentModel();
        void SyncSocketListModel();
        bool RefreshSocketOptions();
        void SelectSocket(int index);
    bool PrepareSocketMix();
    void ConfirmMix(int mixType, int mixId, int socketIndex, const std::vector<DWORD>& itemKeys);

        bool CheckMixInventory();
        bool Mix();
        void RenderMixEffect();

        int Rtn_MixRequireZen(int _nMixZen, int _nTax);
    };
}
