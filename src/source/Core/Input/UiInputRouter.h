#pragma once

#include "Core/Input/TouchScrollAxis.h"

union SDL_Event;
struct SDL_Window;

namespace Core::Input
{
    // Abstract seam between the platform's raw SDL input and whatever UI framework claims it
    // first. Exists so the call sites that decide "does this event/mouse-position belong to the
    // UI right now" (Winmain.cpp's event pump, gameplay's mouse-gating checks in Selection.cpp /
    // ZzzInterface.cpp) depend on this interface, not on a concrete UI framework type. RmlUi
    // (RmlUiRuntime) is the only implementation today, but nothing outside RmlUiRuntime itself
    // needs to know that -- SDL stays independent of RmlUi, and the UI framework could
    // theoretically be replaced by swapping the registered consumer alone.
    class IUiInputConsumer
    {
    public:
        virtual ~IUiInputConsumer() = default;

        // @return false if the UI claimed this event (an element under the cursor / holding
        // focus consumed it) -- the caller should skip its own legacy/gameplay handling for this
        // event. true means the UI did not consume it and normal handling should proceed. Matches
        // Rml::Context::Process*'s own "still propagating" convention so implementations can
        // forward it directly.
        virtual bool ProcessSdlEvent(SDL_Event& event, SDL_Window* window) = 0;

        // Retract this consumer's synthetic press without dispatching a click.
        virtual void CancelSyntheticMousePress(unsigned char button, SDL_Window* window) = 0;

        // True while the mouse is hovering/pressed over any element the registered consumer owns.
        virtual bool IsMouseOverUI() const = 0;

        // The axes along which a list or box under the pointer scrolls (not its scroll bar): a finger
        // dragging there along one of them scrolls it (Core/Input/TouchGestures.h).
        virtual Touch::ScrollAxes PointerScrollAxes() const
        {
            return {};
        }
        // A finger's drag starts moving, along `axis`, the innermost list or box under the pointer
        // that scrolls that way; (x, y) is where the finger landed, in window coordinates. False
        // when there is none.
        virtual bool BeginPointerScroll(float /*x*/, float /*y*/, Touch::ScrollAxis /*axis*/)
        {
            return false;
        }
        // Moves that content with the finger by `distance` window units (positive: down or right)
        // and returns how far it moved, in the same units.
        virtual float ScrollPointerContent(float /*distance*/)
        {
            return 0.0f;
        }
        virtual void EndPointerScroll() {}
        // A finger landed at (x, y), in window coordinates, on a window but on nothing that takes a tap:
        // moves (x, y) inside the nearest thing of that window that does, within `radius`, and returns
        // true; false (leaving them) when there is none.
        virtual bool TapTargetNear(float& /*x*/, float& /*y*/, float /*radius*/) const
        {
            return false;
        }
    };

    // Registers the single active UI input consumer. Set once at startup (RmlUiRuntime::Create())
    // and cleared at shutdown (RmlUiRuntime::Destroy()); nullptr is a valid "no UI yet" state.
    void SetUiInputConsumer(IUiInputConsumer* consumer);

    // Routes one SDL event to the registered UI consumer, if any. Returns true (event still
    // propagating) when no consumer is registered, matching IUiInputConsumer::ProcessSdlEvent's
    // own "not consumed" convention -- callers don't need to null-check.
    bool RouteToUi(SDL_Event& event, SDL_Window* window);
    IUiInputConsumer* ActiveUiInputConsumer();
    void CancelSyntheticMousePress(IUiInputConsumer* owner, unsigned char button, SDL_Window* window);

    // True if the registered UI consumer reports the mouse is over UI. False if none registered.
    bool IsMouseOverUI();
    // The registered UI consumer's pointer scrolling (IUiInputConsumer); nothing when none is registered.
    Touch::ScrollAxes PointerScrollAxesUi();
    bool BeginPointerScrollUi(float x, float y, Touch::ScrollAxis axis);
    float ScrollPointerContentUi(float distance);
    void EndPointerScrollUi();
    // The registered UI consumer's TapTargetNear(); false when none is registered.
    bool TapTargetNearUi(float& x, float& y, float radius);
}
