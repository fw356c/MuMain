#include "doctest.h"
#include "UI/Inventory/Touch/ItemTapDecision.h"

using UI::Inventory::Touch::DecidePress;
using UI::Inventory::Touch::HoldsPress;
using UI::Inventory::Touch::PressFacts;
using UI::Inventory::Touch::PressOutcome;
using UI::Inventory::Touch::SwallowsRelease;
using UI::Inventory::Touch::TapSignals;

namespace
{
PressFacts OnItem(bool popoverOpen)
{
    PressFacts facts;
    facts.onItem = true;
    facts.onItemCells = true;
    facts.popoverOpen = popoverOpen;
    return facts;
}
} // namespace

TEST_CASE("a tap on an item opens its popover at once and the windows never see it")
{
    CHECK(DecidePress(OnItem(false)) == PressOutcome::OpenItem);
    CHECK(SwallowsRelease(PressOutcome::OpenItem));
}

TEST_CASE("a tap on another item, or on the shown one again, shows that item")
{
    // ItemPopover keeps the popover as it is when the item is the one it shows: a second tap never closes it.
    CHECK(DecidePress(OnItem(true)) == PressOutcome::OpenItem);
}

TEST_CASE("a tap on an empty cell closes the popover and nothing else happens")
{
    PressFacts facts;
    facts.onItemCells = true;
    facts.popoverOpen = true;
    CHECK(DecidePress(facts) == PressOutcome::Close);
    CHECK(SwallowsRelease(PressOutcome::Close));

    // With no popover open, the empty cell's click goes to its window as before.
    facts.popoverOpen = false;
    CHECK(DecidePress(facts) == PressOutcome::PassOn);
}

TEST_CASE("a tap on the dimmed world closes the popover, or else is the Back key")
{
    PressFacts facts;
    facts.onVeil = true;
    facts.popoverOpen = true;
    CHECK(DecidePress(facts) == PressOutcome::Close);
    facts.popoverOpen = false;
    CHECK(DecidePress(facts) == PressOutcome::Back);
    CHECK(SwallowsRelease(PressOutcome::Back));
}

TEST_CASE("a tap on a window's button with the popover open closes it and presses the button")
{
    PressFacts facts;
    facts.popoverOpen = true;
    CHECK(DecidePress(facts) == PressOutcome::CloseAndPassOn);
    CHECK_FALSE(SwallowsRelease(PressOutcome::CloseAndPassOn));
}

TEST_CASE("an item on the cursor or the repair mode leaves the press to the windows")
{
    PressFacts facts = OnItem(true);
    facts.windowDecides = true;
    CHECK(DecidePress(facts) == PressOutcome::PassOn);
    CHECK_FALSE(SwallowsRelease(PressOutcome::PassOn));
}

TEST_CASE("a tap with a dialog open is the dialog's, never the item's or the dimmed world's behind it")
{
    PressFacts facts = OnItem(false);
    facts.dialogOpen = true;
    CHECK(DecidePress(facts) == PressOutcome::PassOn);
    facts.popoverOpen = true;
    CHECK(DecidePress(facts) == PressOutcome::PassOn);

    PressFacts onVeil;
    onVeil.onVeil = true;
    onVeil.dialogOpen = true;
    CHECK(DecidePress(onVeil) == PressOutcome::PassOn);
}

TEST_CASE("the touch controls' tap is a press even when the windows saw no press edge")
{
    // The UI can take a tap's press itself: the popover still opens on the tap the touch controls report.
    CHECK(HoldsPress(TapSignals{false, true}));
    CHECK(HoldsPress(TapSignals{true, true}));
    // A drag's press where the finger landed, which the touch controls report as no tap.
    CHECK(HoldsPress(TapSignals{true, false}));
    CHECK_FALSE(HoldsPress(TapSignals{false, false}));
}

TEST_CASE("a tap on the popover itself is its buttons', never the item under it")
{
    PressFacts facts = OnItem(true);
    facts.onPopover = true;
    CHECK(DecidePress(facts) == PressOutcome::PassOn);
    CHECK_FALSE(SwallowsRelease(PressOutcome::PassOn));
}
