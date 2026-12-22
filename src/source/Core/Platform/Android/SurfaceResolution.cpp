#include "stdafx.h"

#include "Core/Platform/Android/SurfaceResolution.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
constexpr std::array<int, 6> kChoices = {Core::Platform::Android::AutomaticResolution, 50, 67, 75, 85, 100};
constexpr double kFullScreenPercent = 100.0;

// The interface is laid out on a 640x480 screen: a surface shorter than 480 pixels would draw it smaller than the
// screen it fills, so no choice goes below it.
constexpr int kMinimumSurfaceHeight = 480;

// Automatic draws at most this sharp: at a phone's distance from the eyes more pixels per inch are hard to tell
// apart, while each one costs the GPU as much as any other.
constexpr double kAutomaticPixelsPerInch = 250.0;

struct MemoryTier
{
    long long belowMegabytes;
    int pixelBudget;
};

// Android reports a bit less than the nominal RAM (a 6 GB phone reports about 5.6 GB): the bounds sit between the
// usual sizes. A Mi 9T (6 GB, Adreno 618) draws about 1 MP at well over 60 frames per second.
constexpr std::array<MemoryTier, 3> kMemoryTiers = {{
    {3000, 600'000},   // 2-3 GB
    {4500, 800'000},   // 4 GB
    {7000, 1'000'000}, // 6 GB
}};
constexpr int kLargestPixelBudget = 1'400'000; // 8 GB and more

bool IsChoice(int choice)
{
    return std::find(kChoices.begin(), kChoices.end(), choice) != kChoices.end();
}

double AutomaticScale(const Core::Platform::Android::ScreenInfo& screen)
{
    const double pixels = static_cast<double>(screen.width) * screen.height;
    double scale = std::sqrt(Core::Platform::Android::AutomaticPixelBudget(screen.memoryMegabytes) / pixels);
    if (screen.pixelsPerInch > 0.0f)
        scale = std::min(scale, kAutomaticPixelsPerInch / screen.pixelsPerInch);
    return scale;
}

// Even sizes: some drivers round odd ones. An odd screen size rounds down rather than past the screen.
int EvenSize(double size, int screenSize)
{
    const int even = static_cast<int>(std::lround(size / 2.0)) * 2;
    return std::clamp(even, 2, screenSize - screenSize % 2);
}
} // namespace

std::span<const int> Core::Platform::Android::ResolutionChoices()
{
    return kChoices;
}

int Core::Platform::Android::AutomaticPixelBudget(long long memoryMegabytes)
{
    for (const MemoryTier& tier : kMemoryTiers)
    {
        if (memoryMegabytes < tier.belowMegabytes)
            return tier.pixelBudget;
    }
    return kLargestPixelBudget;
}

Core::Platform::Android::SurfaceSize Core::Platform::Android::SurfaceSizeFor(const ScreenInfo& screen, int choice)
{
    if (screen.width <= 0 || screen.height <= 0)
        return {screen.width, screen.height};

    const bool automatic = choice == AutomaticResolution || !IsChoice(choice);
    double scale = automatic ? AutomaticScale(screen) : choice / kFullScreenPercent;
    const double minimumScale = std::min(1.0, static_cast<double>(kMinimumSurfaceHeight) / screen.height);
    scale = std::clamp(scale, minimumScale, 1.0);
    if (scale >= 1.0)
        return {screen.width, screen.height};
    return {EvenSize(screen.width * scale, screen.width), EvenSize(screen.height * scale, screen.height)};
}
