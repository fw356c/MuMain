
#if !defined(AFX_NEWUINAMEWINDOW_H__76B140FF_46CB_4DB6_9DA2_5F84F294D212__INCLUDED_)
#define AFX_NEWUINAMEWINDOW_H__76B140FF_46CB_4DB6_9DA2_5F84F294D212__INCLUDED_

#pragma once

#include "UI/Core/WindowManager.h"
#include "UI/Character/WorldLabelLayer.h"
#include "UI/HUD/HudStatus.h"
#include "UI/HUD/MatchStatus.h"

#include <cstdint>

namespace mu::ui::window
{
    // item name
    class CNameWindow : public CObject
    {
    public:
        CNameWindow();
        virtual ~CNameWindow();

        bool Create(CManager* pNewUIMng);
        void Release();

        bool UpdateMouseEvent() override;
        bool UpdateKeyEvent() override;
        bool Update() override;
        bool Render() override;
        void PrepareFrame() override;
        void Show(bool bShow) override;

        // True when the world-label layer draws RenderInterface()'s overlays -- the party members'
        // HP bars over their heads, the siege build-time bars, the Kanturu result banner -- and the
        // Kalima object labels (RenderObjectDescription()), recorded under the name labels as the
        // original drew them before them; the main scene then leaves them out.
        bool RecordsInterfaceOverlays() const;

        float GetLayerDepth() override; // 1.0f

        // Which names of the items on the ground show. A PC's Alt toggles all of them on and off; the touch HUD
        // starts with the notable ones and those near the hero, and its Names button cycles the three.
        enum class ItemNames : std::uint8_t
        {
            Off,
            NotableAndNear,
            All,
        };
        void ToggleItemNames();
        void CycleItemNames();
        [[nodiscard]] ItemNames GetItemNames() const
        {
            return m_itemNames;
        }
        [[nodiscard]] bool IsShowingItemNames() const;

    private:
        // Everything this window draws; recorded into m_labelLayer (RmlUi) when it is available,
        // drawn natively otherwise.
        void RenderLabels();
        void RenderName();
        void RefreshNameTags();

        UI::Character::WorldLabelLayer m_labelLayer;
        UI::Hud::StatusTexts m_statusTexts;
        UI::Hud::MatchStatus m_matchStatus;

        CManager* m_pNewUIMng;		// UI manager

        ItemNames m_itemNames;
        bool m_bShowMonsterHealthBar;

        void RenderMonsterHealthBars();
    };
}

#endif // !defined(AFX_NEWUINAMEWINDOW_H__76B140FF_46CB_4DB6_9DA2_5F84F294D212__INCLUDED_)
