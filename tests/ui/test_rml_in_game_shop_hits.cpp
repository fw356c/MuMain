// Tests that the cash shop's display-only boxes never take the clicks meant for its buttons.

#include "stdafx.h"
#include <doctest.h>

#include "RmlLayoutFixture.h"
#include "UI/RmlBridge/RmlElementBox.h"

#include <RmlUi/Core.h>

#include <filesystem>
#include <string>

namespace
{
// Classic builds on legacy (its theme.ini's Base), and Season 2 on classic: the game resolves a stylesheet which the
// theme hasn't through that chain, and gives them legacy's base.rcss. AssetMarkup looks only in the theme and the root.
std::string ShopMarkup(const std::string& theme)
{
    std::string markup = UI::Tests::AssetMarkup(theme, "in_game_shop");
    if (theme == "legacy" || theme == "modern")
    {
        return markup;
    }
    const std::filesystem::path root = MU_RMLUI_DIR;
    const std::string shared = "href=\"" + root.generic_string() + "/base.rcss\"";
    const size_t link = markup.find(shared);
    REQUIRE(link != std::string::npos);
    markup.replace(link, shared.size(), "href=\"" + root.generic_string() + "/themes/legacy/base.rcss\"");
    for (const char* file : {"wide_panel_frame.rcss", "igs_common.rcss", "in_game_shop.rcss"})
    {
        const std::string missing = "href=\"" + (root / file).generic_string() + "\"";
        const size_t at = markup.find(missing);
        if (at == std::string::npos)
        {
            continue;
        }
        for (const char* base : {"classic", "legacy"})
        {
            const auto candidate = root / "themes" / base / file;
            if (std::filesystem::exists(candidate))
            {
                markup.replace(at, missing.size(), "href=\"" + candidate.generic_string() + "\"");
                break;
            }
        }
    }
    return markup;
}

// The test markup has one of each data-for row; the shop shows several.
void Repeat(Rml::ElementDocument* document, const char* selector, int count)
{
    Rml::Element* row = document->QuerySelector(selector);
    REQUIRE(row != nullptr);
    for (int copy = 1; copy < count; ++copy)
    {
        row->GetParentNode()->AppendChild(row->Clone());
    }
}

bool IsWithin(Rml::Element* hit, Rml::Element* button)
{
    for (; hit != nullptr; hit = hit->GetParentNode())
    {
        if (hit == button)
        {
            return true;
        }
    }
    return false;
}

// The rows of the button's drawn box, at its centre column, that some other box takes.
std::string RowsTakenFromButton(Rml::Context* context, Rml::Element* button)
{
    Rml::Vector2f offset, size;
    REQUIRE(UI::RmlBridge::DrawnBox(*button, Rml::BoxArea::Border, offset, size));
    const float x = offset.x + size.x * 0.5f;
    std::string taken;
    for (float y = offset.y + 0.5f; y < offset.y + size.y; y += 1.f)
    {
        Rml::Element* hit = context->GetElementAtPoint({x, y});
        if (!IsWithin(hit, button))
        {
            taken += " y" + std::to_string(static_cast<int>(y)) + ":" + (hit ? hit->GetAddress(false, false) : "none");
        }
    }
    return taken;
}
} // namespace

TEST_CASE("every cash shop button takes the clicks over its whole box once the shop sits in a workspace slot "
          "[ui][styling]")
{
    // A slot-placed #panel takes pointer events (base.rcss), and every box under it without its own
    // `pointer-events: none` inherits them, so a display-only box drawn over a button took its clicks.
    UI::Tests::RmlLayoutFixture fixture;
    fixture.Configure({1024, 768}, 100);
    for (const std::string theme : {"legacy", "classic", "modern", "season2"})
    {
        CAPTURE(theme);
        Rml::ElementDocument* document = fixture.LoadMarkup(ShopMarkup(theme));
        Repeat(document, ".igs-zone", 4);
        Repeat(document, ".igs-category", 8);
        Repeat(document, ".igs-package", 9);
        Repeat(document, ".igs-wallet-row", 3);
        Repeat(document, ".igs-storage-tab", 2);
        document->GetElementById("panel")->SetClass("slot-placed", true);
        fixture.Refresh();

        Rml::ElementList buttons;
        document->QuerySelectorAll(buttons, ".igs-zone, .igs-category, .igs-buy, .igs-page-btn, .igs-icon-btn, "
                                            ".igs-storage-tab, .igs-storage-page-btn, #igs_use, #igs_close");
        REQUIRE(buttons.size() >= 30);
        for (Rml::Element* button : buttons)
        {
            CAPTURE(button->GetAddress(false, false));
            CHECK(RowsTakenFromButton(fixture.context, button) == "");
        }
        document->Close();
    }
}
