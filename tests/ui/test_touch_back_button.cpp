// The touch HUD's back arrow under the documents that cover it (docs/touch-controls.md).
#include "stdafx.h"
#include <doctest.h>

#include "RmlLayoutFixture.h"
#include "UI/HUD/Touch/BackButton.h"

#include <RmlUi/Core.h>

using UI::Touch::IsPressedThroughBackdrop;

namespace
{
const Rml::Vector2f OnBack{30.f, 30.f};

std::string Box(const char* id, const char* place)
{
    return std::string("<rml><body style=\"width:100%;height:100%;pointer-events:none;\"><div id=\"") + id +
           "\" style=\"position:absolute;pointer-events:auto;" + place + "\"></div></body></rml>";
}
} // namespace

TEST_CASE("Back arrow: a full-screen veil and a modal dialog let the finger through, a window over it does not "
          "[ui][touch-back-button]")
{
    UI::Tests::RmlLayoutFixture fixture;
    Rml::ElementDocument* hud = fixture.LoadMarkup(Box("back", "left:8px;top:8px;width:48px;height:48px;"));
    Rml::Element* back = hud->GetElementById("back");
    fixture.Refresh();

    // Nothing over it: the HUD finds the arrow as any other button.
    CHECK_FALSE(IsPressedThroughBackdrop(*back, OnBack));

    SUBCASE("the item windows' veil")
    {
        Rml::ElementDocument* veil = fixture.LoadMarkup(Box("veil", "left:0;top:0;right:0;bottom:0;"));
        veil->PullToFront();
        fixture.Refresh();
        REQUIRE(fixture.context->GetElementAtPoint(OnBack) == veil->GetElementById("veil"));
        CHECK(IsPressedThroughBackdrop(*back, OnBack));
        CHECK_FALSE(IsPressedThroughBackdrop(*back, {300.f, 300.f}));

        // A window on the veil keeps its finger.
        Rml::ElementDocument* window = fixture.LoadMarkup(Box("window", "left:0;top:0;width:200px;height:200px;"));
        window->PullToFront();
        fixture.Refresh();
        CHECK_FALSE(IsPressedThroughBackdrop(*back, OnBack));
    }
    SUBCASE("a modal dialog elsewhere on the screen, as the system menu")
    {
        Rml::ElementDocument* menu = fixture.LoadMarkup(Box("menu", "left:300px;top:200px;width:200px;height:200px;"));
        menu->Show(Rml::ModalFlag::Modal, Rml::FocusFlag::Document);
        fixture.Refresh();
        CHECK(fixture.context->GetElementAtPoint(OnBack) != back);
        CHECK(IsPressedThroughBackdrop(*back, OnBack));
        CHECK_FALSE(IsPressedThroughBackdrop(*back, {350.f, 250.f}));
    }
    SUBCASE("a hidden arrow")
    {
        back->SetProperty("display", "none");
        fixture.Refresh();
        CHECK_FALSE(IsPressedThroughBackdrop(*back, OnBack));
    }
}
