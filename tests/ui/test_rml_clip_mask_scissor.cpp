#include <doctest.h>

#include "Render/RmlUi/RmlClipMaskScissor.h"

#include <RmlUi/Core/Math.h>

using Render::RmlUi::ClipMaskScissor;

namespace
{
const Rml::Rectanglef ReelWindow = Rml::Rectanglef::FromPositionSize({100.f, 60.f}, {440.f, 112.f});

void CheckRegion(const ClipMaskScissor::Scissor& scissor, Rml::Vector2i topLeft, Rml::Vector2i bottomRight)
{
    CHECK(scissor.enabled);
    CHECK(scissor.region.p0 == topLeft);
    CHECK(scissor.region.p1 == bottomRight);
}
} // namespace

TEST_CASE("RmlClipMaskScissor: a mask under a scale clips its content with the scissor")
{
    // The roulette's reel window under the stage's scale(2): the reel runs far right of the window.
    ClipMaskScissor scissor;
    const Rml::Matrix4f stage = Rml::Matrix4f::Scale(2.f, 2.f, 1.f);
    scissor.SetTransform(&stage);
    scissor.EnableMask(true);
    scissor.AddMask(Rml::ClipMaskOperation::Set, ReelWindow, {10.f, 0.f});

    CheckRegion(scissor.Effective(), {220, 120}, {1100, 344});
}

TEST_CASE("RmlClipMaskScissor: RmlUi's own scissor still narrows the mask's")
{
    ClipMaskScissor scissor;
    scissor.EnableRmlScissor(true);
    scissor.SetRmlScissor(Rml::Rectanglei::FromCorners({0, 0}, {300, 100}));
    scissor.EnableMask(true);
    scissor.AddMask(Rml::ClipMaskOperation::Set, ReelWindow, {});

    CheckRegion(scissor.Effective(), {100, 60}, {300, 100});
}

TEST_CASE("RmlClipMaskScissor: fractional bounds are rounded outwards")
{
    ClipMaskScissor scissor;
    scissor.EnableMask(true);
    scissor.AddMask(Rml::ClipMaskOperation::Set, Rml::Rectanglef::FromCorners({10.4f, 20.6f}, {30.2f, 40.5f}), {});

    CheckRegion(scissor.Effective(), {10, 20}, {31, 41});
}

TEST_CASE("RmlClipMaskScissor: an intersect narrows, a set replaces")
{
    ClipMaskScissor scissor;
    scissor.EnableMask(true);
    scissor.AddMask(Rml::ClipMaskOperation::Set, Rml::Rectanglef::FromCorners({0.f, 0.f}, {100.f, 100.f}), {});
    scissor.AddMask(Rml::ClipMaskOperation::Intersect, Rml::Rectanglef::FromCorners({50.f, 20.f}, {200.f, 80.f}), {});
    CheckRegion(scissor.Effective(), {50, 20}, {100, 80});

    // The geometry of a replacing mask is drawn with RmlUi's scissor, not cut down to the old bounds.
    CHECK_FALSE(scissor.MaskDrawScissor(Rml::ClipMaskOperation::Set).enabled);
    CHECK(scissor.MaskDrawScissor(Rml::ClipMaskOperation::Intersect).enabled);

    scissor.AddMask(Rml::ClipMaskOperation::Set, Rml::Rectanglef::FromCorners({300.f, 300.f}, {400.f, 400.f}), {});
    CheckRegion(scissor.Effective(), {300, 300}, {400, 400});
}

TEST_CASE("RmlClipMaskScissor: masks without bounds on screen leave RmlUi's scissor alone")
{
    ClipMaskScissor scissor;
    scissor.EnableMask(true);

    SUBCASE("an inverse mask")
    {
        scissor.AddMask(Rml::ClipMaskOperation::SetInverse, ReelWindow, {});
    }
    SUBCASE("a rotated mask")
    {
        const Rml::Matrix4f rotation = Rml::Matrix4f::RotateZ(Rml::Math::DegreesToRadians(30.f));
        scissor.SetTransform(&rotation);
        scissor.AddMask(Rml::ClipMaskOperation::Set, ReelWindow, {});
    }
    SUBCASE("a mask in perspective")
    {
        const Rml::Matrix4f perspective =
            Rml::Matrix4f::Perspective(500.f) * Rml::Matrix4f::RotateY(Rml::Math::DegreesToRadians(30.f));
        scissor.SetTransform(&perspective);
        scissor.AddMask(Rml::ClipMaskOperation::Set, ReelWindow, {});
    }

    CHECK_FALSE(scissor.Effective().enabled);
}

TEST_CASE("RmlClipMaskScissor: the bounds go with the mask and never reach the layer operations")
{
    ClipMaskScissor scissor;
    scissor.EnableMask(true);
    scissor.AddMask(Rml::ClipMaskOperation::Set, ReelWindow, {});
    CHECK(scissor.Effective().enabled);
    CHECK_FALSE(scissor.RmlOnly().enabled);

    scissor.EnableMask(false);
    CHECK_FALSE(scissor.Effective().enabled);
}
