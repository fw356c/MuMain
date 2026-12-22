#pragma once

#include <span>

// The size a phone's game surface is drawn at: the player's image quality choice ("Automatic" or a share of the
// screen), turned into pixels. The Java side asks for it before the first frame (MuMainSurface), and again when the
// player picks another quality in the options; the display hardware stretches the surface to the screen.
// Pure rules, compiled on every platform so the tests can run them.
namespace Core::Platform::Android
{
struct SurfaceSize
{
    int width;
    int height;
};

// What the device offers, as the Java side measures it.
struct ScreenInfo
{
    int width;  // pixels, landscape: the long side
    int height; // pixels, the short side
    float pixelsPerInch;
    long long memoryMegabytes; // the device's RAM as Android reports it (a bit under the nominal size)
};

// The player's choice: 0 is Automatic, any other value a percentage of the screen's width and height.
inline constexpr int AutomaticResolution = 0;

// The choices the options window offers, Automatic first, then ascending to the screen's own size.
std::span<const int> ResolutionChoices();

// The pixels per frame Automatic allows on a device with this much memory, a cheap stand-in for its GPU class (the
// size is needed before the GPU is opened, and phones with more memory carry faster GPUs).
int AutomaticPixelBudget(long long memoryMegabytes);

// The surface's size for a choice: the screen's shape, even sizes, never larger than the screen, and never shorter
// than the interface's reference height while the screen is taller. A choice not in ResolutionChoices() is Automatic.
SurfaceSize SurfaceSizeFor(const ScreenInfo& screen, int choice);
} // namespace Core::Platform::Android
