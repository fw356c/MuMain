#pragma once

#include <RmlUi/Core/Types.h>

#include <vector>

namespace mu::ui::window
{
// One line of the gatekeeper window's text: the document places it, so only what it says and the
// size the native renderer shrank it to for its box travel through the model.
struct GatemanLine
{
    Rml::String text;
    float textPx = 0.f;

    bool operator==(const GatemanLine&) const = default;
};

// One of the window's two buttons (Enter, Confirm). Where it sits and what a locked one looks
// like are the theme's; whether it is there and whether it is locked are not.
struct GatemanActionButton
{
    Rml::String label;
    bool shown = false;
    bool locked = false;

    bool operator==(const GatemanActionButton&) const = default;
};

// A coin's field on the castle owner's fee page (the custom fee of the castle hunt fee extension): shown when the
// server allows the coin, with its name and the most it may be.
struct GatemanCoinField
{
    bool shown = false;
    Rml::String label;
    Rml::String maximum;

    bool operator==(const GatemanCoinField&) const = default;
};

// An item row of the castle owner's fee page: the item (or "none") and how many.
struct GatemanItemRow
{
    Rml::String name;
    Rml::String quantity;
    bool hasItem = false;

    bool operator==(const GatemanItemRow&) const = default;
};

struct GatemanRmlModel
{
    float textPx = 0.f; // native normal text size in physical px (RmlNativeTextSize.h)
    float lineHeightPx = 0.f;

    // Which page the gatekeeper shows: 0 none, 1 the guild master's, 2 a guild member's,
    // 3 a guest's (CUIGateKeeper::GetType()); with the custom fee of the server's extension
    // (UI/NPCs/CastleHuntFeeClient.h), 4 the castle owner guild master's fee page and 5 a
    // visitor's page with the whole fee.
    int page = 0;
    bool isPublic = false;

    GatemanLine title;

    // The guild master's page: the entrance restriction, the public checkbox's label, the fee in
    // force, and the fee it is being set to with its permitted range.
    GatemanLine restriction;
    GatemanLine membersLine1;
    GatemanLine membersLine2;
    GatemanLine openToNonMembers;
    GatemanLine entranceFee;
    GatemanLine feeSettingLabel;
    GatemanLine viewFee;
    GatemanLine feeRange;
    GatemanLine feeRangeFor;
    GatemanLine feeIncrement;

    // A guild member's page.
    GatemanLine memberQuestion;

    // A guest's page, when the gate is open: the fee, and whether the hero can afford it.
    GatemanLine guestFee;
    bool guestCanAfford = false;
    GatemanLine guestPayPrompt;
    GatemanLine guestQuestion;

    // A guest's page, when it is not.
    GatemanLine deniedLine1;
    GatemanLine deniedLine2;
    GatemanLine deniedLine3;
    GatemanLine deniedLine4;

    // The custom fee pages: the coins' fields and what is typed in them, the item rows, the result
    // of the last change; the visitor's whole fee and the version he enters for.
    GatemanCoinField zenField;
    GatemanCoinField wcoinCField;
    GatemanCoinField wcoinPField;
    GatemanCoinField goblinField;
    Rml::String zenValue;
    Rml::String wcoinCValue;
    Rml::String wcoinPValue;
    Rml::String goblinValue;
    GatemanLine itemsLabel;
    std::vector<GatemanItemRow> itemRows;
    GatemanLine feeStatus;
    bool feeStatusFailed = false;
    GatemanLine visitorFee;
    GatemanLine feeVersion;

    GatemanActionButton confirmButton;
    GatemanActionButton enterButton;

    Rml::String exitTooltip;
};
} // namespace mu::ui::window
