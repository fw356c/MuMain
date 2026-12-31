#include "UI/Inventory/Touch/ItemTapDecision.h"

namespace UI::Inventory::Touch
{
bool HoldsPress(const TapSignals& signals)
{
    return signals.pressEdge || signals.uiTap;
}

PressOutcome DecidePress(const PressFacts& facts)
{
    if (facts.dialogOpen || facts.windowDecides || facts.onPopover)
        return PressOutcome::PassOn;
    if (facts.onItem)
        return PressOutcome::OpenItem;
    if (facts.popoverOpen)
        return facts.onItemCells || facts.onVeil ? PressOutcome::Close : PressOutcome::CloseAndPassOn;
    return facts.onVeil ? PressOutcome::Back : PressOutcome::PassOn;
}

bool SwallowsRelease(PressOutcome outcome)
{
    return outcome != PressOutcome::PassOn && outcome != PressOutcome::CloseAndPassOn;
}
} // namespace UI::Inventory::Touch
