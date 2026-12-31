#pragma once

#include "Core/Utilities/StringUtils.h"

#include <RmlUi/Core/ElementDocument.h>

#include <string>
#include <vector>

// The texts of the quest and NPC dialogue windows with the touch controls on: whole, wrapped and scrolled by the
// window itself, instead of cut into lines and pages for the PC's narrow window.
namespace UI::Quests
{
// A text of the quest files as one string, whose paragraphs (parted by ';') are lines of it; empty for no text.
inline Rml::String TouchText(const wchar_t* text)
{
    if (text == nullptr)
        return {};
    std::wstring result(text);
    for (wchar_t& character : result)
    {
        if (character == L';')
            character = L'\n';
    }
    return StringUtils::WideToNarrow(result.c_str());
}

// Shows `text` through the model's `touch_text`, from its beginning when it is another one.
template <typename TView> void SyncTouchText(TView& view, Rml::String text)
{
    auto& model = view.GetModel();
    if (model.touchText == text)
        return;
    model.touchText = std::move(text);
    view.MarkDirty("touch_text");
    if (Rml::Element* box = view.Document()->GetElementById("touch_text"))
        box->SetScrollTop(0.f);
}
} // namespace UI::Quests
