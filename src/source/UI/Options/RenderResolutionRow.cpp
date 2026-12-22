#include "stdafx.h"

#include "UI/Options/RenderResolutionRow.h"

#include <algorithm>
#include <iterator>

#include "Core/Platform/Android/SurfaceResolution.h"
#include "Core/Utilities/StringUtils.h"
#include "I18N/All.h"

#if defined(__ANDROID__)
#include "Core/Platform/Android/AndroidScreen.h"
#endif

namespace
{
int IndexOfChoice(int choice)
{
    const auto choices = Core::Platform::Android::ResolutionChoices();
    const auto match = std::find(choices.begin(), choices.end(), choice);
    return match == choices.end() ? 0 : static_cast<int>(std::distance(choices.begin(), match));
}
} // namespace

bool UI::Options::RenderResolution::Offered()
{
#if defined(__ANDROID__)
    return true;
#else
    return false;
#endif
}

std::vector<std::string> UI::Options::RenderResolution::Labels()
{
    std::vector<std::string> labels;
    for (const int choice : Core::Platform::Android::ResolutionChoices())
    {
        // "100 %", spaced as the UI Scale row's percentages.
        labels.push_back(choice == Core::Platform::Android::AutomaticResolution
                             ? StringUtils::WideToNarrow(I18N::Game::AutomaticResolution)
                             : std::to_string(choice) + " %");
    }
    return labels;
}

int UI::Options::RenderResolution::CurrentIndex()
{
#if defined(__ANDROID__)
    return IndexOfChoice(Core::Platform::Android::RenderResolutionChoice());
#else
    return IndexOfChoice(Core::Platform::Android::AutomaticResolution);
#endif
}

void UI::Options::RenderResolution::Choose(int index)
{
    const auto choices = Core::Platform::Android::ResolutionChoices();
    if (index < 0 || index >= static_cast<int>(choices.size()))
        return;
#if defined(__ANDROID__)
    Core::Platform::Android::SetRenderResolutionChoice(choices[index]);
#endif
}
