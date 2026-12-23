#pragma once

#include <SDL3/SDL_properties.h>

#include <span>
#include <string>
#include <string_view>
#include <vector>

struct SDL_GPUDevice;

namespace Render
{

// Fills the properties SDL_CreateGPUDeviceWithProperties gets: every shipped shader format, the debug mode, the
// target's own properties, and then config.ini's [Render] Backend as the driver name unless it is empty or "default".
void FillGpuDeviceProperties(SDL_PropertiesID props, std::string_view configBackend, bool debugMode);

// The target's own device properties, from the adapter its CMake picks (MU_TARGET_ADAPTERS).
void AddTargetGpuDeviceProperties(SDL_PropertiesID props);

// A Vulkan feature SDL asks for by default that the target can do without: its creation property, which false drops,
// and its name for the log.
struct OptionalGpuFeature
{
    const char* createProperty;
    const char* name;
};

// The target's optional features, in the order they are given up; none where only SDL's defaults are tried.
[[nodiscard]] std::span<const OptionalGpuFeature> TargetOptionalGpuFeatures();

// A device creation that failed: the optional features it went without (empty for none) and SDL's error.
struct GpuDeviceAttempt
{
    std::string dropped;
    std::string error;
};

using CreateGpuDeviceFunction = SDL_GPUDevice* (*)(SDL_PropertiesID props);

// Creates the device with `create`: with every optional feature, then without one of them, then two, ... (fewest
// first, in their order) until one attempt succeeds. `props` keeps what the last attempt asked for; `failures` gets
// each failed attempt. Without optional features this is one call to `create`.
[[nodiscard]] SDL_GPUDevice* CreateGpuDeviceDroppingFeatures(SDL_PropertiesID props,
                                                             std::span<const OptionalGpuFeature> optional,
                                                             CreateGpuDeviceFunction create,
                                                             std::vector<GpuDeviceAttempt>& failures);

// Whether the target's frames may block on the GPU. False where the host calls each frame and a wait inside it
// fails (a browser's requestAnimationFrame): the swapchain is acquired without waiting, the texture uploader grows
// past its ceiling, and shutdown doesn't wait for the GPU to go idle.
bool TargetFramesMayWait();

} // namespace Render
