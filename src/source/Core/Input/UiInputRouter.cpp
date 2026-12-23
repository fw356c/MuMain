#include "stdafx.h"
#include "UiInputRouter.h"

#include "Audio/SoundSource.h"

namespace Core::Input
{
    namespace
    {
        IUiInputConsumer* g_pUiInputConsumer = nullptr;
    }

    void SetUiInputConsumer(IUiInputConsumer* consumer)
    {
        g_pUiInputConsumer = consumer;
    }

    bool RouteToUi(SDL_Event& event, SDL_Window* window)
    {
        // The sounds of the windows' clicks and keys are the interface's (Q-SM13).
        const Audio::ScopedSoundPlace ui(Audio::SoundKind::Interface, -1, nullptr);
        return g_pUiInputConsumer ? g_pUiInputConsumer->ProcessSdlEvent(event, window) : true;
    }

    IUiInputConsumer* ActiveUiInputConsumer()
    {
        return g_pUiInputConsumer;
    }

    void CancelSyntheticMousePress(IUiInputConsumer* owner, unsigned char button, SDL_Window* window)
    {
        if (owner && owner == g_pUiInputConsumer)
            owner->CancelSyntheticMousePress(button, window);
    }

    bool IsMouseOverUI()
    {
        return g_pUiInputConsumer && g_pUiInputConsumer->IsMouseOverUI();
    }

    Touch::ScrollAxes PointerScrollAxesUi()
    {
        return g_pUiInputConsumer ? g_pUiInputConsumer->PointerScrollAxes() : Touch::ScrollAxes{};
    }

    bool BeginPointerScrollUi(float x, float y, Touch::ScrollAxis axis)
    {
        return g_pUiInputConsumer && g_pUiInputConsumer->BeginPointerScroll(x, y, axis);
    }

    float ScrollPointerContentUi(float distance)
    {
        return g_pUiInputConsumer ? g_pUiInputConsumer->ScrollPointerContent(distance) : 0.0f;
    }

    void EndPointerScrollUi()
    {
        if (g_pUiInputConsumer)
            g_pUiInputConsumer->EndPointerScroll();
    }

    bool TapTargetNearUi(float& x, float& y, float radius)
    {
        return g_pUiInputConsumer && g_pUiInputConsumer->TapTargetNear(x, y, radius);
    }
}
