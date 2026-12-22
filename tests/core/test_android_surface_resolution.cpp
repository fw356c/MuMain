#include "doctest.h"

#include "Core/Platform/Android/SurfaceResolution.h"

using Core::Platform::Android::AutomaticResolution;
using Core::Platform::Android::ScreenInfo;
using Core::Platform::Android::SurfaceSizeFor;

namespace
{
// A Mi 9T: 2340x1080 at 403 pixels per inch, 6 GB of memory (Android reports about 5.6 GB).
constexpr ScreenInfo kMi9T{2340, 1080, 403.0f, 5600};
// A low-end phone: 1600x720 at 270 pixels per inch, 3 GB.
constexpr ScreenInfo kLowEnd{1600, 720, 270.0f, 2800};
} // namespace

TEST_CASE("android image quality offers Automatic first, then ascending shares up to the screen [platform][android]")
{
    const auto choices = Core::Platform::Android::ResolutionChoices();
    REQUIRE(choices.size() >= 3);
    CHECK(choices.front() == AutomaticResolution);
    CHECK(choices.back() == 100);
    for (std::size_t i = 2; i < choices.size(); ++i)
        CHECK(choices[i - 1] < choices[i]);
}

TEST_CASE("android Automatic draws at most 250 pixels per inch and the memory class's pixels [platform][android]")
{
    // Sharpness bounds the Mi 9T: 250 / 403 of its size, about 1 MP, even sizes.
    const auto mi9T = SurfaceSizeFor(kMi9T, AutomaticResolution);
    CHECK(mi9T.width == 1452);
    CHECK(mi9T.height == 670);

    // The memory's budget bounds the low-end phone: 0.6 MP.
    const auto lowEnd = SurfaceSizeFor(kLowEnd, AutomaticResolution);
    CHECK(lowEnd.width == 1154);
    CHECK(lowEnd.height == 520);

    // A choice the options don't offer is Automatic.
    const auto unknown = SurfaceSizeFor(kMi9T, 42);
    CHECK(unknown.width == mi9T.width);
    CHECK(unknown.height == mi9T.height);
}

TEST_CASE("android fixed image qualities are shares of the screen, never below 480 lines [platform][android]")
{
    const auto half = SurfaceSizeFor(kMi9T, 50);
    CHECK(half.width == 1170);
    CHECK(half.height == 540);

    const auto native = SurfaceSizeFor(kMi9T, 100);
    CHECK(native.width == 2340);
    CHECK(native.height == 1080);

    // Half of 720 lines would draw the interface smaller than the screen it fills: 480 lines, the screen's shape.
    const auto lowHalf = SurfaceSizeFor(kLowEnd, 50);
    CHECK(lowHalf.height == 480);
    CHECK(lowHalf.width == 1066);

    // A screen shorter than 480 lines keeps its own size.
    const auto tiny = SurfaceSizeFor({800, 400, 200.0f, 2000}, 50);
    CHECK(tiny.width == 800);
    CHECK(tiny.height == 400);
}

TEST_CASE("android Automatic's pixel budget grows with the device's memory [platform][android]")
{
    using Core::Platform::Android::AutomaticPixelBudget;
    CHECK(AutomaticPixelBudget(1800) < AutomaticPixelBudget(3700));
    CHECK(AutomaticPixelBudget(3700) < AutomaticPixelBudget(5600));
    CHECK(AutomaticPixelBudget(5600) == 1'000'000);
    CHECK(AutomaticPixelBudget(5600) < AutomaticPixelBudget(7500));
}
